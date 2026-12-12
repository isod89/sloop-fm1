/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* SAMPLE: IMA ADPCM sample sets. */
static const char *const N_ONOFF_E[] = {"OFF", "ON"};
/* IMA ADPCM sample sets (tools/gen_samples.py), native rates, zones across
 * the keyboard, loops with the ADPCM state stored at the loop start.
 * SET is P_E0 (EDIT 1, KNOB 1). */
typedef struct {
    uint32_t off, n, ls, le;     /* byte offset, samples, loop start / end (sample index) */
    uint32_t rate;               /* source rate / 44100, Q16 */
    int16_t root16;              /* root pitch in 1/16 semitone */
    int16_t pred;                /* ADPCM state at the loop start */
    uint8_t idx, lo, hi, looped; /* looped: 0 one-shot, 1 loops [ls, le] (the factory sets), 2 (2.7, user slots: the
                                  * editor's LOOP and LOOP+TAIL) loops while the note is held, then plays on to the end */
} smp_zone_t;
#define SMP_LOOP_HELD 2u
typedef struct {
    const char *name;
    uint16_t z0, nz;
} smp_set_t;
#include "felucca_samples.h"
#ifndef SMP_CODED
#define SMP_CODED 0
#endif

static const int16_t IMA_STEP[89] = {
    7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97,
    107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796,
    876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428,
    4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350,
    22385, 24623, 27086, 29794, 32767};
static const int8_t IMA_IDX[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
/* 2^(i/192), Q16: pitch ratios in 1/16 semitones, d16 >= -3072 (16 octaves down) */
static uint32_t pow2_q16(int32_t d16)
{
    uint32_t u = (uint32_t)(d16 + 192 * 16), oct = u / 192u;     /* no loop for negative d16 */
    uint32_t r = pitch_inc(1600 + u % 192u) / (pitch_inc(1600) >> 16);   /* 2^(d/192) via the pitch table */
    return oct >= 16u ? r << (oct - 16u) : r >> (16u - oct);
}

/* ---- user sample slots (loaded from the web editor into flash, see web/EDITOR_PROTOCOL.md)
 * 4 slots of 80 KiB: 3 at flash 0xA0000.., USR4 at 0xE7000 (Felucca data regions), read through the plain XIP
 * window. Slot = header (magic, count, name, data length, CRC32) + up to 16 zones in the
 * smp_zone_t layout (off relative to the slot's data at +512) + IMA ADPCM data. */
#include "../hal/fm1_xip.h"   /* relative: hostsim includes this file too */
#define SMP_USER_SLOTS 4
#define SMP_USER_BASE 0xA0000u                      /* USR1..USR3: 0xA0000..0xDBFFF */
#define SMP_USER4_BASE 0xE7000u                     /* USR4 (2.4): the free flash after the FM6 bank, 0xE7000..0xFAFFF */
#define SMP_USER_SIZE 0x14000u
#define SMP_USER_OFF(k) ((k) < 3u ? SMP_USER_BASE + (k) * SMP_USER_SIZE : SMP_USER4_BASE)
#define SMP_USER_DATA 512u
#define SMP_USER_MAGIC 0x504D5346u                  /* "FSMP" */
#define SMP_NALL (SMP_NSETS + SMP_USER_SLOTS)
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t nz, rsv;
    char name[8];
    uint32_t data_len, crc, rsv2[2];
    smp_zone_t zone[16];
} smp_user_hdr_t;                                   /* 32 + 16 x 28 = 480 B, data at +512 */
static smp_zone_t usr_zone[SMP_USER_SLOTS][16];     /* RAM copy, off rebased onto SMP_DATA */
static uint8_t usr_nz[SMP_USER_SLOTS];
static const char *const SMP_ALL_NAMES[SMP_NALL] = {SMP_SET_NAMES_INIT, "USR1", "USR2", "USR3", "USR4"};

