/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* Parameter icons: a 12 x 12 px, 2-bit glyph left of each column label.
 * Art: assets/icons.png + icons.json -> build/gen/felucca_icons.h
 * (tools/gen_icons.py). Which icon a parameter gets is decided here, by its label.
 * FELUCCA_ICONS=0 turns them off (labels get their full width back). */
#include "felucca_icons.h"
#ifndef FELUCCA_ICONS
#define FELUCCA_ICONS (FELUCCA_ICONS_N > 0)   /* on when the atlas has icons */
#endif
#if FELUCCA_ICONS && FELUCCA_ICONS_N == 0
#error "FELUCCA_ICONS=1 but felucca_icons.h has no icons (assets/icons.png missing?)"
#endif
#define ICON_NONE 0xFFu                   /* no icon (empty column) */
#define ICON_AUTO 0xFEu                   /* draw_column: look the label up */
#define ICON_GAP 2                        /* px between the icon and the label */

#if FELUCCA_ICONS
/* Packed lookup tables: [icon + 1][ASCII chars...][0]..., terminated by 0. */
UI_SMALL static uint32_t icon_find(const uint8_t *tab, const char *s, uint32_t def)
{
    while (*tab) {
        uint32_t id = (uint32_t)*tab++ - 1u;
        const char *p = s;
        while (*tab && *p == (char)*tab) {
            tab++;
            p++;
        }
        if (!*tab && !*p)
            return id;
        while (*tab)
            tab++;
        tab++;
    }
    return def;
}

/* label -> icon. Labels shared by several parameters (RATE, WAVE, SET) are
 * told apart by descriptor in param_icon(). Unknown labels get ICON_GENERIC. */
