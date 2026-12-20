/* SPDX-License-Identifier: GPL-3.0-only */
/* Compact 240 x 240 song-order editor. All changes and flash saves require
 * stopped transport. The four existing project slots are sections A..D. */
static uint8_t song_cursor, song_store_armed, song_load_armed;
static uint8_t song_view;      /* 0 = the order, 1 = per-track pattern blocks (#142) */
static uint32_t song_store_t;   /* when REC or OCT+ asked for its confirmation (ms) */
UI_SMALL static int on_song_page(void) { return !ui.home && cur_page()->scope == SC_SONG; }
UI_SMALL static void song_sane(void)                         /* a bad chain (blank / damaged settings): defaults */
{
    uint32_t i, ok = arrangement.count >= 1u && arrangement.count <= ARR_STEPS;
    for (i = 0; ok && i < arrangement.count; i++)
        ok = arrangement.entry[i].scene < ARR_SCENES && arrangement.entry[i].bars >= 1u && arrangement.entry[i].bars <= 64u;
    if (!ok)
        arr_defaults(&arrangement);
    if (song_cursor >= arrangement.count)
        song_cursor = (uint8_t)(arrangement.count - 1u);
    arr_pat_sane();
}

/* (#142) the SONG screen's second view: which 64-step block of the shared 16-block pool (the four
 * sections' four track slots, 1024 track-steps) each track plays at this song entry. AUTO keeps the
 * scene's own block, as before. */
UI_SMALL static void song_patterns_draw(void)
{
    uint32_t k, sig = song_cursor + 17u * arrangement_enabled + 37u * song.playing +
                      71u * arrangement_clock.index + 127u * arrangement_clock.bar +
                      257u * arrangement.count + 509u * song.g[G_BPM];
    static uint32_t previous;
    char b[16];
    song_sane();
    for (k = 0; k < NTRK; k++)
        sig = sig * 31u + arr_pat[song_cursor][k];
    for (k = 0; k < ARR_SCENES; k++)
        sig = sig * 3u + (uint32_t)project_used(k);
    if (!ui.force && !ui.msg_t && sig == previous) return;
    previous = ui.msg_t ? ~sig : sig;
    cv_begin(240, 40, C_BLACK);
    cv_text(4, 4, &FONT_L, "PAT", C_WHITE);
    cv_text(76, 20, &FONT_S, "ENTRY", TE_G3);
    fmt_int(b, song_cursor + 1);
    cv_text(236 - text_w(&FONT_S, b), 20, &FONT_S, b, C_WHITE);
    cv_rect(0, 39, 240, 1, TE_G1);
    cv_blit(0, 0);
    cv_begin(240, 124, C_BLACK);
    for (k = 0; k < NTRK; k++) {
        int32_t x = (int32_t)k * 60;
        char lab[4] = {'T', (char)('1' + k), 0};
        uint8_t blk = arr_pat[song_cursor][k];
        cv_rect(x + 4, 4, 52, 3, TE_COL[k]);
        cv_text(x + 30 - text_w(&FONT_S, lab) / 2, 12, &FONT_S, lab, TE_G3);
        if (blk == ARR_PAT_AUTO) {
            cv_text(x + 30 - text_w(&FONT_S, "AUTO") / 2, 44, &FONT_S, "AUTO", TE_G3);
            cv_text(x + 30 - text_w(&FONT_S, "SCENE") / 2, 72, &FONT_S, "SCENE", TE_G4);
        } else {
            uint32_t s = (blk / NTRK) & 3u, j = blk % NTRK;
            b[0] = (char)('A' + s); b[1] = (char)('1' + j); b[2] = 0;
            cv_text(x + 30 - text_w(&FONT_L, b) / 2, 32, &FONT_L, b, TE_COL[k]);
            cv_text(x + 30 - text_w(&FONT_S, project_used(s) ? "BLOCK" : "EMPTY") / 2, 72, &FONT_S,
                    project_used(s) ? "BLOCK" : "EMPTY", project_used(s) ? TE_G4 : TE_G2);
        }
    }
    cv_blit(0, 40);
    cv_begin(240, 76, C_BLACK);
    if (ui.msg_t) {
        cv_rect(0, 4, 240, 30, C_WHITE);
        cv_text((240 - text_w(&FONT_S, ui.msg)) / 2, 11, &FONT_S, ui.msg, C_BLACK);
    } else {
        cv_text(4, 4, &FONT_S, "K1-4: pattern block", TE_G4);
        cv_text(4, 20, &FONT_S, "AUTO: scene's own", TE_G3);
        cv_text(4, 36, &FONT_S, "select: order view", TE_G3);
    }
    cv_blit(0, 164);
}

