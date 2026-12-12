/* SPDX-License-Identifier: GPL-3.0-only */
/* OMNI keyboard mode (firmware/src/omni.c) and the WAVE engine (eng_wave.c).
 *   cc -O2 -w -Ibuild/gen -Ifirmware/src tests/omni_test.c -lm && ./a.out [demo.wav]
 * Exit status: the number of failed checks. */
#define FELUCCA_ARRANGER 1
#define main hostsim_main
#include "hostsim.c"
#undef main
#define PROJ_HOST 1
static uint32_t trk_def_engine(uint32_t i) { return i < NPART ? i : 0; }
#include "../firmware/src/project.c"
static struct { uint8_t force; } ui;
static uint8_t sync_reload;
#include "../firmware/src/arranger_scene.c"

static int fails;
static void check(int ok, const char *what) { printf("omni: %-72s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static FILE *wav;
static uint32_t wav_frames;
static void block(void)
{
    int32_t out[CTL * 2];
    uint32_t i;
    mix_block(out, CTL);
    if (wav)
        for (i = 0; i < CTL * 2; i++) {
            int32_t v = clamp(out[i], -32768, 32767);
            int16_t s = (int16_t)v;
            fwrite(&s, 2, 1, wav);
        }
    wav_frames += wav ? CTL : 0;
}
static void run(uint32_t n) { while (n--) block(); }
static void keys(uint32_t m) { fm1_in.notes = m; run(2); }
static uint32_t gated(uint32_t ti)                    /* bit set of notes mod 32 is not enough: count */
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++)
        n += trk[ti].v[i].active && trk[ti].v[i].gate;
    return n;
}
static int sounding(uint32_t ti, uint32_t note)
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (trk[ti].v[i].active && trk[ti].v[i].gate && trk[ti].v[i].note == note)
            return 1;
    return 0;
}
static void reset(void)
{
    uint32_t i;
    host_tracks_init();
    for (i = 0; i < NTRK; i++) { steps_clear(&trk[i]); trk_all_off(&trk[i]); }
    memset(&drums, 0, sizeof drums);
    drums.set = -2;
    song.g[G_BPM] = 120;
    host_preset(&trk[0], ENGI_WAVE, 9);              /* strings: OMNI HARP */
    host_preset(&trk[1], ENGI_WAVE, 10);             /* chords: OMNI ORGAN */
    trk[1].p[P_CHORD] = OMNI_FIRST;                  /* track 2: OMNI>1 */
    trk[0].p[P_SLEN] = trk[1].p[P_SLEN] = 16;
    song.sel = 1;
    song.octave = 0;
    song.rec = 0;
    rec_wait = 0;
    fm1_in.notes = fm1_in.buttons = 0;
    kb_prev = 0;
    omni_chord_key = 0;
    omni_root = 0, omni_type = OM_MAJ;
    omni_mod_bit[0] = 1u << 2, omni_mod_bit[1] = 1u << 3;
    ly_bit[LY_ROLL] = 1u << 8;
    ly_bit[LY_ERASE] = 1u << 4;
    memset(live_held, 0, sizeof live_held);
}
#define K(n) (1u << (n))
/* key indices: F3 = 0. black keys: F#3 1 (F), G#3 3 (C), A#3 5 (G), C#4 8 (Dm) .. white keys: 0 2 4 6 7 .. */