static const uint8_t ICON_TAB[] = {
    ICON_LEVEL + 1, 'L', 'V', 'L', 0, ICON_ATTACK + 1, 'A', 'T', 'K', 0, ICON_DECAY + 1, 'D', 'E', 'C', 0,
    ICON_SUSTAIN + 1, 'S', 'U', 'S', 0, ICON_RELEASE + 1, 'R', 'E', 'L', 0, ICON_CUTOFF + 1, 'F', 'L', 'T', 0,
    ICON_PITCH + 1, 'P', 'I', 'T', 0, ICON_SHAPE + 1, 'S', 'H', 'P', 0, ICON_MOD + 1, 'F', 'X', 0,
    ICON_RATE + 1, 'R', 'A', 'T', 'E', 0, ICON_WAVE + 1, 'W', 'A', 'V', 'E', 0, ICON_PHASE + 1, 'P', 'H', 'S', 0,
    ICON_FADE + 1, 'F', 'A', 'D', 'E', 0, ICON_LEVEL + 1, 'A', 'M', 'P', 0, ICON_ARP + 1, 'M', 'O', 'D', 'E', 0,
    ICON_OCTAVE + 1, 'O', 'C', 'T', 0, ICON_GATE + 1, 'G', 'A', 'T', 'E', 0, ICON_SWING + 1, 'S', 'W', 'G', 0,
    ICON_PROB + 1, 'P', 'R', 'O', 'B', 0, ICON_HOLD + 1, 'H', 'O', 'L', 'D', 0, ICON_ORDER + 1, 'O', 'R', 'D', 0,
    ICON_PITCH + 1, 'R', 'O', 'O', 'T', 0, ICON_SCALE + 1, 'S', 'C', 'L', 0, ICON_QUANTIZE + 1, 'Q', 'N', 'T', 0,
    ICON_TRANSPOSE + 1, 'T', 'R', 'N', 0, ICON_LENGTH + 1, 'L', 'E', 'N', 0, ICON_DIVISION + 1, 'D', 'I', 'V', 0,
    ICON_DIST + 1, 'D', 'S', 'T', 0, ICON_CHORUS + 1, 'C', 'H', 'O', 0, ICON_DELAY + 1, 'D', 'L', 'Y', 0,
    ICON_REVERB + 1, 'R', 'E', 'V', 0, ICON_VOICE + 1, 'V', 'C', 'E', 0, ICON_GLIDE + 1, 'G', 'L', 'D', 0,
    ICON_GLIDE + 1, 'G', 'L', 'M', 'O', 'D', 0, ICON_ORDER + 1, 'P', 'R', 'I', 'O', 0,
    ICON_VOICE + 1, 'A', 'L', 'L', 'O', 'C', 0, ICON_DETUNE + 1, 'D', 'T', 'U', 'N', 'E', 0,
    ICON_PAN + 1, 'P', 'A', 'N', 0, ICON_MUTE + 1, 'M', 'U', 'T', 'E', 0, ICON_TEMPO + 1, 'B', 'P', 'M', 0,
    ICON_TEMPO + 1, 'C', 'L', 'K', 0, ICON_TUNE + 1, 'T', 'U', 'N', 'E', 0, ICON_TIME + 1, 'T', 'I', 'M', 'E', 0,
    ICON_FEEDBACK + 1, 'F', 'D', 'B', 'K', 0, ICON_TONE + 1, 'C', 'O', 'L', 'R', 0, ICON_MIX + 1, 'M', 'I', 'X', 0,
    ICON_SIZE + 1, 'S', 'I', 'Z', 'E', 0, ICON_DAMP + 1, 'D', 'A', 'M', 'P', 0, ICON_RATE + 1, 'C', 'R', 'T', 0,
    ICON_MOD + 1, 'C', 'D', 'P', 0, ICON_MIDI + 1, 'M', 'I', 'D', 'I', 0, ICON_TEMPO + 1, 'S', 'Y', 'N', 'C', 0,
    ICON_MIX + 1, 'R', 'O', 'U', 'T', 0, ICON_CHIP + 1, 'C', 'P', 'U', 0, ICON_SAVE + 1, 'S', 'L', 'O', 'T', 0,
    ICON_SAVE + 1, 'S', 'E', 'C', 'T', 0, ICON_LOAD + 1, 'L', 'O', 'A', 'D', 0,
    ICON_SAVE + 1, 'S', 'A', 'V', 'E', 0, ICON_WAVE + 1, 'E', 'N', 'G', 0,
    ICON_CLEAR + 1, 'C', 'L', 'R', 'S', 'Q', 0, ICON_CLEAR + 1, 'I', 'N', 'I', 'T', 0,
    ICON_CLEAR + 1, 'E', 'R', 'A', 'S', 'E', 0, ICON_MIDI + 1, 'C', 'H', 0,
    ICON_LEVEL + 1, 'L', 'E', 'V', 'E', 'L', 0, ICON_MIDI + 1, 'O', 'U', 'T', 0, ICON_MIDI + 1, 'I', 'N', 0,
    ICON_MIDI + 1, 'C', 'H', '1', 0, ICON_MIDI + 1, 'C', 'H', '2', 0, ICON_MIDI + 1, 'C', 'H', '3', 0,
    ICON_MIDI + 1, 'C', 'H', '4', 0, ICON_MIDI + 1, 'O', 'T', 'H', 'E', 'R', 0,
    ICON_TUNE + 1, 'B', 'E', 'N', 'D', 0, ICON_DETUNE + 1, 'D', 'T', 'N', 0, ICON_NOISE + 1, 'N', 'O', 'I', 'S', 0,
    ICON_CUTOFF + 1, 'C', 'U', 'T', 0, ICON_RESO + 1, 'R', 'E', 'S', 0, ICON_DRIVE + 1, 'D', 'R', 'V', 0,
    ICON_KEYTRACK + 1, 'K', 'T', 'R', 0, ICON_ALGORITHM + 1, 'A', 'L', 'G', 0, ICON_RATIO + 1, 'R', '2', 0,
    ICON_RATIO + 1, 'R', '3', 0, ICON_RATIO + 1, 'R', '4', 0, ICON_MOD + 1, 'I', 'D', 'X', 0,
    ICON_DECAY + 1, 'M', 'D', 'E', 'C', 0, ICON_FEEDBACK + 1, 'F', 'B', 0, ICON_CHIP + 1, 'C', 'H', 'I', 'P', 0,
    ICON_PULSE + 1, 'D', 'U', 'T', 'Y', 0, ICON_BITS + 1, 'C', 'R', 'S', 'H', 0, ICON_SWEEP + 1, 'S', 'W', 'P', 0,
    ICON_VIBRATO + 1, 'V', 'I', 'B', 0, ICON_ARP + 1, 'A', 'R', 'P', 0, ICON_TONE + 1, 'T', 'O', 'N', 'E', 0,
    ICON_SAMPLE + 1, 'S', 'E', 'T', 0, ICON_BITS + 1, 'B', 'I', 'T', 'S', 0, ICON_LOOP + 1, 'L', 'O', 'O', 'P', 0,
    ICON_WAVE + 1, 'W', 'A', 'V', 'E', '2', 0, ICON_SHAPE + 1, 'D', 'C', 'W', 0, ICON_ENV + 1, 'E', 'N', 'V', 0,
    ICON_MIX + 1, 'L', 'I', 'N', 'E', 0, ICON_SUB + 1, 'S', 'U', 'B', 0, ICON_FOLD + 1, 'F', 'O', 'L', 'D', 0,
    ICON_WAVE + 1, 'W', 'A', 'V', '#', 0, ICON_DECAY + 1, 'D', 'C', 'Y', 0,
    ICON_TRANSPOSE + 1, 'I', 'N', 'T', '2', 0, ICON_TRANSPOSE + 1, 'I', 'N', 'T', '3', 0,
    ICON_PULSE + 1, 'P', 'W', 0, ICON_DRAWBAR + 1, 'R', 'E', 'G', 0, ICON_LEVEL + 1, 'B', 'O', 'D', 'Y', 0,
    ICON_TONE + 1, 'T', 'O', 'P', 0, ICON_DECAY + 1, 'P', 'E', 'R', 'C', 0,
    ICON_ATTACK + 1, 'C', 'L', 'I', 'C', 'K', 0, ICON_VIBRATO + 1, 'R', 'O', 'T', 'R', 0,
    ICON_SAMPLE + 1, 'S', 'R', 'C', 0, ICON_STEPS + 1, 'S', 'T', 'A', 'R', 'T', 0,
    ICON_PITCH + 1, 'P', 'T', 'C', 'H', 0, ICON_DECAY + 1, 'D', 'C', 'A', 'Y', 0, ICON_PHASE + 1, 'P', 'O', 'S', 0,
    ICON_GRAIN + 1, 'D', 'E', 'N', 'S', 0, ICON_NOISE + 1, 'S', 'P', 'R', 'D', 0,
    ICON_VOICE + 1, 'V', 'O', 'W', 'L', 0, ICON_VOICE + 1, 'V', 'O', 'W', 'L', '2', 0,
    ICON_SWEEP + 1, 'T', 'A', 'L', 'K', 0, ICON_TRANSPOSE + 1, 'S', 'H', 'I', 'F', 'T', 0,
    ICON_PULSE + 1, 'B', 'U', 'Z', 'Z', 0, ICON_NOISE + 1, 'B', 'R', 'T', 'H', 0, ICON_RESO + 1, 'Q', 0,
    ICON_PROB + 1, 'R', 'A', 'N', 'D', 0, ICON_PITCH + 1, 'N', 'O', 'T', 'E', 0,
    ICON_PITCH + 1, 'P', 'I', 'T', 'C', 'H', 0, ICON_ACCENT + 1, 'F', 'O', 'R', 'C', 'E', 0,
    ICON_STEPS + 1, 'S', 'T', 'E', 'P', 0, ICON_ACCENT + 1, 'F', 'L', 'A', 'G', 0,
    ICON_ACCENT + 1, 'A', 'C', 'C', 0, ICON_SLIDE + 1, 'S', 'L', 'D', 0, ICON_MIDI + 1, 'U', 'S', 'B', 0,
    ICON_MIX + 1, 'T', 'R', 'A', 'C', 'K', 0, ICON_SLICE + 1, 'S', 'L', 'C', 'R', 0,
    ICON_STEPS + 1, 'P', 'A', 'T', 0, ICON_MIX + 1, 'D', 'E', 'P', 'T', 'H', 0, 0
};