#ifndef SMP_USER_XIP                                /* host tests: a RAM image of the slots */
#define SMP_USER_XIP(k) fm1_xip_ptr(SMP_USER_OFF((uint32_t)(k)))
#endif
static const uint8_t *smp_user_xip(uint32_t k) { return SMP_USER_XIP(k); }
#if FELUCCA_SLICE
static void slc_user_scan(uint32_t k, int valid);   /* eng_slice.c: SLICE's slice table of the slot */
#else
#define slc_user_scan(k, valid) ((void)0)
#endif
static uint32_t smp_user_gen;                       /* + 1 per slot scan (GRAIN: its seek index follows uploads) */

/* (re)read slot k from flash: valid header -> zones usable; call after boot and after an upload
 * (main loop: SLICE scans the slot's audio here) */
/* a zone of a slot header usable (inside the slot's data, well formed) */
static int smp_zone_ok(const smp_zone_t *z, uint32_t data_len)
{
    return z->off <= data_len && z->n <= 2u * SMP_USER_SIZE && z->off + (z->n + 1u) / 2u <= data_len &&
           z->idx <= 88u && z->rate && z->rate <= 4u << 16 && z->ls <= z->le && z->le < z->n && z->lo <= z->hi;
}
static void smp_user_scan(uint32_t k)
{
    const smp_user_hdr_t *h = (const smp_user_hdr_t *)smp_user_xip(k);
    static smp_zone_t zs[16];
    uint32_t i, base;
    smp_user_gen++;
    usr_nz[k] = 0;                                  /* (from here no new voice takes the slot) */
    slc_user_scan(k, 0);
    if (h->magic != SMP_USER_MAGIC || h->version != 1 || !h->nz || h->nz > 16u ||
        h->data_len > SMP_USER_SIZE - SMP_USER_DATA)
        return;
    base = (uint32_t)(uintptr_t)(smp_user_xip(k) + SMP_USER_DATA) - (uint32_t)(uintptr_t)SMP_DATA;
    for (i = 0; i < h->nz; i++) {                   /* checked in a copy: a voice still playing the slot */
        zs[i] = h->zone[i];                         /* never reads a zone that is not valid */
        if (!smp_zone_ok(&zs[i], h->data_len))
            return;                                 /* zone outside the data or malformed: slot unusable */
        zs[i].off += base;
    }
    fm1_irq_off();
    for (i = 0; i < h->nz; i++)
        usr_zone[k][i] = zs[i];
    usr_nz[k] = h->nz;
    fm1_irq_on();
    slc_user_scan(k, 1);
}

/* zone index in a voice: < 0x8000 built-in, else 0x8000 | slot << 5 | zone */
static inline const smp_zone_t *smp_zone(uint32_t zi)
{
    return zi < 0x8000u ? &SMP_ZONES[zi] : &usr_zone[(zi >> 5) & 3u][zi & 31u];
}

#if SMP_CODED
/* The built-in sets are stored coded (tools/smp_code.py): the same IMA ADPCM nibbles, each a canonical code of up to
 * SMP_CODE_BITS bits chosen by its context (the previous nibble | the sign of the one before << 4), read LSB first
 * from a 16-bit window. A zone's data is cut into blocks of 256 samples (GRAIN's GR_SEG); a block starts on a byte,
 * with the context 0 and a first bit that says it is stored raw (4 bits a nibble). A decoder's cursor: the bit in
 * SMP_DATA (24 bits) | the context << 24 | raw << 29. smp_code.py checks at build time that every nibble decodes as
 * gen_samples.py made it: the sound is the same, the data about a fifth smaller. The user slots stay raw (their
 * format, the editor's uploads: unchanged). */
