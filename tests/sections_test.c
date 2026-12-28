/* SPDX-License-Identifier: GPL-3.0-only */
/* SPOOL: the eight sections on the whole firmware (editor_host.c: the UI, the sequencer, the storage on a RAM image of
 * the flash): stored and loaded while it plays, kept over a power-off, a track's pattern picked from another section,
 * chains and songs past D, the backup; each drum sound's LEVEL and PAN; the metronome's level. */
#define DS_KITS_PLAIN          /* (the kits as designed too: DS_KITS) */
#include "editor_host.c"

static int fails;
static void check(int ok, const char *what)
{
    printf("sections: %-88s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}
static void frames(uint32_t n) { while (n--) ui_frame(); }
static void song_key(uint32_t w) { layer_key(LY_SONG, key_of_white(w), 1); layer_key(LY_SONG, key_of_white(w), 0); }
static uint32_t key_play(uint32_t s) { return s < 4u ? s : s + 4u; }          /* A..D keys 1-4, E..H keys 9-12 */
static void quiet_and_flush(void)                      /* stopped, silent, the panel left alone: the flash writes happen */
{
    transport_req = 2;
    frames(800);
}
static void power_cycle(void)                          /* the RAM gone, the flash as it is */
{
    memset(proj_slot, 0xA5, sizeof proj_slot);
    memset(proj_more, 0, sizeof proj_more);
    arr_defaults(&arrangement);
    click_x = 0;
    song.g[G_CLICK] = CLICK_DEF;
    persist_boot();
}
/* a loop whose every track says which section it is: note 40 + s on step s, LEN 16 (the drums: lane s) */
static void loop_make(uint32_t s)
{
    uint32_t k, i;
    for (k = 0; k < NTRK; k++) {
        steps_clear(&trk[k]);
        trk[k].p[P_SLEN] = 16;
        for (i = 0; i < 16u; i += 4u) {
            if (k == TRK_DRUM) {
                dstep_set(&trk[k].dstep[i], s, LV_NORM, 0);
            } else {
                step_t *q = &trk[k].step[i];
                q->n = 1, q->note[0] = (uint8_t)(40u + s), q->time = ST_NOTE, q->vel = 100;
            }
        }
    }
    for (k = 0; k < NPART; k++)
        trk[k].p[P_LEVEL] = (int16_t)(60 + (int32_t)s);
}
static int loop_is(uint32_t k, uint32_t s)
{
    return k == TRK_DRUM ? dstep_has(&trk[k].dstep[0], s) && !dstep_has(&trk[k].dstep[0], (s + 1u) & 7u)
                         : trk[k].step[0].n == 1u && trk[k].step[0].note[0] == 40u + s;
}
static int all_are(uint32_t s) { return loop_is(0, s) && loop_is(1, s) && loop_is(2, s) && loop_is(3, s); }

/* one hit of lane l: the peak left and right */
static void hit(uint32_t l, int32_t *pl, int32_t *pr)
{
    static int32_t o[CTL * 2];
    uint32_t q, i;
    for (q = 0; q < 800u; q++)
        mix_block(o, CTL);
    *pl = *pr = 0;
    drum_on(LANE_NOTE[l], 110);
    for (q = 0; q < 300u; q++) {
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++) {
            int32_t a = o[2u * i] < 0 ? -o[2u * i] : o[2u * i], b = o[2u * i + 1u] < 0 ? -o[2u * i + 1u] : o[2u * i + 1u];
            *pl = a > *pl ? a : *pl, *pr = b > *pr ? b : *pr;
        }
    }
}

int main(void)
{
    uint32_t s, i, n;
    int ok = 1;
    harness_init();
    go_home();
    frames(4);

    /* ---- stored while it plays (the SAVE layer), written once it is quiet, there after a power-off */
    transport_req = 1;
    frames(4);
    for (s = 0; s < 8u; s++) {
        uint32_t e0 = fl_erases;
        fm1_irq_off();
        loop_make(s);
        fm1_irq_on();
        if (s < 4u)
            song_key(4u + s);                          /* keys 5-8, as in 2.8.5 */
        else
            song_key(14), song_key(key_play(s));       /* key 15, then the section */
        ok &= project_used(s) && fl_erases == e0 && song.playing && !sec_to;
        frames(3);
    }
    check(ok, "A..H stored while it plays, no flash written meanwhile (keys 5-8; 15 then the section)");
    song_key(14), song_key(8);
    check(sec_armed == 5u && sec_to, "a section that is used asks again before it is replaced");
    song_key(14);
    quiet_and_flush();
    check(!sec_dirty && !fl_bad, "stopped and quiet: all eight written");
    power_cycle();
    for (s = 0, ok = 1; s < 8u; s++) {
        song_key(key_play(s));                         /* stopped: loaded at once */
        ok &= all_are(s) && trk[1].p[P_LEVEL] == (int16_t)(60 + (int32_t)s) && live_sec == (int8_t)s;
    }
    check(ok, "after a power-off all eight load, each its own");

    /* ---- SAVE > SECTION while it plays */
    song_key(0);
    transport_req = 1;
    frames(20);
    song.g[G_SLOT] = 6;
    project_load(5);
    ok = all_are(0) && live_req == 5;
    frames(160);                                       /* (a bar at 120: 2 s) */
    check(ok && all_are(5) && song.playing, "SAVE > SECTION > LOAD while it plays: section F, on the next bar");
    trk[0].step[1] = trk[0].step[0];
    project_save(5);
    check(song.playing && sect(5)->t[0].step[1].n == 1u, "SAVE > SECTION > SAVE while it plays");

    /* ---- MORPH: the next section arrives over bars; the screen, the knobs and a project have it from the start */
    {
        static int32_t o[CTL * 2];
        int32_t q, half = 0, was;
        int16_t sv[MO_N];
        uint32_t left;
        song_key(0);
        frames(160);
        song.g[G_MORPH] = 2;                           /* 2 bars */
        ok = all_are(0) && !mo.left;
        song_key(key_play(7));                         /* A (LEVEL 60) -> H (67) */
        for (i = 0; i < 400u && !mo.left; i++)
            frames(1);
        left = mo.left;
        q = morph_in(&trk[1], sv), was = trk[1].p[P_LEVEL], morph_out(&trk[1], sv, q);
        ok &= all_are(7) && trk[1].p[P_LEVEL] == 67 && was == 60 && left > 7u * BEAT_U && mo.len == 8u * BEAT_U;
        project_save(7);
        ok &= sect(7)->t[1].p[P_LEVEL] == 67;
        for (i = 0; i < 40000u && mo.left; i++) {
            mix_block(o, CTL);
            if (mo.left < mo.len / 2u && !half)
                q = morph_in(&trk[1], sv), half = trk[1].p[P_LEVEL], morph_out(&trk[1], sv, q);
        }
        printf("  morph: LEVEL 60 -> 67 over 2 bars: %d as it starts, %d half way, then %d\n", was, half, trk[1].p[P_LEVEL]);
        ok &= (half == 63 || half == 64) && !mo.left && trk[1].p[P_LEVEL] == 67 && song.playing;
        check(ok, "MORPH: a section's sounds arrive over 2 bars, its notes at once; saved on the way: whole");
        song.g[G_MORPH] = 3;                           /* 4 bars */
        song_key(0);
        for (i = 0; i < 400u && !mo.left; i++)
            frames(1);
        for (i = 0; i < 40000u && mo.left > mo.len / 2u; i++)
            mix_block(o, CTL);
        song_key(key_play(7));                         /* another one while it is half way: from there */
        for (i = 0; i < 400u && !all_are(7); i++)
            frames(1);
        q = morph_in(&trk[1], sv), was = trk[1].p[P_LEVEL], morph_out(&trk[1], sv, q);
        check(was > 60 && was < 67, "MORPH: changed again on the way: from where it is");
        song.g[G_GLUE] = 77, song.g[G_TEMPER] = 2, song.g[G_RTYPE] = 2, song.g[G_MORPH] = 6, song.g[G_WIDTH] = 63;
        project_save(2);
        song.g[G_GLUE] = song.g[G_TEMPER] = song.g[G_RTYPE] = song.g[G_MORPH] = song.g[G_WIDTH] = 0;
        proj_apply(sect(2), 0);
        ok = !song.g[G_GLUE] && !song.g[G_MORPH];
        proj_apply(sect(2), 1);
        ok &= song.g[G_GLUE] == 77 && song.g[G_TEMPER] == 2 && song.g[G_RTYPE] == 2 && song.g[G_MORPH] == 6 && song.g[G_WIDTH] == 63 &&
              trk[TRK_DRUM].p[P_CHORD] == TP[P_CHORD].def;
        check(ok, "GLUE, TEMPR, ROOM = SPRNG and MORPH: kept by a project, left alone by a section");
        song.g[G_GLUE] = song.g[G_TEMPER] = song.g[G_RTYPE] = song.g[G_MORPH] = song.g[G_WIDTH] = 0;
        proj_apply(sect(2), 0), loop_make(2), project_save(2);
    }

    /* ---- one track's pattern from another section */
    song_key(0);
    frames(160);
    ok = all_are(0);
    encs[panel.enc[EN_K2]] = 2;
    layer_knobs(LY_SONG);                              /* a detent or two: one section on */
    ok &= loop_is(1, 0);
    n = trk_req[1];
    frames(160);
    check(ok && n >= 2u && loop_is(1, n - 1u) && loop_is(0, 0) && loop_is(2, 0) && loop_is(3, 0) && trk[1].p[P_LEVEL] == 60 && trk_sec[1] == n && trk_sec[0] == 1,
          "SAVE + KNOB 2 while it plays: track 2's pattern from the next section, on the bar; its sound and the rest stay");
    for (i = 0; i < 12u; i++) {
        encs[panel.enc[EN_K4]] = 1;
        layer_knobs(LY_SONG);
    }
    frames(160);
    check(loop_is(3, 7) && loop_is(0, 0) && song.playing, "... KNOB 4: the drums', up to H");
    song_key(14), song_key(9);                         /* the mixture as section F (it is used: again) */
    song_key(9);
    check(sect(5)->t[1].step[0].note[0] == 39u + n && sect(5)->t[0].step[0].note[0] == 40u && live_sec == 5, "the mixture stored as a section of its own");
    transport_req = 2;
    frames(8);
    encs[panel.enc[EN_K1]] = 1;
    layer_knobs(LY_SONG);
    frames(1);
    check(!loop_is(0, 0) || trk_sec[0] == 7u, "stopped: at once");
    encs[panel.enc[EN_K1]] = 0;
    proj_more[2].magic = 0;                            /* G empty: the knob steps over it */
    trk_sec[2] = 6;
    encs[panel.enc[EN_K3]] = 1;
    layer_knobs(LY_SONG);
    check(trk_sec[2] == 8u && loop_is(2, 7), "an empty section is stepped over");
    proj_fetch(6);
    check(project_used(6), "(and read again from the flash)");

    /* ---- a pick lands in step: a four-bar pattern joined at bar 3 plays its bar 3 */
    song_key(1);
    trk[0].p[P_SLEN] = 64;
    for (i = 0; i < 64u; i += 16u)
        trk[0].step[i] = trk[0].step[0], trk[0].step[i].note[0] = (uint8_t)(70u + i / 16u);
    section_store(4);
    song_key(1);
    transport_req = 1;
    frames(1);
    while (clk_beat < 5u) ui_frame();                  /* in bar 2 */
    trk_req[0] = 5;
    while (clk_beat < 9u) ui_frame();                  /* in bar 3 */
    check(trk[0].p[P_SLEN] == 64 && trk[0].seq_idx / 16u == 2u && trk[1].seq_idx < 8u, "a long pattern joins in its own bar 3");

    /* ---- a chain and a song past D */
    transport_req = 2;
    frames(8);
    for (s = 4; s < 8u; s++)
        loop_make(s), section_store(s);
    song_key(0);
    transport_req = 1;
    frames(8);
    fm1_in.buttons |= ly_bit[LY_SONG];
    song_key(8), song_key(11);                         /* SAVE held: E, H */
    fm1_in.buttons &= ~ly_bit[LY_SONG];
    chain_release();
    n = 0;
    for (i = 0; i < 700u; i++) {
        ui_frame();
        if (all_are(4)) n |= 1u;
        if (all_are(7)) n |= 2u;
        if (i > 200u && !all_are(4) && !all_are(7)) n |= 4u;
    }
    check(n == 3u && chain_n == 2u, "SAVE held, two sections tapped: the chain E H");
    transport_req = 2;
    frames(8);
    arrangement.count = 3, arrangement.loop = 0;
    arrangement.entry[0].scene = 6, arrangement.entry[1].scene = 1, arrangement.entry[2].scene = 7;
    arrangement.entry[0].bars = arrangement.entry[1].bars = arrangement.entry[2].bars = 1;
    song_kept = 0;
    arrangement_enabled = 1;
    transport_req = 1;
    for (i = 0, n = 0; i < 500u; i++) {
        ui_frame();
        if (n == 0u && all_are(6)) n = 1;
        if (n == 1u && all_are(1)) n = 2;
        if (n == 2u && all_are(7)) n = 3;
    }
    check(n == 3u && !song.playing, "a song G B H plays to its end");
    arrangement_enabled = 0;
    song_dirty = 1;
    quiet_and_flush();
    power_cycle();
    check(arrangement.count == 3u && arrangement.entry[0].scene == 6u, "the song with sections past D kept over a power-off");

    /* ---- the backup: E..H after the rest, only while they hold something */
    {
        uint32_t len, used = 0;
        static uint8_t keep[sizeof(project_t)];
        const uint8_t *p = ed_bk_obj(15, &len);
        for (i = 12; i < 16u; i++)
            used += ed_bk_obj(i, &len) != 0 && len == sizeof(project_t);
        memcpy(keep, p, sizeof keep);
        ok = used == 4u && project_restore(7, keep, 0) == 0 && !project_used(7) && (ed_bk_obj(15, &len), !len);
        ok &= project_restore(7, keep, sizeof keep) == 0 && project_used(7) && !memcmp(sect(7), keep, sizeof keep);
        check(ok, "the backup holds E..H; H emptied and restored");
    }
    project_erase(4);
    power_cycle();
    check(!project_used(4) && project_used(5) && project_used(0), "E erased: empty after a power-off too, its neighbours not");

    /* ---- the metronome's level: a setting of the FM-1 */
    song.g[G_CLICK] = 3;
    quiet_and_flush();
    power_cycle();
    check(song.g[G_CLICK] == 3 && midi_set[8] == 0u, "the CLICK level kept over a power-off");
    song.g[G_CLICK] = CLICK_DEF;
    {
        uint8_t mp[MIDI_PART];
        click_x = 0;
        midi_part_fill(mp);
        check(midi_part_default(mp), "... as it comes: the settings are 2.8.5's, byte for byte");
    }

    /* ---- each drum sound's LEVEL and PAN */
    {
        int32_t l0, r0, l1, r1, l2, r2, a, b;
        transport_req = 2;
        frames(4);
        song.g[G_DRLVL] = 60;
        song.g[G_DRREV] = song.g[G_DRDLY] = 0;
        for (i = 0, ok = 1; i < 2u; i++) {             /* a sampled kit, a synthesised one */
            TDRUM->p[P_E0] = (int16_t)(i ? DRUM_SAMPLED : 0u);
            memset(drum_lv, 0, sizeof drum_lv), memset(drum_pan, 0, sizeof drum_pan);
            hit(2, &l0, &r0);
            drum_lv[2] = -3;
            hit(2, &l1, &r1);
            ok &= l0 > 2000 && l1 * 100 / l0 >= 43 && l1 * 100 / l0 <= 57;   /* -6 dB (each hit's noise is its own) */
            hit(4, &a, &b);
            drum_lv[2] = 0, drum_pan[2] = 7;
            hit(2, &l2, &r2);
            ok &= l2 * 20 < r2 && r2 * 100 / r0 >= 85;
            drum_pan[2] = -7;
            hit(2, &l2, &r2);
            ok &= r2 * 20 < l2;
            drum_pan[2] = 0, drum_lv[2] = DRUM_LV_MIN;
            hit(2, &l2, &r2);
            ok &= l2 < 40 && a > 500;
        }
        check(ok, "a drum sound's LEVEL (-6 dB, off) and PAN (left, right), sampled and synthesised");
        for (i = 0; i < DRUM_LANES; i++)
            drum_lv[i] = (int8_t)((int32_t)(i % 16u) - 12), drum_pan[i] = (int8_t)((int32_t)(i % 15u) - 7);
        section_store(2);
        memset(drum_lv, 0, sizeof drum_lv), memset(drum_pan, 0, sizeof drum_pan);
        section_load(2);
        for (i = 0, ok = 1; i < DRUM_LANES; i++)
            ok &= drum_lv[i] == (int8_t)((int32_t)(i % 16u) - 12) && drum_pan[i] == (int8_t)((int32_t)(i % 15u) - 7);
        sect(2)->t[TRK_DRUM].p[P_LRATE] ^= 1;          /* (a project of 2.8.5: other values there, no mark) */
        sect(2)->sum = proj_sum(sect(2));
        section_load(2);
        for (i = 0; i < DRUM_LANES; i++)
            ok &= !drum_lv[i] && !drum_pan[i];
        check(ok, "kept with the section; one without them: level and centred");
    }

    /* ---- DRUMS > SYNTH: a sound of a SYN kit made on the FM-1 */
    {
        dsu_kit_t was;
        const dkit_t *f;
        uint32_t v, c;
        transport_req = 2;
        frames(8);
        song.sel = TRK_DRUM;
        studio_open(SC_DRUM);
        TDRUM->p[P_E0] = (int16_t)(DRUM_SYN + 1u);
        drum_page = DP_FEEL;
        encs[panel.enc[EN_SELECT]] = 1;
        frames(2);
        check(drum_page == DP_SYNTH && drum_pages() == 6u, "DRUMS: SELECT right of FEEL: SYNTH, on a kit SYN1..SYN4");
        drum_lane = 2, ds_f = 1;
        was = dsu.k[1];
        dsu_dirty = 0;
        encs[panel.enc[EN_K3]] = 1;
        frames(1);
        check(dsu.k[1].s[1].pitch == was.s[1].pitch + 1u && dsu_dirty, "SYNTH: KNOB 3 turns the value KNOB 2 picked (the snare's PITCH)");
        encs[panel.enc[EN_K4]] = 3;
        frames(1);
        f = &DS_KITS[2];
        ok = !memcmp(&dsu.k[1].s[1], &f->s[1], sizeof(dsnd_t));
        encs[panel.enc[EN_K4]] = -3;
        frames(1);
        check(ok && dsu.k[1].s[1].pitch == was.s[1].pitch + 1u, "SYNTH: KNOB 4: another kit's sound; back to the left: yours again");
        for (v = 0, ok = 1; v < DS_NF; v++)            /* every value, end to end, each inside what the voices take */
            for (c = 0; c < 2u; c++) {
                sfield_t q;
                dsnd_t d;
                ds_f = (uint8_t)v;
                for (i = 0; i < 40u; i++)
                    syn_knob(2, c ? -20 : 20);
                {
                    const uint8_t *b = syn_byte(&q);
                    ok &= sf_get(b, &q) == (c ? q.lo : q.lo + q.n);
                }
                d = dsu.k[1].s[1];
                dsu_fix_sound(&d);
                ok &= !memcmp(&d, &dsu.k[1].s[1], sizeof d);
            }
        for (i = 0; i < DS_LANES; i++)
            ok &= i == 1u || !memcmp(&was.s[i], &dsu.k[1].s[i], sizeof(dsnd_t));
        check(ok, "SYNTH: all 26 values end to end, each one the voices take, no other sound touched");
        dsu.k[1].s[1] = was.s[1], dsu.k[1].s[1].pitch = 77;
        dsu_dirty = 1, settings_later = 1;
        quiet_and_flush();
        ok = !dsu_dirty;
        power_cycle();
        check(ok && dsu.k[1].s[1].pitch == 77u && !memcmp(&dsu.k[0], &dsu.k[0], 1), "SYNTH: kept by itself once it is quiet, there after a power-off");
        TDRUM->p[P_E0] = 0;
        studio_open(SC_DRUM);
        drum_page = DP_SYNTH;
        frames(2);
        check(drum_page == 2, "a kit that is not yours: no SYNTH page");
    }
    /* ---- EDIT > PATCH: the FM6 patch on the FM-1, stored into the bank */
    {
        uint8_t was[FP_SIZE + 1u];
        uint32_t v, pg, c;
        transport_req = 2;
        go_home();
        song.sel = 0;
        set_engine(ENGI_FM6);
        frames(40);
        trk[0].p[P_E7] = 2;                            /* F3 */
        frames(4);
        memcpy(was, fm6_patch[0], sizeof was);
        for (pg = 0; pg < NPAGES && PAGES[pg].graph != GR_PATCH; pg++) ;
        ok = page_shown(&PAGES[pg]);
        ui.page = (uint8_t)pg, ui.home = 0;
        page_entered();
        frames(2);
        ok &= ui.page == pg;
        edit_param(0, -9), edit_param(1, -40);         /* OP1, LEVEL */
        c = fm6_patch[0][5u * FP_OP + FP_OL];
        edit_param(2, c > 50u ? -1 : 1);
        ok &= fm6_patch[0][5u * FP_OP + FP_OL] == (c > 50u ? c - 1u : c + 1u) && fm6_edited == 1u;
        for (i = 0, n = 0; i < FP_SIZE; i++)
            n += was[i] != fm6_patch[0][i];
        check(ok && n == 1u, "EDIT > PATCH: KNOB 1 the operator, KNOB 2 its value, KNOB 3 turns it");
        frames(8);
        check(fm6_edited && fm6_patch[0][5u * FP_OP + FP_OL] != c, "... it stays while PTCH does");
        edit_param(3, 1);
        ok = !fm6_bank_has(0) && ui.arm == 0xE9u;
        edit_param(3, 1);
        frames(4);
        check(ok && fm6_bank_has(0) && trk[0].p[P_E7] == (int16_t)FM6_NFACTORY && !fm6_edited && fm6_patch[0][5u * FP_OP + FP_OL] != c,
              "STORE asks again, then: the first free bank slot, PTCH on it");
        edit_param(2, c > 50u ? -1 : 1);
        edit_param(3, -1), edit_param(3, -1);
        check(fm6_bank_has(1) && trk[0].p[P_E7] == (int16_t)FM6_NFACTORY + 1, "STORE left: a new slot, the first one stays");
        for (c = 0, ok = 1; c < 2u; c++)
            for (v = 0; v < 7u; v++) {
                edit_param(0, -9), edit_param(0, (int32_t)v);
                edit_param(1, -40);
                for (i = 0; i < (v == 6u ? 19u : 21u); i++) {
                    uint32_t k;
                    uint8_t *b;
                    const sfield_t *q;
                    for (k = 0; k < 20u; k++)
                        edit_param(2, c ? -20 : 20);
                    q = fm_field(0, &b);
                    ok &= b[q->off] == (c ? 0u : fm6_max((uint32_t)(b - fm6_patch[0]) + q->off));
                    edit_param(1, 1);
                }
                audio_blocks(4);
            }
        for (i = 0, n = 0; i < FP_NAME; i++)
            n += fm6_patch[0][i] == 0;
        check(ok && n == FP_NAME, "all 145 values reached, each to both its ends");
        memcpy(fm6_patch[0], was, sizeof was);
        transport_req = 1;
        frames(4);
        n = fm6_bank_used;
        edit_param(3, 1), edit_param(3, 1);
        check(fm6_bank_used == n && song.playing, "playing: nothing is written");
        transport_req = 2;
        quiet_and_flush();
        power_cycle();
        check(fm6_bank_has(0) && fm6_bank_has(1), "the bank is there after a power-off");
    }
    /* ---- PAGES MAIN */
    {
        uint32_t fam, all = 0, mainp = 0;
        for (n = 0, ok = 1; n < NENGINES; n++) {       /* (SPACE's first id is EDIT > FILTER's number: it was hidden so once) */
            const uint8_t e0 = trk[0].eng_req;
            trk[0].eng_req = (uint8_t)n;
            for (i = 0; i < NPAGES; i++)
                ok &= PAGES[i].scope == SC_ENGINE || PAGES[i].id[0] == P_FTYPE && PAGES[i].scope == SC_TRACK || page_shown(&PAGES[i]);
            trk[0].eng_req = e0;
        }
        check(ok, "PAGES ALL: every page but PATCH and ANALOG's FILTER is there on every engine");
        for (i = 0; i < NPAGES; i++) all += (uint32_t)page_shown(&PAGES[i]);
        mi_set(MI_PAGES, -1);
        for (i = 0; i < NPAGES; i++) mainp += (uint32_t)page_shown(&PAGES[i]);
        for (fam = 0, ok = 1; fam < NPAGES; fam++) ok &= page_shown(&PAGES[page_first(PAGES[fam].fam)]);
        check(ok && pages_main && mainp + 12u == all, "menu PAGES MAIN: twelve pages fewer, every button still opens one");
        menu_close();
        quiet_and_flush();
        pages_main = 0;
        power_cycle();
        ok = pages_main == 1u;
        mi_set(MI_PAGES, 1);
        check(ok && !pages_main, "... kept over a power-off");
    }
    printf("%s\n", fails ? "SECTIONS TEST FAILED" : "sections test passed");
    return fails != 0;
}
