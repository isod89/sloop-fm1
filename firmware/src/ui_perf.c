/* SPDX-License-Identifier: GPL-3.0-only */
/* The screen between TRACKS and the visualiser: on the TRACKS screen HOME opens it, SELECT steps its pages, HOME again
 * the visualiser, and once more the TRACKS screen. It is a screen of what the selected track plays:
 *
 *   OMNI track (CHORD = OMNI>n)   the chord map after FoMni's home screen (github.com/charlesvestal/fm1-fomni): the
 *                                 chord, its notes, the 16 strings and the 11 chord buttons named as the black keys
 *                                 play them (the ENV / LFO modifiers change the names as they are held)
 *   WAVE track                    the cycle the oscillator plays, drawn with its warp; two rows of four knobs:
 *                                   A  TABLE MORPH WARP AMOUNT      B  DETUNE CUTOFF RESO ENV>AMT
 *   any other track               not there: HOME goes on to the visualiser as before
 *
 * Drawn in the main loop, only when something it shows changes. KNOB 1..4 are the page's four values. */
static uint8_t perf_pg;                             /* its page (PG_*); perf_on, perf_shown_last: ui_draw.c */
static uint32_t perf_sig, perf_dials;               /* what the body showed; the dial strip's cache */
enum { PG_OMNI, PG_WAVE_A, PG_WAVE_B };

/* the pages the selected track has, as a mask */
UI_SMALL static uint32_t perf_mask(void)
{
    const track_t *t = TSEL;
    uint32_t m = 0;
    if (is_drum(t))
        return 0;
    if (omni_on(t))
        m |= 1u << PG_OMNI;
    if (t->eng_req == ENGI_WAVE)
        m |= 3u << PG_WAVE_A;
    return m;
}
/* the open page, kept to a page the track has; 0 when it has none (the screen closes) */
UI_SMALL static uint32_t perf_fix(void)
{
    uint32_t m = perf_mask(), i;
    if (!m)
        return 0;
    if (!((m >> perf_pg) & 1u)) {
        for (i = 0; i < 3u && !((m >> i) & 1u); i++)
            ;
        perf_pg = (uint8_t)i;
        ui.force = 1;
    }
    return 1;
}
static int perf_shown(void) { return perf_on && !ui.home && !ui.menu && cur_page()->scope == SC_TRK; }
UI_SMALL static void perf_open(void)
{
    perf_on = 1;
    perf_pg = 0;
    perf_fix();
    ui.force = 1;
}
/* SELECT: the next / previous page the track has (round) */
UI_SMALL static void perf_step(int32_t s)
{
    uint32_t m = perf_mask(), i, p = perf_pg;
    for (i = 0; i < 3u; i++) {
        p = (p + (s > 0 ? 1u : 2u)) % 3u;
        if ((m >> p) & 1u)
            break;
    }
    perf_pg = (uint8_t)p;
    ui.force = 1;
}

/* ------------------------------------------------------------------ what the four knobs edit */
static const uint8_t PERF_WAVE_ID[2][4] = {{P_E0, P_E1, P_E2, P_E3}, {P_E4, P_E5, P_E6, P_E7}};
static const char *const PERF_WAVE_LAB[2][4] = {{"TABLE", "MORPH", "WARP", "AMOUNT"}, {"DETUNE", "CUTOFF", "RESO", "ENV>AMT"}};
static const uint8_t PERF_OMNI_ID[4] = {P_CHORD, P_STRUM, P_TRANS, P_AMODE};
static const char *const PERF_OMNI_LAB[4] = {"STRINGS", "STRUM", "TRANSP", "ARP"};

static uint32_t perf_param(uint32_t k) { return perf_pg == PG_OMNI ? PERF_OMNI_ID[k & 3u] : PERF_WAVE_ID[perf_pg - PG_WAVE_A][k & 3u]; }
static const char *perf_label(uint32_t k) { return perf_pg == PG_OMNI ? PERF_OMNI_LAB[k & 3u] : PERF_WAVE_LAB[perf_pg - PG_WAVE_A][k & 3u]; }