int main(int argc, char **argv)
{
    uint32_t i, pc;
    if (argc > 1) {
        wav = fopen(argv[1], "wb");
        fseek(wav, 44, SEEK_SET);
    }

    /* the chord buttons */
    reset();
    keys(K(3));                                      /* the C button */
    check(gated(1) == 4 && sounding(1, 36) && sounding(1, 60) && sounding(1, 64) && sounding(1, 55),
          "black key C: bass + C E G on the chord track");
    check(gated(0) == 0, "a chord button plays nothing on the strings' track");
    run(200);
    keys(0);
    check(gated(1) == 0, "let go: the chord ends");
    keys(K(8));                                      /* Dm */
    check(omni_root == 2 && omni_type == OM_MIN && sounding(1, 62) && sounding(1, 65) && sounding(1, 57),
          "Dm button: D F A");
    keys(K(8) | K(5));                               /* G over Dm: one chord at a time */
    check(gated(1) == 4 && sounding(1, 55) && sounding(1, 59) && sounding(1, 62) && !sounding(1, 65),
          "a second button takes over: only G's notes");
    keys(K(8));                                      /* G let go while Dm's key is still down */
    check(gated(1) == 0, "the newer button let go: silence, nothing stuck");
    keys(0);

    /* modifiers */
    fm1_in.buttons = omni_mod_bit[0];
    keys(K(3));
    check(omni_type == OM_MIN && sounding(1, 63), "ENV held + C: C minor");
    keys(0);
    fm1_in.buttons = omni_mod_bit[1];
    keys(K(3));
    check(omni_type == OM_7 && sounding(1, 58) && gated(1) == 4, "LFO held + C: C7");
    keys(0);
    fm1_in.buttons = omni_mod_bit[0] | omni_mod_bit[1];
    keys(K(3));
    check(omni_type == OM_M7 && sounding(1, 63) && sounding(1, 58), "ENV + LFO + C: Cm7");
    keys(0);
    fm1_in.buttons = 0;

    /* every white key is locked to a note of the chord, in every chord, rising */
    reset();
    {
        static const uint8_t PAD_KEY[11] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
        static const uint8_t TONES[4][3] = {{0, 4, 7}, {0, 3, 7}, {0, 4, 10}, {0, 3, 10}};
        uint32_t p, bad = 0, played = 0;
        for (p = 0; p < 11; p++) {
            uint32_t prev = 0;
            keys(K(PAD_KEY[p]));
            keys(0);
            for (i = 0; i < 27; i++) {
                uint32_t n, v;
                if (punch_key(i) < 0)
                    continue;
                keys(K(i));
                for (v = 0, n = 0; v < NVOICE; v++)
                    if (trk[0].v[v].active && trk[0].v[v].gate)
                        n = trk[0].v[v].note, played++;
                pc = (n + 120 - omni_root) % 12;
                if (pc != TONES[omni_type][0] && pc != TONES[omni_type][1] && pc != TONES[omni_type][2])
                    bad++;
                if (n <= prev)
                    bad++;
                prev = n;
                keys(0);
            }
        }
        check(!bad && played == 11 * 16, "16 white keys x 11 chords: one chord tone each, ascending");
        check(gated(0) == 0 && gated(1) == 0, "nothing left sounding");
    }

    /* the strings use the other track's sound while the chord is held */
    reset();
    keys(K(3));
    keys(K(3) | K(0) | K(2) | K(4));
    check(gated(1) == 4 && gated(0) == 3, "chord on track 2 and three strings on track 1 together");
    keys(K(3));
    check(gated(1) == 4 && gated(0) == 0, "strings let go: the chord holds");
    keys(0);

    /* octave buttons move the strings */
    reset();
    keys(K(0));
    for (i = 0, pc = 0; i < NVOICE; i++)
        if (trk[0].v[i].active && trk[0].v[i].gate) pc = trk[0].v[i].note;
    keys(0);
    song.octave = 1;
    keys(K(0));
    check(sounding(0, pc + 12), "OCT+: the strings an octave up");
    keys(0);

    /* the same track for chords and strings: letting a string go keeps the chord's note */
    reset();
    trk[1].p[P_CHORD] = OMNI_FIRST + 1;
    keys(K(3));
    {
        uint32_t k, hit = 99;
        for (k = 0; k < 16; k++)                      /* a string whose note the chord holds */
            if (sounding(1, omni_string(k, 0, OM_MAJ, trk[1].p[P_TRANS], 0))) { hit = k; break; }
        if (hit < 16) {
            uint32_t w, key = 0, n = omni_string(hit, 0, OM_MAJ, trk[1].p[P_TRANS], 0);
            for (w = 0; w < 27; w++)
                if (punch_key(w) == (int32_t)hit) key = w;
            keys(K(3) | K(key));
            keys(K(3));
            check(sounding(1, n), "one track for both: a string let go leaves the chord's note");
        }
        keys(0);
        check(gated(1) == 0, "one track for both: all released");
    }

    /* recording: REC armed on the OMNI track records both tracks */
    reset();
    song.rec = 1u << 1;
    transport_req = 1;
    run(2);
    keys(K(3));
    run(100);
    keys(K(3) | K(0));
    run(100);
    keys(0);
    run(10);
    {
        uint32_t s, nc = 0, nh = 0;
        for (s = 0; s < 16; s++) {
            if (trk[1].step[s].n && trk[1].step[s].time == ST_NOTE) nc += trk[1].step[s].n;
            if (trk[0].step[s].n && trk[0].step[s].time == ST_NOTE) nh += trk[0].step[s].n;
        }
        check(nc == 4, "recorded: the chord's 4 notes on the chord track");
        check(nh == 1, "recorded: the string on the strings' track");
    }
    /* .. and plays back by itself */
    song.rec = 0;
    {
        uint32_t seen0 = 0, seen1 = 0, k;
        for (k = 0; k < 3000; k++) {
            block();
            if (gated(0)) seen0 = 1;
            if (gated(1) == 4) seen1 = 1;
        }
        check(seen0 && seen1, "the loop plays the chord and the string back");
    }
    transport_req = 2;
    run(400);
    check(gated(0) == 0 && gated(1) == 0, "STOP: nothing left sounding");

    /* CHORD below OMNI keeps SLOOP's own chord mode */
    reset();
    trk[1].p[P_CHORD] = 1;
    keys(K(7));                                      /* C4 */
    check(gated(1) == 3 && gated(0) == 0, "CHORD = TRIAD: SLOOP's one-key chord, as before");
    keys(0);

    /* WAVE: every table, warp and range stays bounded and audible */
    {
        uint32_t tb, wp, bad = 0, quiet = 0;
        for (tb = 0; tb < WT_COUNT; tb++)
            for (wp = 0; wp < WW_COUNT; wp++) {
                static const uint8_t NOTES[4] = {24, 48, 72, 108};
                static const uint8_t AMTS[3] = {0, 64, 127};
                uint32_t a, nn, k;
                for (a = 0; a < 3; a++)
                    for (nn = 0; nn < 4; nn++) {
                        int32_t pk = 0;
                        reset();
                        trk[0].p[P_E0] = (int16_t)tb;
                        trk[0].p[P_E1] = (int16_t)(a * 63);
                        trk[0].p[P_E2] = (int16_t)wp;
                        trk[0].p[P_E3] = AMTS[a];
                        trk_note_on(&trk[0], NOTES[nn], 100);
                        for (k = 0; k < 300; k++) {
                            int32_t out[CTL * 2];
                            uint32_t j;
                            mix_block(out, CTL);
                            for (j = 0; j < CTL * 2; j++) {
                                int32_t v = out[j] < 0 ? -out[j] : out[j];
                                if (v > pk) pk = v;
                            }
                        }
                        if (pk > 32767) bad++;
                        /* (a fully closed quantiser or a very narrow pulse may be near silent on some tables) */
                        if (pk < 100 && a == 1 && nn == 1) quiet++;
                    }
            }
        check(!bad, "WAVE: 8 tables x 7 warps x 3 amounts x 4 notes: within 16 bit");
        check(!quiet, "WAVE: audible at the middle amount on every table and warp");
    }

    /* WAVE is in tune: the sine frame at A4, filter open, no unison */
    reset();
    trk[0].p[P_E0] = 0, trk[0].p[P_E1] = 0, trk[0].p[P_E2] = 0, trk[0].p[P_E4] = 0;
    trk[0].p[P_E5] = 127, trk[0].p[P_E6] = 0, trk[0].p[P_REV] = 0, trk[0].p[P_CHOR] = 0, trk[0].p[P_DLY] = 0;
    trk[0].p[P_LD_SHP] = 0, trk[0].p[P_SUS] = 127;
    trk_note_on(&trk[0], 69, 100);
    {
        uint32_t k, up = 0, frames = 0;
        int32_t prev = 0;
        for (k = 0; k < 1500; k++) {
            int32_t out[CTL * 2];
            uint32_t j;
            mix_block(out, CTL);
            if (k < 100)
                continue;
            for (j = 0; j < CTL; j++) {
                up += prev < 0 && out[2 * j] >= 0;
                prev = out[2 * j];
            }
            frames += CTL;
        }
        k = (uint32_t)(((uint64_t)up * 44100u + frames / 2u) / frames);
        printf("omni: A4 measured %u Hz\n", k);
        check(k >= 438 && k <= 442, "WAVE: A4 sounds at 440 Hz");
    }

    if (wav) {                                        /* demo: a progression with strums */
        static const uint8_t PROG[4] = {3, 8, 13, 5}; /* C Dm Em G */
        static const uint8_t WHITE[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};
        uint32_t c;
        reset();
        wav_frames = 0;
        rewind(wav);
        fseek(wav, 44, SEEK_SET);
        for (c = 0; c < 4; c++) {
            keys(K(PROG[c]));
            run(500);
            for (i = 0; i < 16; i++) { keys(K(PROG[c]) | K(WHITE[i])); run(40); keys(K(PROG[c])); }
            run(600);
            keys(0);
        }
        run(1500);
        {
            uint32_t bytes = wav_frames * 4, h[11] = {0x46464952, bytes + 36, 0x45564157, 0x20746d66, 16,
                                                      0x00020001, 44100, 176400, 0x00100004, 0x61746164, bytes};
            fseek(wav, 0, SEEK_SET);
            fwrite(h, 4, 11, wav);
            fclose(wav);
        }
    }
    printf("omni: %d failed\n", fails);
    return fails;
}