#define SMP_CUR_BITS 0x00FFFFFFu
#define SMP_CUR_RAW (1u << 29)
static inline int smp_coded(const smp_zone_t *z)    /* a built-in zone: by its address (no divide) */
{
    return (uintptr_t)z - (uintptr_t)SMP_ZONES < (uintptr_t)sizeof SMP_ZONES;
}
/* the cursor at sample pos of zone z, pos a block start (a multiple of 256); a seek, not per sample */
static uint32_t smp_cur_at(const smp_zone_t *z, uint32_t pos)
{
    return smp_coded(z) ? (z->off + SMP_BLK[SMP_ZBLK[z - SMP_ZONES] + (pos >> SMP_BLOCK_LOG2)]) << 3 : 0u;
}
/* the nibble at pos (the next one: pos goes up by one from a block start or a loop start) */
static inline uint32_t smp_code_next(uint32_t pos, uint32_t *cur)
{
    uint32_t c = *cur, bit, w, code, len;
    const uint8_t *p;
    if (!(pos & ((1u << SMP_BLOCK_LOG2) - 1u))) {    /* a block starts: its byte, context 0, its raw bit */
        bit = ((c & SMP_CUR_BITS) + 7u) & ~7u;
        c = (bit + 1u) | (uint32_t)(SMP_DATA[bit >> 3] & 1u) << 29;
    }
    bit = c & SMP_CUR_BITS;
    p = SMP_DATA + (bit >> 3);
    w = ((uint32_t)p[0] | (uint32_t)p[1] << 8) >> (bit & 7u);
    if (c & SMP_CUR_RAW) {
        code = w & 15u;
        len = 4u;
    } else {
        uint32_t e = SMP_LUT[(c >> 24) & 31u][w & ((1u << SMP_CODE_BITS) - 1u)];
        code = e & 15u;
        len = e >> 4;
    }
    *cur = (bit + len) | (code | ((c >> 23) & 16u)) << 24 | (c & SMP_CUR_RAW);   /* context: this | its sign << 4 */
    return code;
}
#else
#define smp_cur_at(z, pos) 0u
#endif
/* nibble pos of zone z; cur: the decoder's cursor (built-in zones, SMP_CODED) */
static inline uint32_t smp_nib(const smp_zone_t *z, uint32_t pos, uint32_t *cur)
{
    uint32_t b;
#if SMP_CODED
    if (smp_coded(z))
        return smp_code_next(pos, cur);
#endif
    (void)cur;
    b = SMP_DATA[z->off + (pos >> 1)];
    return (pos & 1u) ? (b >> 4) : (b & 15u);
}

/* voice: ph[0] position (samples), ph[1] fraction Q16, ph[2] the decoder's cursor (a built-in zone: smp_code_next),
 * s[0] predictor, s[1] step index, s[2] previous sample, s[3] current sample, s[4] zone, s[5] (UNISON) output
 * samples before it starts */
static inline int32_t sample_next(const smp_zone_t *z, voice_t *v, int loop)
{
    uint32_t pos = v->ph[0];
    uint32_t code = smp_nib(z, pos, &v->ph[2]);
    int32_t step = IMA_STEP[(uint32_t)v->s[1] <= 88u ? v->s[1] : 88], vd = step >> 3;
    if (code & 4u)
        vd += step;
    if (code & 2u)
        vd += step >> 1;
    if (code & 1u)
        vd += step >> 2;
    v->s[0] = clamp(v->s[0] + ((code & 8u) ? -vd : vd), -32768, 32767);
    v->s[1] = clamp(v->s[1] + IMA_IDX[code & 7u], 0, 88);
    pos++;
    if (pos > z->le && z->looped && loop && (z->looped != SMP_LOOP_HELD || v->gate)) {   /* (HELD, let go: the tail) */
        pos = z->ls;
        v->s[0] = z->pred;
        v->s[1] = z->idx;
#if SMP_CODED
        if (smp_coded(z))
            v->ph[2] = SMP_LOOPCUR[z - SMP_ZONES];   /* the cursor at the loop start (smp_code.py) */
#endif
    }
    v->ph[0] = pos;
    return v->s[0];
}