/* a value as the dial strip shows it: seven characters at most */
UI_SMALL static void perf_value(uint32_t k, char *v)
{
    const track_t *t = TSEL;
    uint32_t id = perf_param(k);
    const param_desc_t *d = track_desc(t, id);
    int32_t x = t->p[id];
    const char *unit = "";
    if (perf_pg == PG_OMNI && k == 0u) {                       /* the strings' track */
        str_cpy(v, "TRACK 1", 8);
        v[6] = (char)('1' + (x - OMNI_FIRST) % (int32_t)NPART);
        return;
    }
    if (d->fmt == F_ENUM) {
        str_cpy(v, d->names[clamp(x, d->min, d->max) - d->min], 8);
        return;
    }
    param_format(d, x, v, &unit);
    if (str_len(v) + str_len(unit) <= 7u)
        str_cpy(v + str_len(v), unit, 8);
}

/* a knob turned on the open page */
UI_SMALL static void perf_knob(uint32_t k, int32_t s)
{
    track_t *t = TSEL;
    uint32_t id = perf_param(k);
    const param_desc_t *d = track_desc(t, id);
    int32_t lo = d->min, hi = d->max;
    if (perf_pg == PG_OMNI && k == 0u)
        lo = OMNI_FIRST;                                       /* (never out of OMNI from here: it is SEL's) */
    t->p[id] = (int16_t)clamp(t->p[id] + accel(EN_K1 + k, s, d->names ? 0 : d->max - d->min), lo, hi);
    ui.hot_col = (uint8_t)k;
    ui.hot_t = 40;
    if (p_lockable(id))
        ui.lock_par = (uint8_t)id;
    ml_knob(t, id);                                            /* MIDI LEARN */
}

/* SELECT and the four knobs while the screen is open (ui_input.c) */
UI_SMALL static void perf_input(void)
{
    uint32_t k, m = perf_mask();
    int32_t s;
    if (!perf_fix())
        return;
    m = perf_mask();
    if ((m & (m - 1u)) && (s = panel_enc(EN_SELECT)) != 0)     /* more than one page: SELECT turns them */
        perf_step(s);
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0)
            perf_knob(k, s);
}

/* ------------------------------------------------------------------ drawing */
static void perf_text_c(int32_t cx, int32_t y, const char *s, uint16_t c) { cv_text(cx - text_w(&FONT_S, s) / 2, y, &FONT_S, s, c); }
static void perf_box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)    /* an outline, 1 px */
{
    cv_rect(x, y, w, 1, c);
    cv_rect(x, y + h - 1, w, 1, c);
    cv_rect(x, y, 1, h, c);
    cv_rect(x + w - 1, y, 1, h, c);
}

