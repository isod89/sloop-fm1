/* SPDX-License-Identifier: GPL-3.0-only */
/* The OMNI chord map and the WAVE screen (firmware/src/ui_perf.c): HOME on HOME, the pages, the knobs, the visualiser
 * after them; with a directory argument it also writes the screens as PPM files.
 *   cc -O2 -w -Ibuild/gen -Ifirmware/src tests/perf_test.c -lm && ./a.out [dir] */
#define UI_PAGES_HARNESS_ONLY 1
#include "ui_pages_test.c"
static int fails;
static void ok(int c, const char *w) { printf("perf: %-84s %s\n", w, c ? "ok" : "FAIL"); fails += !c; }
static void shot(const char *n) { if (outdir) { ui.msg_t = 0; ui.force = 1; frame(); ppm(n); } }
static void load(int t, const char *n)
{
    for (uint32_t i = 0; i < NENGINES; i++)
        for (uint32_t k = 0; k < ENGINES[i]->npresets; k++)
            if (!strcmp(ENGINES[i]->presets[k].name, n)) {
                set_engine_of(&trk[t], i); apply_preset_to(&trk[t], k); trk[t].engine = trk[t].eng_req; return;
            }
    fprintf(stderr, "? %s\n", n); exit(1);
}
static void keys_down(uint32_t m) { fm1_in.notes = m; frames(3); }
int main(int argc, char **argv)
{
    uint32_t i;
    outdir = argc > 1 ? argv[1] : 0;
    panel = PANEL_DEFAULT; layers_init(); settings.palette = 0; palette_set(0);
    host_tracks_init();
    for (i = 0; i < NPART; i++) { set_engine_of(&trk[i], TRK_DEF[i][0]); apply_preset_to(&trk[i], TRK_DEF[i][1]); trk[i].engine = trk[i].eng_req; }
    load(0, "OMNI HARP"); load(1, "OMNI ORGAN");
    trk[1].p[P_CHORD] = OMNI_FIRST;                      /* track 2: chords, track 1: strings */
    song.sel = 1; go_home(); frames(4);

    ok(perf_mask() == 7u, "OMNI track whose sound is WAVE: the chord map and the WAVE rows");
    ok(!perf_on && !vis_on, "TRACKS screen to start with");
    tap(B_HOME); frames(2);
    ok(perf_on && perf_shown() && !vis_on, "HOME on the TRACKS screen: the OMNI chord map");
    shot("omni_idle");
    keys_down(1u << 3);                                    /* the C button */
    ok(omni_chord_key == 4u, "a chord button held: the map is live");
    shot("omni_c_held");
    keys_down((1u << 3) | (1u << 0) | (1u << 4));          /* two strings */
    shot("omni_strum");
    keys_down(0);
    fm1_in.buttons |= BT(B_ENV); keys_down(1u << 8);       /* ENV held + the Dm button: D minor... under minor: Dm */
    shot("omni_minor");
    fm1_in.buttons &= ~BT(B_ENV); keys_down(0);
    fm1_in.buttons |= BT(B_LFO); keys_down(1u << 5);        /* LFO held + the G button: G7 (the 7th names show) */
    shot("omni_7th_held");
    keys_down(0); fm1_in.buttons &= ~BT(B_LFO); frames(3);
    ok(perf_shown() && perf_pg == PG_OMNI, "ENV / LFO used with a chord button do not open their pages");

    /* the knobs: STRINGS track, STRUM, TRANSPOSE, ARP */
    encs[panel.enc[EN_K1]] = 1; frame();
    ok(trk[1].p[P_CHORD] == OMNI_FIRST + 1, "KNOB 1: the strings' track (OMNI>2)");
    encs[panel.enc[EN_K1]] = -5; frame();
    ok(trk[1].p[P_CHORD] == OMNI_FIRST, "KNOB 1 never leaves OMNI (stops at OMNI>1)");
    encs[panel.enc[EN_K3]] = 2; frame();
    ok(trk[1].p[P_TRANS] == 2, "KNOB 3: transpose");
    trk[1].p[P_TRANS] = 0; frame();
    encs[panel.enc[EN_K4]] = 1; frame();
    ok(trk[1].p[P_AMODE] == 1, "KNOB 4: the chord track's ARP mode");
    trk[1].p[P_AMODE] = 0;
    int32_t bpm = song.g[G_BPM];
    encs[panel.enc[EN_SELECT]] = 1; frame();
    ok(song.g[G_BPM] == bpm || perf_pg == PG_OMNI, "SELECT with one page: nothing taken from it");

    tap(B_HOME); frames(2);
    ok(!perf_on && vis_on, "HOME again: the visualiser");
    tap(B_HOME); frames(2);
    ok(!perf_on && !vis_on, "HOME again: the TRACKS screen");

    /* a WAVE track */
    song.sel = 0; go_home(); frames(4);
    load(0, "WT MORPH");
    ok(perf_mask() == 6u, "WAVE track: its two rows");
    tap(B_HOME); frames(2);
    ok(perf_on && perf_pg == PG_WAVE_A, "HOME: the WAVE screen, row A");
    shot("wave_a");
    encs[panel.enc[EN_K1]] = 1; frame();
    ok(trk[0].p[P_E0] == 1, "KNOB 1 on row A: the table");
    encs[panel.enc[EN_K2]] = 10; frame();
    ok(trk[0].p[P_E1] > 40, "KNOB 2: the morph position");
    encs[panel.enc[EN_K3]] = 1; frame();
    ok(trk[0].p[P_E2] == 1, "KNOB 3: the warp (SYNC)");
    encs[panel.enc[EN_K4]] = 8; frame();
    ok(trk[0].p[P_E3] > 64, "KNOB 4: the warp amount");
    shot("wave_sync");
    encs[panel.enc[EN_SELECT]] = 1; frame();
    ok(perf_pg == PG_WAVE_B, "SELECT: row B");
    encs[panel.enc[EN_K2]] = -10; frame();
    ok(trk[0].p[P_E5] < 112, "KNOB 2 on row B: the cutoff");
    encs[panel.enc[EN_K1]] = 5; frame();
    ok(trk[0].p[P_E4] > 30, "KNOB 1 on row B: the unison detune");
    shot("wave_b");
    for (uint32_t t = 0; t < WT_COUNT; t++)
        for (uint32_t w = 0; w < WW_COUNT; w++) {   /* every table and warp draws, in the screen */
            trk[0].p[P_E0] = (int16_t)t; trk[0].p[P_E2] = (int16_t)w; ui.force = 1; frame();
        }
    trk[0].p[P_E0] = 6; trk[0].p[P_E2] = 4; trk[0].p[P_E3] = 90; perf_pg = PG_WAVE_A; ui.force = 1; frames(2);
    shot("wave_bend");

    /* the sound changes under the screen */
    load(0, "RHODES"); frames(3);
    ok(!perf_shown() || perf_mask() == 0, "a sound that is not WAVE: the screen has no page");
    frames(2);
    ok(!perf_on, "... and it closes (back to the TRACKS screen)");
    /* a track that has neither */
    song.sel = 2; go_home(); frames(3);
    tap(B_HOME); frames(2);
    ok(!perf_on && vis_on, "a plain track: HOME goes straight to the visualiser, as before");
    tap(B_HOME); frames(2);
    /* a layer held over the screen, then back */
    song.sel = 0; load(0, "WT SYNC"); go_home(); frames(3);
    tap(B_HOME); frames(2);
    press(B_FX); frames(90);
    ok(ui.layer != LY_PLAY, "a layer held shows its screen");
    release(B_FX); frames(6);
    ok(perf_on && perf_shown(), "... and the WAVE screen is back");
    tap(B_ENV); frames(3);
    ok(!perf_shown(), "a page button leaves it");
    frames(3);
    ok(!perf_on, "... for good");
    /* both: an OMNI track whose sound is WAVE */
    song.sel = 1; trk[1].p[P_CHORD] = OMNI_FIRST; go_home(); frames(3);
    ok(perf_mask() == 7u, "OMNI + WAVE: the chord map, then the WAVE rows");
    tap(B_HOME); frames(2);
    ok(perf_pg == PG_OMNI, "opens on the chord map");
    encs[panel.enc[EN_SELECT]] = 1; frame();
    ok(perf_pg == PG_WAVE_A, "SELECT: the WAVE screen of the chord sound");
    encs[panel.enc[EN_SELECT]] = 2; frame();
    encs[panel.enc[EN_SELECT]] = 1; frame();
    ok(perf_pg == PG_OMNI, "SELECT goes round");
    printf("perf: %d failed\n", fails);
    return fails;
}