UI_SMALL static uint8_t pat_choices(uint32_t k, uint8_t *out)
{
    uint32_t s, j, n = 0;
    out[n++] = ARR_PAT_AUTO;
    for (s = 0; s < ARR_SCENES; s++) {
        if (!project_used(s))
            continue;
        if (k == TRK_DRUM) {
            out[n++] = (uint8_t)(s * NTRK + TRK_DRUM);
        } else {
            for (j = 0; j < NPART; j++)
                out[n++] = (uint8_t)(s * NTRK + j);
        }
    }
    return (uint8_t)n;
}
UI_SMALL static uint8_t pat_cycle(uint32_t k, uint8_t cur, int32_t steps)
{
    uint8_t ch[ARR_SCENES * NPART + 1], n = pat_choices(k, ch);
    uint32_t i;
    int32_t j;
    for (i = 0; i < n && ch[i] != cur; i++)
        ;
    if (i >= n)
        i = 0;
    j = ((int32_t)i + steps) % (int32_t)n;
    if (j < 0)
        j += (int32_t)n;
    return ch[(uint32_t)j];
}

/* SONG: the chain of sections (A..D in the track colours), bars of each, where the song is */
UI_SMALL static void song_screen_draw(void)
{
    song_sane();
    if (song_view) {
        song_patterns_draw();
        return;
    }
    uint32_t i, start = song_cursor > 3u ? song_cursor - 3u : 0u;
    static uint32_t previous;
    const uint16_t *SC = TE_COL;                    /* the tracks' colours (2.7.2: your theme's, when it is on) */
    uint32_t sig = song_cursor + 17u * arrangement_enabled + 37u * song.playing +
                   71u * arrangement_clock.index + 127u * arrangement_clock.bar +
                   257u * arrangement.count + 509u * song.g[G_BPM];
    char b[30];
    for (i = 0; i < arrangement.count; i++)
        sig = sig * 31u + arrangement.entry[i].scene + 7u * arrangement.entry[i].bars;
    for (i = 0; i < ARR_SCENES; i++) sig = sig * 3u + (uint32_t)project_used(i);
    if (!ui.force && !ui.msg_t && sig == previous) return;
    previous = ui.msg_t ? ~sig : sig;               /* redraw after a message expires */
    /* Draw one small band at a time: never exceed the 124-row canvas. */
    cv_begin(240, 40, C_BLACK);
    cv_text(4, 4, &FONT_L, "SONG", C_WHITE);
    cv_text(76, 20, &FONT_S, arrangement_enabled ? "song mode" : "loop mode", arrangement_enabled ? SC[3] : TE_G3);
    fmt_int(b, song.g[G_BPM]);
    cv_text(236 - text_w(&FONT_S, b) - 28, 4, &FONT_S, b, C_WHITE);
    cv_text(236 - 24, 4, &FONT_S, "bpm", TE_G3);
    cv_text(236 - text_w(&FONT_S, song.playing ? "playing" : "stopped"), 20, &FONT_S,
            song.playing ? "playing" : "stopped", song.playing ? SC[1] : TE_G3);
    cv_rect(0, 39, 240, 1, TE_G1);
    cv_blit(0, 0);
    for (i = 0; i < 5u; i++) {
        uint32_t pos = start + i;
        cv_begin(240, 26, C_BLACK);
        if (pos < arrangement.count) {
            const arr_entry_t *e = &arrangement.entry[pos];
            int selected = pos == song_cursor, used = project_used(e->scene);
            uint16_t sc = SC[e->scene & 3u];
            int32_t w;
            fmt_int(b, (int32_t)pos + 1);
            cv_text(4, 5, &FONT_S, b, selected ? C_WHITE : TE_G3);
            cv_rect(30, 3, 22, 20, used ? sc : TE_G1);   /* the section tile */
            b[0] = (char)('A' + e->scene); b[1] = 0;
            cv_text(37, 5, &FONT_S, b, used ? C_BLACK : sc);
            w = e->bars * 120 / 64 + 4;                 /* its length as a bar */
            cv_rect(60, 9, w, 8, used ? (selected ? sc : TE_G2) : TE_G1);
            fmt_int(b, e->bars);
            str_cpy(b + str_len(b), e->bars == 1 ? " bar" : " bars", 8);
            cv_text(60 + w + 6, 5, &FONT_S, used ? b : "empty", selected ? C_WHITE : TE_G3);
            if (arrangement_clock.running && arrangement_clock.index == pos) {
                cv_rect(60, 19, (int32_t)(arrangement_clock.bar + 1u) * w / (e->bars ? e->bars : 1), 2, C_WHITE);
                cv_rect(226, 9, 9, 9, SC[1]);
            }
            if (selected) cv_rect(0, 1, 240, 1, TE_G2), cv_rect(0, 24, 240, 1, TE_G2);
        }
        cv_blit(0, 42 + 26u * i);
    }
    cv_begin(240, 68, C_BLACK);
    if (ui.msg_t) {
        cv_rect(0, 4, 240, 30, C_WHITE);
        cv_text((240 - text_w(&FONT_S, ui.msg)) / 2, 11, &FONT_S, ui.msg, C_BLACK);
    } else {
        static const char *const L[4] = {"entry", "section", "bars", "length"};
        for (i = 0; i < 4u; i++) {
            cv_rect((int32_t)i * 60 + 4, 6, 52, 3, SC[i]);
            cv_text((int32_t)i * 60 + 30 - text_w(&FONT_S, L[i]) / 2, 12, &FONT_S, L[i], TE_G3);
        }
    }
    cv_text(4, 34, &FONT_S, "rec: store   save: chain", TE_G4);
    cv_text(4, 50, &FONT_S, "oct-: loop/song  oct+ x2: load", TE_G3);
    cv_blit(0, 172);
}