static void sample_note_on(track_t *t, voice_t *v)
{
    uint32_t si = (uint32_t)t->p[P_E0] % SMP_NALL, i, zi = 0xFFFFu;
    if (si < SMP_NSETS) {
        const smp_set_t *set = &SMP_SETS[si];
        for (i = 0; i < set->nz; i++)
            if (v->note >= SMP_ZONES[set->z0 + i].lo && v->note <= SMP_ZONES[set->z0 + i].hi)
                zi = set->z0 + i;
        v->s[4] = (int32_t)(zi == 0xFFFFu ? set->z0 : zi);
    } else {                                        /* user slot: silent if empty */
        uint32_t k = si - SMP_NSETS;
        for (i = 0; i < usr_nz[k]; i++)
            if (v->note >= usr_zone[k][i].lo && v->note <= usr_zone[k][i].hi)
                zi = 0x8000u | k << 5 | i;
        v->s[4] = (int32_t)(zi == 0xFFFFu ? 0 : zi);
    }
    v->ph[0] = 0;
    v->ph[1] = 0;
    v->ph[2] = smp_cur_at(smp_zone((uint32_t)v->s[4]), 0);
    v->s[0] = 0;
    v->s[1] = 0;
    v->s[2] = v->s[3] = 0;
    v->s[5] = 0;                 /* (after Clipper 1.2) no start delay (UNISON: sample_spread) */
    v->s[6] = zi == 0xFFFFu;     /* 1 = sample ended (one-shot); a kit key with no sound stays silent */
    v->s[7] = 0;                 /* lo-pass state */
}

#ifndef SMP_STEP_MAX
#define SMP_STEP_MAX (8u << 16)   /* decodes an output sample at most (a 44.1 kHz zone 3 octaves up: 8, the cost bound as before) */
#endif
static void sample_render(track_t *t, voice_t *v, int32_t *out, uint32_t n, const vmod_t *m)
{
    const int16_t *p = t->p;
    const smp_zone_t *z = smp_zone((uint32_t)v->s[4]);
    uint32_t i, frac = v->ph[1];
    int32_t d16 = clamp(m->pitch16 + p[P_E1] * 16 - z->root16, -1536, 1536);
    uint32_t r = pow2_q16(d16), stepq = (r >> 8) * (z->rate >> 8);   /* Q16 samples per output */
    uint32_t lim = (pow2_q16(576) >> 8) * (z->rate >> 8);   /* the decode load bounded: 3 octaves up, or SMP_STEP_MAX
                                                         * source samples an output sample if that is more (a 16 kHz
                                                         * set, one zone: its pitch went flat 3 octaves over its root) */
    int32_t bits = p[P_E2], lp = 4000 + ((clamp((p[P_E4] << 8) + m->cutoff, 0, 127 << 8) * 28767) >> 15);
    int32_t drv = p[P_E6], sh = bits / 10;
    vmod_t m0;
    if (stepq > (lim > SMP_STEP_MAX ? lim : SMP_STEP_MAX))
        stepq = lim > SMP_STEP_MAX ? lim : SMP_STEP_MAX;
    if (v->s[6] || !z->n) {
        v->active = 0;
        return;
    }
    if (v->s[5]) {                                    /* (after Clipper 1.2) UNISON: this voice starts later */
        if ((uint32_t)v->s[5] >= n) {
            v->s[5] -= (int32_t)n;
            return;
        }
        i = (uint32_t)v->s[5];                        /* within this block: the rest of it, its level ramp as it was */
        v->s[5] = 0;
        m0 = *m;
        m0.amp0 = amp_at(m, i);
        m0.amp1 = m0.amp0 + (m->amp1 - m->amp0);
        m = &m0;
        out += i;
        n -= i;
    }
    if (v->ph[0] == 0 && v->ph[1] == 0 && v->s[3] == 0)
        v->s[3] = sample_next(z, v, p[P_E3]);         /* prime the interpolator */
    for (i = 0; i < n; i++) {
        int32_t s;
        frac += stepq;
        while (frac >= 65536u) {
            frac -= 65536u;
            v->s[2] = v->s[3];
            if (v->ph[0] >= z->n) {                   /* one-shot reached its end */
                v->s[6] = 1;
                v->s[3] = 0;
                break;
            }
            v->s[3] = sample_next(z, v, p[P_E3]);
        }
        s = v->s[2] + (((v->s[3] - v->s[2]) * (int32_t)(frac >> 1)) >> 15);
        if (sh)                                       /* BITS: 0 = clean, up to 12 bits removed */
            s = (s >> sh) << sh;
        if (drv)
            s = softclip(s + (((s >> 2) * (drv * 150)) >> 11));   /* = s * drv * 600 / 32768, no overflow */
        v->s[7] += mulq15(s - v->s[7], lp);           /* gentle tone control (CUT) */
        out[i] += mulq15(mulq15(v->s[7], amp_at(m, i)), VOICE_FS) << 1;
        if (v->s[6])
            break;
    }
    v->ph[1] = frac;
}


