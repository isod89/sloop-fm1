/* SPDX-License-Identifier: GPL-3.0-only */
/* WAVE: a wavetable engine after Vital's oscillator (github.com/mtytel/vital, GPL-3.0-or-later, Copyright
 * 2013-2019 Matt Tytel), rewritten in fixed point for the FM-1. Not Vital itself and not endorsed by its
 * author.
 *
 * Taken from Vital's synth_oscillator.cpp: the warp modes (phase distortions SYNC, FORMANT, QUANTIZE, BEND,
 * SQUEEZE, PULSE WIDTH, with the FORMANT and PULSE windows) and the idea of band-limited frames chosen by
 * pitch. Wave position morphs between a table's 8 frames; LFO and ENV reach it through their SHP depths.
 * Tables: tools/gen_wavetables.py (its own, or yours from .vitaltable / .vital / .wav files).
 * Up to three detuned oscillators a voice, then the state-variable low-pass (dsp.c). */
#include "felucca_wavetables.h"

enum { WW_OFF, WW_SYNC, WW_FORM, WW_QUANT, WW_BEND, WW_SQZ, WW_PW, WW_COUNT };
static const char *const N_WAVE_WARP[WW_COUNT] = {"OFF", "SYNC", "FORM", "QUANT", "BEND", "SQZ", "PW"};

/* the mip levels of a frame: offset, length as bits, highest harmonic (gen_wavetables.py MIPS) */
static const uint16_t WT_MIP_OFF[WT_MIPS] = {0, 256, 512, 640, 704};
static const uint8_t WT_MIP_BITS[WT_MIPS] = {8, 8, 7, 6, 6};
static const uint8_t WT_MIP_HARM[WT_MIPS] = {96, 40, 18, 8, 3};

static uint32_t wave_mip(uint32_t inc)
{
    uint32_t l;
    for (l = 0; l < WT_MIPS - 1u; l++)
        if (inc <= 1950000000u / WT_MIP_HARM[l])           /* the top harmonic stays under ~20 kHz */
            break;
    return l;
}

typedef struct {                     /* a block's warp settings */
    int32_t a, b;                    /* SYNC/FORM ratio Q12; QUANT levels, step; BEND m1 m2; SQZ d, 1/d, 1/(2-d); PW d Q8 */
    int32_t c;
} wave_warp_t;

/* the warped phase; *w its window (Q15), only used by FORM and PW */
static inline __attribute__((always_inline)) uint32_t wave_warp(uint32_t ph, uint32_t mode, const wave_warp_t *k,
                                                                int32_t *w)
{
    switch (mode) {
    case WW_FORM:
        *w = sine_i((ph + 0x80000000u) >> 1);               /* half a sine from reset to reset */
        /* fall through */
    case WW_SYNC:
        return ((ph + 0x80000000u) >> 12) * (uint32_t)k->a + 0x80000000u;
    case WW_QUANT:
        return (((ph >> 16) * (uint32_t)k->a) >> 16) * (uint32_t)k->b;
    case WW_BEND: {
        int32_t p = (int32_t)((ph + 0x80000000u) >> 17), p2 = (p * p) >> 15, p3 = (p2 * p) >> 15;
        int32_t n = p3 + ((k->a * (p2 - p3)) >> 12) + ((k->b * (p - 2 * p2 + p3)) >> 12);
        return ((uint32_t)n << 17) - 0x80000000u;
    }
    case WW_SQZ: {
        int32_t x = (int32_t)ph, mag = (x < 0 ? -(x >> 16) : x >> 16), n;
        n = mag < k->a ? (mag * k->b) >> 14 : 32768 - (((32768 - mag) * k->c) >> 14);
        return x < 0 ? 0u - ((uint32_t)n << 16) : (uint32_t)n << 16;
    }
    case WW_PW: {
        int32_t y = (((int32_t)ph >> 16) * k->a) >> 8;
        if (y > 32767 || y < -32768) {
            *w = 0;
            return 0;
        }
        *w = 32767;
        return (uint32_t)y << 16;
    }
    default:
        return ph;
    }
}