/* the OMNI chord map */
UI_SMALL static void perf_draw_omni(void)
{
    static const char *const TYPE_NAME[4] = {"MAJOR", "MINOR", "7TH", "MINOR 7TH"};
    static const char *const SUFFIX[4] = {"", "-", "7", "-7"};
    static const int8_t TONES[4][4] = {{0, 4, 7, -1}, {0, 3, 7, -1}, {0, 4, 7, 10}, {0, 3, 7, 10}};
    const track_t *t = TSEL;
    const track_t *h = omni_harp(t);
    uint32_t ci = (uint32_t)(t - trk), hi = (uint32_t)(h - trk), p, w, held = 0, k, type = omni_type & 3u;
    int32_t x, root_pc = ((int32_t)omni_root + t->p[P_TRANS] + 120) % 12;
    uint16_t cc = TE_COL[ci % 4u], hc = TE_COL[hi % 4u];
    char b[16];
    for (k = 0; k < 27u; k++)
        if (kb_kind[k] == KS_NOTE)
            held |= 1u << k;
    /* the header: what this is, and which track plays what */
    cv_text(4, 0, &FONT_S, "OMNI", C_WHITE);
    str_cpy(b, "T1 CHORDS", sizeof b);
    b[1] = (char)('1' + ci);
    x = cv_text(52, 0, &FONT_S, b, cc);
    str_cpy(b, "T1 STRINGS", sizeof b);
    b[1] = (char)('1' + hi);
    cv_text(236 - text_w(&FONT_S, b), 0, &FONT_S, b, hc);
    (void)x;
    /* the chord: its name big, its type, its notes */
    str_cpy(b, N_NOTE[root_pc], 4);
    x = cv_text(8, 18, &FONT_L, b, cc);
    cv_text(x + 6, 34, &FONT_S, TYPE_NAME[type], TE_G4);
    {
        uint32_t n = 0;
        char nt[24];
        nt[0] = 0;
        for (k = 0; k < 4u; k++) {
            if (TONES[type][k] < 0)
                continue;
            if (n++)
                str_cpy(nt + str_len(nt), " ", 2);
            str_cpy(nt + str_len(nt), N_NOTE[(root_pc + TONES[type][k]) % 12], 4);
        }
        cv_text(236 - text_w(&FONT_S, nt), 34, &FONT_S, nt, TE_G3);
    }
    /* the strings: the white keys, low to high; the roots stand taller; a string lit while its key is down */
    for (w = 0; w < 16u; w++) {
        uint32_t n = omni_string(w, omni_root, type, h->p[P_TRANS], song.octave);
        int lit = 0, root = (int32_t)(n % 12u) == root_pc;
        int32_t sx = 9 + (int32_t)w * 14;
        for (k = 0; k < 27u; k++)
            if (((held >> k) & 1u) && punch_key(k) == (int32_t)w && kb_trk[k] == hi)
                lit = 1;
        cv_rect(sx + (lit ? 0 : 1), 58, lit ? 5 : 3, 42, lit ? hc : root ? TE_MID[hi % 4u] : TE_DIM[hi % 4u]);
        if (root)
            cv_rect(sx, 104, 5, 5, lit ? C_WHITE : hc);          /* the roots, as FoMni's plate: a dot */
    }
    /* the chord buttons: the names the black keys have now */
    for (p = 0; p < OMNI_NPAD; p++) {
        uint32_t ty = omni_pad_type(p, fm1_in.buttons);
        int on = omni_chord_key && omni_pad_of_key(omni_chord_key - 1u) == (int32_t)p;
        int cur = !on && OMNI_PAD_ROOT[p] == omni_root && ty == (omni_type & 3u);
        int32_t px = 4 + (int32_t)p * 20 + ((p >= 3u) + (p >= 5u) + (p >= 8u) + (p >= 10u)) * 3;
        uint16_t txt = on ? C_BLACK : cur ? cc : TE_G4;
        cv_rect(px, 114, 18, 44, on ? cc : TE_G1);
        if (cur)
            perf_box(px, 114, 18, 44, cc);
        perf_text_c(px + 9, 116, N_NOTE[(OMNI_PAD_ROOT[p] + t->p[P_TRANS] + 120) % 12], txt);
        perf_text_c(px + 9, 134, SUFFIX[ty], on ? C_BLACK : TE_G3);
    }
    /* the modifiers: lit while held */
    {
        int mn = (fm1_in.buttons & omni_mod_bit[0]) != 0u, sv = (fm1_in.buttons & omni_mod_bit[1]) != 0u;
        x = cv_text(8, 166, &FONT_S, "ENV: MINOR", mn ? C_WHITE : TE_G3);
        cv_text(x + 20, 166, &FONT_S, "LFO: 7TH", sv ? C_WHITE : TE_G3);
    }
}

/* the WAVE screen: the cycle as the oscillator plays it, the table's frames, and the knobs' two rows */
UI_SMALL static void perf_draw_wave(void)
{
    static int16_t cyc[232];
    const track_t *t = TSEL;
    uint32_t ti = (uint32_t)(t - trk), i, row = perf_pg - PG_WAVE_A, table = (uint32_t)clamp(t->p[P_E0], 0, WT_COUNT - 1);
    uint32_t mode = (uint32_t)clamp(t->p[P_E2], 0, WW_COUNT - 1);
    int32_t pos = clamp(t->p[P_E1] << 8, 0, 127 << 8), x;
    uint16_t c = TE_COL[ti % 4u];
    char b[16];
    cv_text(4, 0, &FONT_S, "WAVE", C_WHITE);
    str_cpy(b, "TRACK 1", sizeof b);
    b[6] = (char)('1' + ti);
    cv_text(52, 0, &FONT_S, b, c);
    cv_text(236 - text_w(&FONT_S, row ? "ROW B" : "ROW A"), 0, &FONT_S, row ? "ROW B" : "ROW A", TE_G3);
    /* the cycle */
    perf_box(3, 20, 234, 78, TE_G1);
    cv_rect(4, 59, 232, 1, TE_DIM[ti % 4u]);
    wave_preview(table, pos, mode, (int32_t)t->p[P_E3] << 8, cyc, 232);
    for (i = 0; i + 1u < 232u; i++)
        cv_line(4 + (int32_t)i, 59 - cyc[i] * 36 / 32768, 5 + (int32_t)i, 59 - cyc[i + 1u] * 36 / 32768, c);
    /* the table and the warp, and the table's frames with the morph position on them */
    cv_text(4, 100, &FONT_S, WT_NAMES[table], C_HI);
    cv_text(236 - text_w(&FONT_S, N_WAVE_WARP[mode]), 100, &FONT_S, N_WAVE_WARP[mode], mode ? C_HI : TE_G3);
    for (i = 0; i < WT_FRAMES; i++)
        cv_rect(4 + (int32_t)i * 29, 120, 27, 5, TE_DIM[ti % 4u]);
    x = 4 + (int32_t)((uint32_t)pos * (WT_FRAMES - 1u) * 29u / (127u << 8));
    cv_rect(x, 118, 27, 9, c);
    /* the two rows */
    for (i = 0; i < 2u; i++) {
        char l[40];
        uint32_t k;
        l[0] = (char)('A' + i);
        l[1] = ' ';
        l[2] = 0;
        for (k = 0; k < 4u; k++) {
            str_cpy(l + str_len(l), PERF_WAVE_LAB[i][k], 12);
            if (k < 3u)
                str_cpy(l + str_len(l), " ", 2);
        }
        cv_text(8, 134 + (int32_t)i * 18, &FONT_S, l, i == row ? C_WHITE : TE_G3);
    }
    cv_text(8, 168, &FONT_S, "SELECT: OTHER ROW", TE_G3);
}