/* (after Clipper 1.2) UNISON (voice.c unison_spread): the voice starts r (Q32) of four periods of the pitch it
 * sounds later (s[5]: output samples of silence first; nothing decoded, per note): every voice read the same samples
 * from the same start, in phase (+9 dB over POLY). Four: a sample may sound lower than its key says (UP BASS: two
 * octaves). At most the time of 256 source samples (~6 .. 12 ms at its root) and of a quarter of the zone */
static void sample_spread(track_t *t, voice_t *v, uint32_t r)
{
    const int16_t *p = t->p;
    const smp_zone_t *z = smp_zone((uint32_t)v->s[4]);
    int32_t d16 = clamp(v->pitch16 + p[P_E1] * 16 - z->root16, -1536, 1536);
    uint32_t stepq = (pow2_q16(d16) >> 8) * (z->rate >> 8);   /* Q16 source samples an output sample */
    uint32_t b = pitch_inc((uint32_t)clamp(v->pitch16 + p[P_E1] * 16, 0, 2047));   /* the pitch it sounds (TUNE) */
    uint32_t d, q;                                    /* (32-bit divides: two a voice, per note) */
    if (v->s[6] || !z->n || !b || !stepq || v->ph[0] || v->ph[1])
        return;
    d = (0xFFFFFFFFu / b) << 2;                       /* four periods (output samples; < 21600 at pitch 0) */
    q = ((z->n >> 2 < 256u ? z->n >> 2 : 256u) << 16) / stepq;   /* the time of 256 source samples */
    v->s[5] = (int32_t)(((d < q ? d : q) * (r >> 16)) >> 16);   /* x r (the span shortened, not clamped: a clamp */
                                                                 /* gave many voices the same start) */
}

static const engine_t ENG_SAMPLE = {
    "SAMPLE", {"SET", "TONE"},
    {
        {"SET", F_ENUM, 0, SMP_NALL - 1, 0, SMP_ALL_NAMES, 0},
        {"TUNE", F_SEMI, -24, 24, 0, 0, 0},
        {"BITS", F_INT, 0, 127, 0, 0, 0},
        {"LOOP", F_ENUM, 0, 1, 1, N_ONOFF_E, 0},
        {"CUT", F_INT, 0, 127, 127, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
        {"DRV", F_PCT, 0, 127, 0, 0, 0},
        {"-", F_INT, 0, 0, 0, 0, 0},
    },
    SMP_PRESET_TABLE, sizeof(SMP_PRESET_TABLE) / sizeof(SMP_PRESET_TABLE[0]), -1, sample_note_on, sample_render,
    0xFFFF, {P_E0, P_E4, P_ATK, P_REL},
};