/* the frame pair at phase p, mixed: fa, fb two int16 frames of 1 << bits, mf 0..255 */
static inline __attribute__((always_inline)) int32_t wave_read(const int16_t *fa, const int16_t *fb, uint32_t bits,
                                                               uint32_t p, int32_t mf)
{
    uint32_t i = p >> (32u - bits), j = (i + 1u) & ((1u << bits) - 1u);
    int32_t f = (int32_t)((p >> (17u - bits)) & 0x7FFFu);
    int32_t a = fa[i] + (((fa[j] - fa[i]) * f) >> 15), b = fb[i] + (((fb[j] - fb[i]) * f) >> 15);
    return a + (((b - a) * mf) >> 8);
}

static void wave_note_on(track_t *t, voice_t *v)
{
    (void)t;
    if (!v->env && !v->env_out)
        v->ph[0] = 0;
    v->ph[1] = v->ph[0] + 0x55555555u;                      /* the unison pair starts apart */
    v->ph[2] = v->ph[0] + 0xAAAAAAAAu;
    v->s[0] = v->s[1] = 0;                                  /* filter */
}

static inline __attribute__((always_inline)) void wave_body(track_t *t, voice_t *v, int32_t *out, uint32_t n,
                                                            const vmod_t *m, uint32_t mode, const wave_warp_t *k,
                                                            const int16_t *fa, const int16_t *fb, uint32_t bits,
                                                            int32_t mf)
{
    const int16_t *p = t->p;
    int32_t uni = p[P_E4], i32;
    uint32_t i, inc = m->inc, du = (uint32_t)(((inc >> 12) * (uint32_t)uni) / 34u);   /* UNI 127: ~ +-30 cents */
    uint32_t ph0 = v->ph[0], ph1 = v->ph[1], ph2 = v->ph[2];
    int32_t ic1 = v->s[0], ic2 = v->s[1];
    tsvf_t flt;
    tsvf_coef(&flt, (p[P_E5] << 8) + m->cutoff, p[P_E6]);
    for (i = 0; i < n; i++) {
        int32_t w = 32767, s;
        uint32_t q = wave_warp(ph0, mode, k, &w);
        s = wave_read(fa, fb, bits, q, mf);
        if (mode == WW_FORM || mode == WW_PW)
            s = mulq15(s, w);
        ph0 += inc;
        if (uni) {
            int32_t s2;
            q = wave_warp(ph1, mode, k, &w);
            s2 = wave_read(fa, fb, bits, q, mf);
            if (mode == WW_FORM || mode == WW_PW)
                s2 = mulq15(s2, w);
            i32 = s2;
            q = wave_warp(ph2, mode, k, &w);
            s2 = wave_read(fa, fb, bits, q, mf);
            if (mode == WW_FORM || mode == WW_PW)
                s2 = mulq15(s2, w);
            s = ((s + i32 + s2) * 19) >> 5;                 /* three: ~0.6, as loud as one */
            ph1 += inc + du;
            ph2 += inc - du;
        }
        {   /* low-pass: linear up to half scale, then a soft knee (resonance peaks) */
            int32_t y = tsvf_lp(&flt, s >> 1, &ic1, &ic2), a = y < 0 ? -y : y;
            if (a > 16000) {
                a = 16000 + (softclip((a - 16000) * 2) >> 1);
                y = y < 0 ? -a : a;
            }
            s = y << 1;
        }
        out[i] += mulq15(mulq15(s, amp_at(m, i)), VOICE_FS) << 1;
    }
    v->ph[0] = ph0;
    v->ph[1] = ph1;
    v->ph[2] = ph2;
    v->s[0] = ic1;
    v->s[1] = ic2;
}

/* the warp's settings for the amount amt (0..127 << 8), by Vital's formulas; the return value is how much the warp
 * speeds up the phase (Q12: SYNC, FORM and PW read the cycle faster), which picks the band-limited copy */