UI_SMALL static uint32_t icon_for_label(const char *l)
{
    if (!l || !l[0] || l[0] == '-')
        return ICON_NONE;
    return icon_find(ICON_TAB, l, ICON_GENERIC);
}

/* WAVE / WAVE2 set to a shape: that shape's icon (value names of the engines and the LFO) */
static const uint8_t WAVE_TAB[] = {
    ICON_W_SIN + 1, 'S', 'I', 'N', 0, ICON_W_TRI + 1, 'T', 'R', 'I', 0, ICON_W_SAW + 1, 'S', 'A', 'W', 0,
    ICON_W_SQR + 1, 'S', 'Q', 'R', 0, ICON_W_PLS + 1, 'P', 'L', 'S', 0, ICON_W_PWM + 1, 'P', 'W', 'M', 0,
    ICON_W_SH + 1, 'S', '&', 'H', 0, ICON_NOISE + 1, 'N', 'O', 'I', 'S', 0, ICON_W_DSIN + 1, 'D', 'S', 'I', 'N', 0,
    ICON_W_SPLS + 1, 'S', 'P', 'L', 'S', 0, ICON_W_RSAW + 1, 'R', 'S', 'A', 'W', 0,
    ICON_W_RTRI + 1, 'R', 'T', 'R', 'I', 0, ICON_W_RTRP + 1, 'R', 'T', 'R', 'P', 0, 0
};