UI_SMALL static void song_screen_input(uint32_t pressed, uint32_t home)
{
    uint32_t k, b;
    int32_t steps;
    song_sane();
    if (home == 1u) { song_view = 0; go_home(); return; }   /* BT_TAP */
    if (panel_enc(EN_SELECT) != 0) {             /* (#142) order <-> pattern blocks */
        song_view ^= 1u;
        ui.force = 1;
    }
    for (k = 0; k < NB; k++) {
        if (!((pressed >> panel.btn[k]) & 1u)) continue;
        b = k;
        if ((b == B_PLAY || b == B_REC) && ft_owns_press())
            continue;                            /* (they close a free take: seq.c) */
        if (b == B_PLAY) {
            if (!song.playing && arrangement_enabled && !arr_valid(&arrangement, arrangement_ready())) {
                ui_message("EMPTY SECTION: REC");
            } else transport_req = song.playing ? 2 : 1;
        } else if (b == B_SEQ) {
            open_family(FAM_SEQ);
        } else if (b == B_SAVE || b == B_REC || b == B_OCTDN || b == B_OCTUP) {
            uint32_t scene = arrangement.entry[song_cursor].scene;
            if (song.playing || transport_req) { ui_message("STOP FIRST"); continue; }
            if (b == B_SAVE) {
                arrangement_save();
                song_store_armed = 0;
            } else if (b == B_OCTDN) {
                arrangement_enabled ^= 1u;
                ui_message(arrangement_enabled ? "SONG MODE" : "LOOP MODE");
            } else if (b == B_OCTUP) {                   /* load: a second press within 3 s (unsaved work goes) */
                if (song_load_armed && fm1_ms - song_store_t <= 3000u) {
                    song_load_armed = 0;
                    project_load(scene);
                } else {
                    song_load_armed = 1;
                    song_store_armed = 0;
                    song_store_t = fm1_ms;
                    ui_message("OCT+ AGAIN: LOAD");
                }
            } else if (project_used(scene) &&
                       (!song_store_armed || fm1_ms - song_store_t > 3000u)) {
                song_store_armed = 1;
                song_store_t = fm1_ms;
                ui_message("REC AGAIN: REPLACE");
            } else {
                project_save(scene);
                settings_save();
                song_store_armed = 0;
            }
        }
    }
    for (k = 0; k < 4u; k++) {
        steps = panel_enc(EN_K1 + k);
        if (!steps) continue;
        song_store_armed = 0;
        song_load_armed = 0;
        if (song_view) {                         /* (#142) per-track pattern block */
            if (song.playing || transport_req) { ui_message("STOP FIRST"); continue; }
            arr_pat[song_cursor][k] = pat_cycle(k, arr_pat[song_cursor][k], steps);
            pat_dirty = 1;
            ui.force = 1;
            continue;
        }
        if (k == 0) {
            song_cursor = (uint8_t)clamp(song_cursor + steps, 0, arrangement.count - 1);
            continue;
        }
        if (song.playing || transport_req) { ui_message("STOP FIRST"); continue; }
        if (k == 1) arrangement.entry[song_cursor].scene = (uint8_t)clamp(arrangement.entry[song_cursor].scene + steps, 0, 3);
        if (k == 2) arrangement.entry[song_cursor].bars = (uint8_t)clamp(arrangement.entry[song_cursor].bars + steps, 1, 64);
        if (k == 3) {
            arrangement.count = (uint8_t)clamp(arrangement.count + steps, 1, ARR_STEPS);
            if (song_cursor >= arrangement.count) song_cursor = arrangement.count - 1;
        }
    }
    /* Unused encoders have no hidden action on this screen. */
    panel_enc(EN_ALGO); panel_enc(EN_PRESET);
}