static uint32_t wave_warp_set(uint32_t mode, int32_t amt, wave_warp_t *k)
{
    uint32_t mul = 4096u;
    k->a = 4096;
    k->b = k->c = 0;
    switch (mode) {
    case WW_SYNC:
    case WW_FORM: {                                          /* Vital: ratio 2^((amount - 1/2) * 8) */
        uint32_t r = pow2_q16(((amt - (64 << 8)) * 3) / 64) >> 4;      /* Q12; 1536 steps over the range */
        k->a = (int32_t)r;
        mul = r;
        break;
    }
    case WW_QUANT: {                                         /* Vital: 2^((1 - amount)^3 * .85 * 32 + 1) steps */
        int32_t x = 32767 - (amt * 32767) / (127 << 8), x3 = mulq15(mulq15(x, x), x);
        int32_t e192 = (int32_t)(((uint32_t)x3 * 5222u) >> 15) + 192;      /* 27.2 octaves + 1, in 1/192 */
        uint32_t levels = e192 >= 14 * 192 ? 16384u : pow2_q16(e192) >> 16;
        k->a = (int32_t)(levels < 2u ? 2u : levels);
        k->b = (int32_t)(0xFFFFFFFFu / (uint32_t)k->a);
        break;
    }
    case WW_BEND: {
        int32_t a = (amt * 4096) / (127 << 8), off = 2 * (a - ((a * a) >> 12));
        k->a = 3 * a + off;
        k->b = 3 * a - off;
        break;
    }
    case WW_SQZ: {                                           /* d = amount * 1.9 + 0.05, Q14 */
        int32_t d = 819 + (int32_t)(((uint32_t)amt * 31130u) / (127u << 8));
        k->a = d;
        k->b = (1 << 28) / d;
        k->c = (1 << 28) / (32768 - d);
        break;
    }
    case WW_PW: {                                            /* d = 1 / (1 - amount), Q8 */
        int32_t r = (127 << 8) - amt;
        k->a = ((127 << 8) * 256) / (r < 600 ? 600 : r);
        mul = (uint32_t)k->a << 4;
        break;
    }
    default:
        break;
    }
    return mul;
}

/* the cycle as the oscillator plays it (warp included), for the WAVE screen: n points, -32768..32767 */
static void wave_preview(uint32_t table, int32_t pos, uint32_t mode, int32_t amt, int16_t *out, uint32_t n)
{
    wave_warp_t k;
    uint32_t fp = (uint32_t)clamp(pos, 0, 127 << 8) * (WT_FRAMES - 1u) / 127u, f0, f1, i;
    int32_t mf = (int32_t)(fp & 255u);
    const int16_t *fa, *fb;
    table = table < WT_COUNT ? table : WT_COUNT - 1u;
    mode = mode < WW_COUNT ? mode : WW_COUNT - 1u;
    f0 = fp >> 8;
    f1 = f0 + 1u < WT_FRAMES ? f0 + 1u : f0;
    fa = WT_DATA[table][f0];
    fb = WT_DATA[table][f1];
    wave_warp_set(mode, clamp(amt, 0, 127 << 8), &k);
    for (i = 0; i < n; i++) {
        int32_t w = 32767, v;
        uint32_t q = wave_warp((uint32_t)(((uint64_t)i << 32) / n), mode, &k, &w);
        v = wave_read(fa, fb, WT_MIP_BITS[0], q, mf);
        out[i] = (int16_t)(mode == WW_FORM || mode == WW_PW ? mulq15(v, w) : v);
    }
}

static void wave_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p, *fa, *fb;
    uint32_t table = (uint32_t)clamp(p[P_E0], 0, WT_COUNT - 1), mode = (uint32_t)clamp(p[P_E2], 0, WW_COUNT - 1);
    int32_t pos = clamp((p[P_E1] << 8) + m->shape - (64 << 8), 0, 127 << 8);
    int32_t amt = clamp((p[P_E3] << 8) + ((m->envq15 * p[P_E7]) >> 7), 0, 127 << 8);
    uint32_t fp = (uint32_t)pos * (WT_FRAMES - 1u) / 127u;  /* frame position, Q8 */
    uint32_t f0 = fp >> 8, f1 = f0 + 1u < WT_FRAMES ? f0 + 1u : f0, mip, inc_eff = m->inc, mul;
    wave_warp_t k;
    mul = wave_warp_set(mode, amt, &k);
    if (mul != 4096u)
        inc_eff = (uint32_t)(((uint64_t)m->inc * mul) >> 12);
    mip = wave_mip(inc_eff);
    fa = WT_DATA[table][f0] + WT_MIP_OFF[mip];
    fb = WT_DATA[table][f1] + WT_MIP_OFF[mip];
#define WAVE_CASE(w) case w: wave_body(t, v, out, n, m, w, &k, fa, fb, WT_MIP_BITS[mip], (int32_t)(fp & 255u)); break
    switch (mode) {                                          /* one loop per warp: no test per sample */
    WAVE_CASE(WW_SYNC);
    WAVE_CASE(WW_FORM);
    WAVE_CASE(WW_QUANT);
    WAVE_CASE(WW_BEND);
    WAVE_CASE(WW_SQZ);
    WAVE_CASE(WW_PW);
    default: wave_body(t, v, out, n, m, WW_OFF, &k, fa, fb, WT_MIP_BITS[mip], (int32_t)(fp & 255u)); break;
    }