/* the screen: the body (two bands of 92 rows) when it changed, the four dials */
UI_SMALL static void perf_draw(void)
{
    const track_t *t = TSEL;
    uint32_t sig = 2166136261u, k, held = 0, pass;
    char lab[4][8], val[4][8];
    const char *lp[4], *vp[4];
    int32_t ratio[4];
    if (!perf_shown_last) {
        perf_shown_last = 1;
        lcd_fill(0, 0, 240, 240, C_BLACK);
        ui.force = 1;
    }
    for (k = 0; k < 27u; k++)
        if (kb_kind[k] == KS_NOTE)
            held |= 1u << k;
    sig = (sig ^ perf_pg) * 16777619u;
    for (k = 0; k < P_COUNT; k++)
        if (k >= P_E0 && k <= P_E0 + 7u)
            sig = (sig ^ (uint32_t)(uint16_t)t->p[k]) * 16777619u;
    sig = (sig ^ (uint32_t)(uint16_t)t->p[P_TRANS] ^ (uint32_t)t->p[P_CHORD] << 8 ^ (uint32_t)song.octave << 16) * 16777619u;
    sig = (sig ^ held) * 16777619u;
    sig = (sig ^ ((fm1_in.buttons & (omni_mod_bit[0] | omni_mod_bit[1])) ? 1u : 0u) ^ (uint32_t)omni_root << 4 ^ (uint32_t)omni_type << 9 ^ (uint32_t)omni_chord_key << 12 ^ (uint32_t)song.sel << 20) * 16777619u;
    if (fm1_in.buttons & omni_mod_bit[0])
        sig ^= 0x5A5A0001u;
    if (fm1_in.buttons & omni_mod_bit[1])
        sig ^= 0xA5A50002u;
    if (ui.force || sig != perf_sig) {
        perf_sig = sig;
        for (pass = 0; pass < 2u; pass++) {
            cv_begin(240, 92, C_BLACK);
            cv_oy = -(int32_t)(pass * 92u);
            if (perf_pg == PG_OMNI)
                perf_draw_omni();
            else
                perf_draw_wave();
            cv_oy = 0;
            cv_blit(0, pass * 92u);
        }
    }
    for (k = 0; k < 4u; k++) {
        const param_desc_t *d = track_desc(t, perf_param(k));
        int32_t lo = d->min, hi = d->max, v = t->p[perf_param(k)];
        str_cpy(lab[k], perf_label(k), 8);
        perf_value(k, val[k]);
        if (perf_pg == PG_OMNI && k == 0u)
            lo = OMNI_FIRST;
        ratio[k] = hi > lo ? (clamp(v, lo, hi) - lo) * 1000 / (hi - lo) : 0;
        lp[k] = lab[k];
        vp[k] = val[k];
    }
    te_dials(184, lp, vp, ratio, perf_pg * 31u + 7u, &perf_dials);
}