UI_SMALL static uint32_t param_icon(const param_desc_t *d, int32_t v)
{
    if (!d)
        return ICON_NONE;
    if (d->fmt == F_ENUM && d->names && v >= d->min && v <= d->max &&
        (str_eq(d->label, "WAVE") || str_eq(d->label, "WAVE2"))) {
        uint32_t w = icon_find(WAVE_TAB, d->names[v], ICON_NONE);
        if (w != ICON_NONE)
            return w;
    }
    if (d == &TP[P_LWAVE])
        return ICON_LFO_WAVE;                 /* "WAVE" is also the oscillator wave */
    if (d == &TP[P_ARATE] || d == &TP[P_SLRATE])
        return ICON_DIVISION;                 /* arp / SLICER RATE is a note division, not Hz */
    if (d->names == N_TRIO_MODE)
        return ICON_CUTOFF;                   /* TRIO's MODE is the filter type, not the arp mode */
#if FELUCCA_SLICE
    if (d->names == N_SLC_DIV)
        return ICON_SLICE;                    /* SLICE: DIV is the slicing, MODE the gate, REV the direction */
    if (d->names == N_SLC_MODE)
        return ICON_GATE;
    if (d->names == N_SLC_REV)
        return ICON_ORDER;
#endif
    return icon_for_label(d->label);
}

/* engine name (ENGINES[]->name, or "DRUM") -> icon */
UI_SMALL static uint32_t engine_icon(const char *name)
{
    static const uint8_t ENG_TAB[] = {
        ICON_WAVE + 1, 'A', 'N', 'A', 'L', 'O', 'G', 0, ICON_ALGORITHM + 1, 'D', 'I', 'G', 'I', 'T', 'A', 'L', 0,
        ICON_PHASE + 1, 'P', 'H', 'A', 'S', 'E', 0, ICON_BITS + 1, 'L', 'O', 'F', 'I', 0,
        ICON_SAMPLE + 1, 'S', 'A', 'M', 'P', 'L', 'E', 0, ICON_MOUTH + 1, 'V', 'O', 'I', 'C', 'E', 0,
        ICON_TRIO + 1, 'T', 'R', 'I', 'O', 0, ICON_DRAWBAR + 1, 'W', 'H', 'E', 'E', 'L', 0,
        ICON_SLICE + 1, 'S', 'L', 'I', 'C', 'E', 0, ICON_GRAIN + 1, 'G', 'R', 'A', 'I', 'N', 0,
        ICON_DRUM + 1, 'D', 'R', 'U', 'M', 0, 0
    };
    return icon_find(ENG_TAB, name, ICON_GENERIC);
}

/* 2-bit icon, ink levels 1..3 = a third .. all of colour c (blended onto background, like cv_text) */
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c)
{
    uint16_t ramp[4];
    uint32_t i, j;
    const uint8_t *p;
    if (id >= FELUCCA_ICONS_N)
        return;
    ramp[1] = swap16(rgb565_over(c, 1u, 3u));          /* (2.7: onto the background; on black as before) */
    ramp[2] = swap16(rgb565_over(c, 2u, 3u));
    ramp[3] = swap16(c);
    for (j = 0; j < ICON_CELL; j++) {
        int32_t py = y + (int32_t)j + cv_oy;
        if ((uint32_t)py >= cv_h)
            continue;
        p = ICON_ROWS[ICON_DATA[id][j]];
        for (i = 0; i < ICON_CELL; i++) {
            uint32_t v = (p[i >> 2] >> (6u - 2u * (i & 3u))) & 3u;
            int32_t px = x + (int32_t)i;
            if (v && (uint32_t)px < cv_w)
                cv_px[(uint32_t)py * cv_w + (uint32_t)px] = ramp[v];
        }
    }
}
#else
UI_SMALL static uint32_t icon_for_label(const char *l) { (void)l; return ICON_NONE; }
UI_SMALL static uint32_t param_icon(const param_desc_t *d, int32_t v) { (void)d; (void)v; return ICON_NONE; }
UI_SMALL static uint32_t engine_icon(const char *name) { (void)name; return ICON_NONE; }
UI_SMALL static void cv_icon(int32_t x, int32_t y, uint32_t id, uint16_t c) { (void)x; (void)y; (void)id; (void)c; }
#endif