#undef WAVE_CASE
}

/* {TABL, POS, WARP, AMT, UNI, CUT, RES, WENV}, {A D S R}, fenv, mono */
static const preset_t WAVE_PRESETS[] = {
    {"WT MORPH", {0, 40, 0, 64, 30, 112, 10, 0}, {40, 90, 110, 70}, 0, 0, FX(0, 30, 20, 40),
     XP(P_LRATE + 1, 26, P_LD_SHP + 1, 40)},
    {"WT SMEAR", {1, 20, 0, 64, 40, 100, 20, 0}, {60, 90, 115, 80}, 0, 0, FX(0, 40, 24, 56),
     XP(P_LRATE + 1, 18, P_LD_SHP + 1, 50)},
    {"WT SYNC", {0, 100, 1, 70, 20, 104, 30, 36}, {0, 70, 100, 30}, 0, 1, FX(10, 0, 26, 18),
     XP(P_GLIDE + 1, 34)},
    {"WT BEND BASS", {4, 20, 4, 100, 0, 72, 40, -30}, {0, 66, 70, 22}, 28, 1, FX(12, 0, 0, 4),
     XP(P_TRANS + 1, -24)},
    {"WT FOLD", {2, 20, 0, 64, 16, 96, 24, 0}, {0, 76, 60, 30}, 18, 0, FX(8, 10, 18, 20),
     XP(P_ED_SHP + 1, 50)},
    {"WT PLUCK", {3, 110, 0, 64, 18, 80, 30, 0}, {0, 72, 0, 50}, 40, 0, FX(0, 10, 34, 30),
     XP(P_ED_SHP + 1, -60)},
    {"WT FORMANT", {6, 20, 2, 64, 24, 110, 10, 12}, {8, 80, 100, 40}, 0, 0, FX(0, 20, 20, 30),
     XP(P_LRATE + 1, 40, P_LD_SHP + 1, 60)},
    {"WT PW KEYS", {5, 0, 6, 40, 20, 96, 12, -20}, {0, 90, 70, 44}, 12, 0, FX(0, 30, 16, 24)},
    {"WT DIGI", {7, 30, 3, 60, 10, 104, 20, 0}, {0, 60, 80, 26}, 0, 0, FX(0, 0, 28, 24),
     XP(P_ED_SHP + 1, 40)},
    {"OMNI HARP", {4, 50, 0, 64, 22, 100, 14, 0}, {0, 84, 0, 80}, 20, 0, FX(0, 36, 30, 52),
     XP(P_ED_SHP + 1, -30)},
    {"OMNI ORGAN", {5, 30, 0, 64, 34, 88, 6, 0}, {14, 80, 122, 56}, 0, 0, FX(0, 52, 8, 36),
     XP(P_LRATE + 1, 72, P_LD_PIT + 1, 1)},
};

static void wave_spread(track_t *t, voice_t *v, uint32_t r)
{
    (void)t;
    v->ph[0] += r;
    v->ph[1] += r;
    v->ph[2] += r;
}

static const engine_t ENG_WAVE = {
    "WAVE", {"OSC", "FLT"},
    {
        {"TABL", F_ENUM, 0, WT_COUNT - 1, 0, WT_NAMES, 0},
        {"POS", F_PCT, 0, 127, 0, 0, 0},
        {"WARP", F_ENUM, 0, WW_COUNT - 1, 0, N_WAVE_WARP, 0},
        {"AMT", F_PCT, 0, 127, 64, 0, 0},
        {"UNI", F_PCT, 0, 127, 20, 0, 0},
        {"CUT", F_CUTOFF, 0, 127, 110, 0, 0},
        {"RES", F_PCT, 0, 127, 10, 0, 0},
        {"WENV", F_BIPCT, -64, 63, 0, 0, 0},
    },
    WAVE_PRESETS, sizeof(WAVE_PRESETS) / sizeof(WAVE_PRESETS[0]), 1, wave_note_on, wave_render,
    0x4F5F, {P_E1, P_E3, P_E5, P_REL}, 6,
};
