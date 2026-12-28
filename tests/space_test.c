/* SPDX-License-Identifier: GPL-3.0-only */
/* Dub and drone (firmware/src/space.c, fx.c): FX > DUB, CHURCH, SPACE, INSERT SUB, the DRUMS screen's SENDS.
 *   tape     a new TIME bends the pitch and lands on it; wow; FDBK past ~88 % runs away, bounded, and dies when it comes
 *            down; silence stays silence; TAPE back to 0: the clean delay again, no step
 *   torev    the echo goes on into the reverb, not into a held (FREEZE) one
 *   throw    THROW = TRACK: only the selected track is thrown; ALL: every one
 *   cut      MUTE = DUB: the dry signal goes, the echo's feed stays (a part and the drums); CUT: both go; a solo cuts all
 *   sends    a drum sound out of the echo / the reverb, the others in
 *   air      every track but the selected one steps back, quieter and wetter; the selected one is untouched
 *   sub      an octave under each note (45 .. 500 Hz) and under each note of a chord; bounded; silent after silence
 *   church   RT60 by SIZE, longer than the hall; LOW: the octave under; loud drones stay inside the lines; HALL <-> CHURCH
 *            without a click; FREEZE holds it
 *   width    -64: mono; 0: untouched; 63: wider
 *   fuzz     every setting at random, loud: bounded, and silent in the end
 * Each in a fork()ed child (all state as at boot). Exit status: the number of failed checks. */
#define main hostsim_main
#include "hostsim.c"
#undef main
static int fails;
static void check(int ok, const char *what)
{
    printf("space: %-92s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}
#define MAXN (FS * 24u)
static float outl[MAXN], outr[MAXN];
static uint32_t pos;
static double goertz(const float *x, uint32_t a, uint32_t b, double hz)   /* the amplitude at hz, Hann window */
{
    double w = 2 * M_PI * hz / FS, c = 2 * cos(w), s1 = 0, s2 = 0, s0, n = (double)(b - a);
    uint32_t i;
    for (i = a; i < b; i++)
        s0 = (0.5 - 0.5 * cos(2 * M_PI * (i - a) / n)) * x[i] + c * s1 - s2, s2 = s1, s1 = s0;
    return sqrt(fabs(s1 * s1 + s2 * s2 - c * s1 * s2)) * 4 / n;
}
static double rmsf(const float *x, uint32_t a, uint32_t b)
{
    double e = 0;
    uint32_t i;
    for (i = a; i < b; i++) e += (double)x[i] * x[i];
    return sqrt(e / (b - a));
}
static double peakf(const float *x, uint32_t a, uint32_t b)
{
    double p = 0;
    uint32_t i;
    for (i = a; i < b; i++) p = fabs(x[i]) > p ? fabs(x[i]) : p;
    return p;
}
static double freq(const float *x, uint32_t a, uint32_t b)       /* by its zero crossings */
{
    uint32_t i, n = 0;
    double f = 0, l = 0;
    for (i = a + 1; i < b; i++)
        if (x[i - 1] < 0 && x[i] >= 0) {
            l = i - 1 + x[i - 1] / (x[i - 1] - x[i]);
            f = n++ ? f : l;
        }
    return n > 1 ? (n - 1) * (double)FS / (l - f) : 0;
}
/* the largest step of the slope: a click stands out against the same sound's without one */
static double click_of(const float *x, uint32_t a, uint32_t b)
{
    double m = 0;
    uint32_t i;
    for (i = a + 1; i + 1 < b; i++) {
        double d = fabs(x[i + 1] - 2 * x[i] + x[i - 1]);
        m = d > m ? d : m;
    }
    return m;
}
static void globals(void)
{
    uint32_t i, k;
    host_tracks_init();
    for (k = 0; k < NPART; k++)
        for (i = 0; i < NVOICE; i++) trk[k].v[i].active = 0;
    for (i = 0; i < NDRUM; i++) drums.v[i].active = 0;
    drums.tail = 0, drums.peak = 0, song.solo = 0, song.playing = 0;
    memset(dly_buf, 0, sizeof dly_buf);
    fx.dly_lp = 0, tape.k = 0;
    rev_clear();
    room.out = 0;
    for (i = 0; i < G_COUNT; i++) song.g[i] = GP[i].def;
    song.g[G_BPM] = 120;
    song.master_q12 = 2048;
}
/* the buses alone: a sine of hz at level amp for on samples (into the echo, the reverb), then nothing */
static double sph;
static void buses(uint32_t n, double hz, double amp, int dly, int rev)
{
    static int32_t z[CTL], in[CTL], wl[CTL], wr[CTL];
    uint32_t i, b;
    for (b = 0; b < n / CTL; b++) {
        for (i = 0; i < CTL; i++, sph += hz / FS) in[i] = (int32_t)(amp * sin(2 * M_PI * sph));
        fx_buses(z, dly ? in : z, rev ? in : z, wl, wr, CTL);
        for (i = 0; i < CTL; i++, pos++) outl[pos] = (float)wl[i], outr[pos] = (float)wr[i];
    }
}
static void mix(uint32_t n)
{
    int32_t o[2 * CTL];
    uint32_t i, b;
    for (b = 0; b < n / CTL; b++) {
        mix_block(o, CTL);
        for (i = 0; i < CTL; i++, pos++) outl[pos] = (float)o[2 * i], outr[pos] = (float)o[2 * i + 1];
    }
}
/* a plain held sound on part k */
static void part(uint32_t k, uint32_t note)
{
    track_t *t = &trk[k];
    host_preset(t, 0, 0);
    memset(&t->p[P_E0], 0, 16);
    t->p[P_E4] = 127, t->p[P_ATK] = 0, t->p[P_DEC] = 0, t->p[P_SUS] = 127, t->p[P_REL] = 0, t->p[P_LEVEL] = 100;
    t->p[P_REV] = t->p[P_CHOR] = t->p[P_DLY] = t->p[P_DIST] = 0;
    if (note) trk_note_on(t, note, 100);
}

static void t_tape(void)
{
    double f0, f1, f2, a, b, c;
    globals();
    song.g[G_DMIX] = 127, song.g[G_DTAPE] = 64, song.g[G_DFDBK] = 0;
    buses(FS * 2, 440, 8000, 1, 0);
    f0 = freq(outl, FS, FS * 2);
    song.g[G_DTIME] = 0;                                  /* 1/8 -> 1/4: the delay grows, the head runs slower */
    buses(FS / 2, 440, 8000, 1, 0);
    f1 = freq(outl, FS * 2 + FS / 10, FS * 2 + FS / 4);
    buses(FS * 2, 440, 8000, 1, 0);
    f2 = freq(outl, FS * 3 + FS / 2, FS * 4 + FS / 2);
    printf("  tape: 440 Hz comes back at %.1f Hz; while TIME doubles %.1f; after %.1f (head at %d, TIME %u)\n", f0, f1, f2,
           tape.rd >> 12, delay_samples());
    check(fabs(f0 - 440) < 5 && f1 < 330 && f1 > 260 && fabs(f2 - 440) < 5 && tape.rd == (int32_t)delay_samples() << 12,
          "TAPE: a new TIME bends the echo's pitch, then it lands on it");
    check(peakf(outl, 0, pos) < 32768, "  bounded");
    /* wow: the frequency in short windows moves by a few cents, not on the clean delay */
    {
        double lo = 1e9, hi = 0;
        uint32_t w;
        pos = 0;
        song.g[G_DTAPE] = 127;
        buses(FS * 5, 1000, 6000, 1, 0);
        for (w = FS; w + FS / 5 < FS * 5; w += FS / 5) {
            double f = freq(outl, w, w + FS / 5);
            lo = f < lo ? f : lo, hi = f > hi ? f : hi;
        }
        printf("  tape: wow at TAPE 100 %%: %.1f .. %.1f Hz of 1000\n", lo, hi);
        check(hi - lo > 5 && hi - lo < 40, "TAPE: wow and flutter, up to about a quarter of a semitone");
    }
    /* runaway: FDBK at its end feeds itself, bounded; down again, it dies */
    pos = 0;
    memset(dly_buf, 0, sizeof dly_buf), fx.dly_lp = tape.hp = 0;
    song.g[G_DFDBK] = 120, song.g[G_DTAPE] = 80;
    buses(FS * 16, 300, 0, 1, 0);
    a = rmsf(outl, 0, pos);
    buses(FS / 4, 300, 2000, 1, 0);
    buses(FS * 6, 300, 0, 1, 0);
    b = rmsf(outl, pos - FS, pos), c = peakf(outl, 0, pos);
    pos = 0;
    song.g[G_DFDBK] = 40;
    buses(FS * 16, 300, 0, 1, 0);
    printf("  tape: FDBK 100 %%: silence %.1f; 6 s after a note rms %.0f, peak %.0f; FDBK down, 16 s later %.1f\n", a, b, c,
           rmsf(outl, pos - FS, pos));
    check(b > 3000 && c < 45000 && rmsf(outl, pos - FS, pos) < 3, "TAPE: FDBK at its end runs away, held; down again it dies");
}
static void t_tape_silent(void)
{
    globals();
    song.g[G_DFDBK] = 120, song.g[G_DTAPE] = 127;
    buses(FS * 20, 300, 0, 1, 0);
    check(peakf(outl, 0, pos) == 0, "TAPE: silence stays silence at full FDBK");
    /* TAPE on and off over a steady sine: no step, and the clean delay in the end */
    pos = 0;
    song.g[G_DFDBK] = 50, song.g[G_DTAPE] = 0, song.g[G_DMIX] = 127;
    buses(FS * 2, 220, 8000, 1, 0);
    song.g[G_DTAPE] = 100;
    buses(FS * 2, 220, 8000, 1, 0);
    song.g[G_DTAPE] = 0;
    buses(FS * 2, 220, 8000, 1, 0);
    printf("  tape: on and off: worst step %.1f (the sine alone %.1f)\n", click_of(outl, FS, pos), click_of(outl, FS, FS * 2));
    check(click_of(outl, FS, pos) < 2 * click_of(outl, FS, FS * 2) + 5 && !tape.k, "TAPE turned on and off under a sound: no click, the clean delay again");
}
static void t_torev(void)
{
    double a, b;
    globals();
    song.g[G_DMIX] = 90, song.g[G_DFDBK] = 0, song.g[G_RSIZE] = 110;
    buses(FS / 4, 400, 9000, 1, 0);
    buses(FS * 2, 400, 0, 1, 0);
    a = rmsf(outl, FS, FS * 3 / 2);
    pos = 0;
    song.g[G_DREV] = 127;
    buses(FS / 4, 400, 9000, 1, 0);
    buses(FS * 2, 400, 0, 1, 0);
    b = rmsf(outl, FS, FS * 3 / 2);
    printf("  torev: tail 0.75 s after the echo: %.1f without, %.1f with\n", a, b);
    check(a < 2 && b > 60, "TOREV: the echo rings on in the reverb");
    {   /* the held lines, after an echo or none: the same, to the bit */
        uint32_t k, i, h[2] = {0, 0};
        for (k = 0; k < 2u; k++) {
            globals();
            song.g[G_DREV] = 127, fx.rev_ph = 0, sph = 0;
            buses(FS, 400, 9000, 0, 1);
            pos = 0;
            rev_frz = 1;
            buses(FS / 2, 400, k ? 9000 : 0, 1, 0);
            buses(FS, 400, 0, 1, 0);
            rev_frz = 0;
            for (i = 0; i < sizeof rev_line / 2u; i++) h[k] = h[k] * 31u + (uint16_t)rev_line[i];
        }
        check(h[0] == h[1], "TOREV: nothing goes into a held (FREEZE) reverb");
    }
}
static double sd_of(uint32_t t, int q, int all, uint32_t sel)      /* track t alone sounding: what reaches the echo */
{
    globals();
    pos = 0;
    song.sel = (uint8_t)sel;
    part(t, 57);
    thr_req = (uint8_t)q, song.g[G_THROW] = !all, song.g[G_DFDBK] = 0;
    mix(FS);
    thr_req = 0;
    trk_note_off(&trk[t], 57);
    mix(FS);
    return rmsf(outl, FS + FS / 10, FS + FS / 5);
}
static void t_throw(void)
{
    double on = sd_of(1, 2, 0, 1), off = sd_of(1, 2, 0, 0), all = sd_of(1, 2, 1, 0);
    printf("  throw: track 2's echo, thrown while selected %.0f, not selected %.1f; THROW = ALL %.0f\n", on, off, all);
    check(on > 500 && off < 2 && all > 500, "THROW = TRACK: only the selected track is thrown; ALL: every one");
}
static void t_cut(void)
{
    double dry, wet, cut, solo;
    uint32_t i;
    int k;
    for (k = 0; k < 2; k++) {                             /* 0: MUTE = CUT, 1: DUB. The echo a beat late, the reverb off */
        globals();
        pos = 0;
        part(0, 57);
        trk[0].p[P_DLY] = 100, song.g[G_DFDBK] = 0, song.g[G_DTIME] = 0, song.g[G_DCUT] = (int16_t)k;
        mix(FS * 2);
        dry = rmsf(outl, FS, FS * 2);
        trk[0].p[P_MUTE] = 1;
        mix(FS * 2);
        wet = rmsf(outl, FS * 3, FS * 4);
        printf("  cut: MUTE = %s: playing %.0f, a second after the mute %.1f\n", k ? "DUB" : "CUT", dry, wet);
        check(k ? wet > 300 && wet < dry : wet < 2, k ? "MUTE = DUB: only the echo is heard, and goes on" : "MUTE = CUT: all of it goes");
        if (k) {
            check(click_of(outl, FS * 2 - FS / 8, FS * 2 + FS / 8) < 1.5 * click_of(outl, FS, FS * 2 - FS / 8), "  no click at the cut");
            song.solo = 4;
            mix(FS * 2);
            solo = rmsf(outl, FS * 5, FS * 6);
            check(solo < 2, "MUTE = DUB: a solo of another track still silences it");
            song.solo = 0;
        }
    }
    for (k = 0; k < 2; k++) {                             /* the drums, muted: their echo goes on with DUB (SLICER off, on) */
        int sl;
        for (sl = 0; sl < 2; sl++) {
            globals();
            pos = 0;
            for (i = 0; i < 16u; i += 2u) dstep_set(&TDRUM->dstep[i], 2, LV_NORM, 0);
            TDRUM->p[P_SLEN] = 16, song.g[G_DRDLY] = 110, song.g[G_DRREV] = 0, song.g[G_DCUT] = (int16_t)k;
            TDRUM->p[P_SLCR] = (int16_t)sl, TDRUM->p[P_SLDEPTH] = 0, TDRUM->p[P_MUTE] = 1;
            transport_req = 1;
            mix(FS * 3);
            cut = rmsf(outl, FS, pos);
            printf("  cut: drums muted, MUTE = %s, SLICER %s: %.1f\n", k ? "DUB" : "CUT", sl ? "on" : "off", cut);
            check(k ? cut > 60 : cut < 1, "the drums: DUB leaves their echo, CUT nothing");
        }
    }
}
static double drum_send(uint32_t lane, uint16_t noe, uint16_t nor, int rev)
{
    globals();
    pos = 0;
    drum_noecho = noe, drum_norev = nor;
    song.g[G_DRLVL] = 100, song.g[G_DRREV] = rev ? 100 : 0, song.g[G_DRDLY] = rev ? 0 : 100;
    song.g[G_DTIME] = 0, song.g[G_DFDBK] = 0;
    memset(acc, 0, sizeof acc);
    drum_on(LANE_NOTE[lane], 100);
    {
        double e = 0;
        uint32_t b, i;
        for (b = 0; b < 200; b++) {
            static int32_t l[CTL], r[CTL], v[CTL], d[CTL];
            memset(l, 0, sizeof l), memset(r, 0, sizeof r), memset(v, 0, sizeof v), memset(d, 0, sizeof d);
            drums_render(l, r, v, d, CTL);
            for (i = 0; i < CTL; i++) e += rev ? fabs(v[i]) : fabs(d[i]);
        }
        return e / (200 * CTL);
    }
}
static void t_sends(void)
{
    uint16_t only_snare = (uint16_t)~(1u << 2);
    int kit, ok = 1;
    for (kit = 0; kit < 6; kit += 5) {                    /* a sampled kit, a synthesised one */
        int32_t k0 = TDRUM->p[P_E0];
        double kick, snare, kr, sr;
        TDRUM->p[P_E0] = (int16_t)kit;
        kick = drum_send(0, only_snare, 0, 0), snare = drum_send(2, only_snare, 0, 0);
        kr = drum_send(0, 0, only_snare, 1), sr = drum_send(2, 0, only_snare, 1);
        printf("  sends (%s): echo kick %.1f snare %.1f; reverb kick %.1f snare %.1f; no mask: kick %.1f\n", DRUM_KIT_NAMES[kit], kick,
               snare, kr, sr, drum_send(0, 0, 0, 0));
        ok &= kick == 0 && snare > 5 && kr == 0 && sr > 5 && drum_send(0, 0, 0, 0) > 5;
        TDRUM->p[P_E0] = (int16_t)k0;
    }
    check(ok, "DRUMS > SENDS: only the snare into the echo, into the reverb; the kick stays dry");
}
static void t_air(void)
{
    double a, b, c, d;
    globals();
    song.sel = 0;
    part(1, 57);
    mix(FS * 2);
    a = rmsf(outl, FS, FS * 2);
    song.g[G_AIR] = 127;
    mix(FS * 2);
    b = rmsf(outl, FS * 3, FS * 4);
    song.sel = 1;                                         /* selected: it comes forward again */
    mix(FS * 2);
    c = rmsf(outl, FS * 5, FS * 6);
    d = click_of(outl, FS * 2 - FS / 4, FS * 4 + FS / 2) / click_of(outl, FS, FS * 2 - FS / 4);
    printf("  air: a part behind the selected one %.0f -> %.0f (%.1f dB); selected %.0f; the worst step x%.2f\n", a, b, 20 * log10(b / a), c, d);
    check(b < a * 0.6 && b > a * 0.2 && fabs(c - a) < a * 0.02 && d < 1.2, "AIR: every track but the selected one steps back, and returns");
}
static double sub_of(const double *hz, uint32_t nh, double *lo, double *orig, double *pk)
{
    static int16_t p[P_COUNT];
    uint32_t i, k, b;
    memset(&ins[0], 0, sizeof ins[0]);
    p[P_ITYPE] = IT_SUB, p[P_IA] = 0, p[P_IB] = 127, p[P_IC] = 0, p[P_IMIX] = 127;
    pos = 0;
    for (b = 0; b < 2u * FS / CTL; b++) {
        int32_t x[CTL], y[CTL];
        for (i = 0; i < CTL; i++) {
            double s = 0;
            for (k = 0; k < nh; k++) s += sin(2 * M_PI * hz[k] * (b * CTL + i) / FS) + 0.4 * sin(4 * M_PI * hz[k] * (b * CTL + i) / FS);
            x[i] = y[i] = (int32_t)(7000 / sqrt(nh) * s);
        }
        ins_run(&ins[0], p, y, CTL);
        for (i = 0; i < CTL; i++, pos++) outl[pos] = (float)(y[i] - x[i]);
    }
    for (k = 0; k < nh; k++) {
        lo[k] = goertz(outl, FS / 2, FS * 2, hz[k] / 2);
        orig[k] = goertz(outl, FS / 2, FS * 2, hz[k] * 1.5);    /* (nothing should be there) */
    }
    *pk = peakf(outl, 0, pos);
    return rmsf(outl, FS / 2, FS * 2);
}
static void t_sub(void)
{
    static const double HZ[12] = {46.2, 55, 65.4, 82.4, 98, 110, 130.8, 164.8, 220, 293.7, 392, 493.9};
    double lo[4], no[4], pk, worst = 1e9, r;
    uint32_t k;
    globals();
    for (k = 0; k < 12u; k++) {
        r = sub_of(&HZ[k], 1, lo, no, &pk);
        printf("  sub: %6.1f Hz -> %6.1f Hz at %5.0f of 7000 (rms %.0f, peak %.0f)\n", HZ[k], HZ[k] / 2, lo[0], r, pk);
        worst = lo[0] < worst ? lo[0] : worst;
    }
    check(worst > 5000, "SUB: every note 46 .. 494 Hz an octave down, at its level");
    {
        static const double D[4] = {73.4, 110, 146.8, 220};     /* a drone: D A D A */
        sub_of(D, 4, lo, no, &pk);
        printf("  sub: the drone D A D A: %.0f %.0f %.0f %.0f of 3500 each\n", lo[0], lo[1], lo[2], lo[3]);
        check(lo[0] > 1700 && lo[1] > 1700 && lo[2] > 1700 && lo[3] > 1700, "SUB: a drone of four notes, each an octave down");
    }
    {   /* loud, full DIRT and SQSH, then silence: bounded, silent */
        static int16_t p[P_COUNT];
        uint32_t b, i;
        p[P_ITYPE] = IT_SUB, p[P_IA] = 127, p[P_IB] = 127, p[P_IC] = 127, p[P_IMIX] = 127;
        pos = 0;
        for (b = 0; b < 2u * FS / CTL; b++) {
            int32_t y[CTL];
            for (i = 0; i < CTL; i++) y[i] = b < FS / CTL ? ((((b * CTL + i) * 37u) % 441u) < 220u ? 190000 : -190000) : 0;
            ins_run(&ins[1], p, y, CTL);
            for (i = 0; i < CTL; i++, pos++) outl[pos] = (float)y[i];
        }
        check(peakf(outl, 0, pos) < 190000 + 66000 && peakf(outl, FS + FS / 4, pos) < 3, "SUB: a square at 6x full scale: bounded; silent after it");
    }
}
/* what INSERT type ty (a b c, MIX full) makes of f(i) for s seconds; live as fx.c track_insert says it */
static void ins_of(uint32_t ty, int a, int b, int c, double s, double on, double (*f)(uint32_t))
{
    static int16_t p[P_COUNT];
    uint32_t i, q;
    p[P_ITYPE] = (int16_t)ty, p[P_IA] = (int16_t)a, p[P_IB] = (int16_t)b, p[P_IC] = (int16_t)c, p[P_IMIX] = 127, p[P_ROOT] = 9;   /* A */
    memset(&ins[0], 0, sizeof ins[0]);
    pos = 0;
    for (q = 0; q < s * FS / CTL; q++) {
        int32_t y[CTL];
        for (i = 0; i < CTL; i++) y[i] = q * CTL + i < on * FS ? (int32_t)f(q * CTL + i) : 0;
        ins[0].live = q * CTL < on * FS;
        ins_run(&ins[0], p, y, CTL);
        for (i = 0; i < CTL; i++, pos++) outl[pos] = (float)y[i];
    }
}
static double f_noise(void) { static int32_t s = 99; return (int32_t)noise32(&s) / 2147483648.0; }
static double f_hit(uint32_t i) { return i % 11025u < 900u ? f_noise() * 30000 * (1 - (i % 11025u) / 900.0) : 0; }
static double f_a220(uint32_t i) { return 12000 * sin(2 * M_PI * 220 * i / FS); }
static double f_sq(uint32_t i) { return (i * 37u % 441u) < 220u ? 190000 : -190000; }
static double f_room(uint32_t i) { return f_noise() * (i % 22050u < 1500u ? 24000 : 600); }
static double f_quiet(uint32_t i) { return 300 * sin(2 * M_PI * 220 * i / FS); }
static double cents(double f, double to) { return 1200 * log2(f / to); }
static double peak_hz(double about, uint32_t a, uint32_t b)      /* the strongest partial within 60 cents of it */
{
    double c, best = 0, at = 0;
    for (c = -60; c <= 60; c += 1) {
        double g = goertz(outl, a, b, about * pow(2, c / 1200));
        if (g > best) best = g, at = about * pow(2, c / 1200);
    }
    return at;
}
static void t_drone(void)
{
    static const double IV[8][4] = {{1, 2, 4, 2}, {1, 1.5, 2, 3}, {1, 4 / 3., 2, 8 / 3.}, {1, 1.5, 2, 2.4}, {1, 1.5, 2, 2.5}, {1, 1.5, 2, 2.25},
                                    {1, 1.5, 1.75, 2}, {1, 2, 3, 4}};
    double worst = 0, low = 1e9, e0, e1, e2;
    uint32_t t, k;
    globals();
    for (t = 0; t < 7u; t++) {
        ins_of(IT_DRONE, (int)t * 16 + 8, 117, 110, 4, 2, f_hit);
        for (k = 0; k < 4u; k++) {
            double hz = 55 * 2 * IV[t][k], f = peak_hz(hz, FS * 2 + FS / 4, FS * 3 + FS / 2), g = goertz(outl, FS * 2 + FS / 20, FS * 2 + FS / 2, hz);   /* (its level: right after the hits) */
            worst = fabs(cents(f, hz)) > worst ? fabs(cents(f, hz)) : worst;
            if (fabs(cents(f, hz)) > 4) printf("  drone: tuning %u string %u: %.0f cents off, %.1f\n", t, k, cents(f, hz), g);
            low = g < low ? g : low;
        }
    }
    printf("  drone: hits in A, the strings within %.0f cents of pure, the faintest at %.0f in the half second after them\n", worst, low);
    check(worst <= 4 && low > 10, "DRONE: hits set the strings ringing, each tuning's four notes pure over A");
    ins_of(IT_DRONE, 24, 60, 96, 3, 1, f_hit);
    e0 = rmsf(outl, FS / 2, FS), e1 = rmsf(outl, FS + FS / 2, FS * 2);
    ins_of(IT_DRONE, 24, 118, 96, 9, 1, f_hit);
    e2 = rmsf(outl, FS + FS / 2, FS * 2);
    printf("  drone: RING 47 %%: %.0f, then %.1f; 93 %%: %.0f, 8 s later %.1f\n", e0, e1, e2, rmsf(outl, FS * 8, FS * 9));
    check(e1 < 5 && e2 > 60 && rmsf(outl, FS * 8, FS * 9) < e2 / 4, "DRONE: RING, how long they ring");
    ins_of(IT_DRONE, 24, 127, 100, 14, 6, f_quiet);
    e0 = rmsf(outl, 0, FS / 8), e1 = rmsf(outl, FS * 5, FS * 6), e2 = rmsf(outl, FS * 13, FS * 14);
    printf("  drone: RING 100 %% under a quiet note: %.0f, howling at %.0f (peak %.0f), 8 s after it %.0f\n", e0, e1, peakf(outl, 0, pos), e2);
    check(e1 > 5000 && e1 > 4 * e0 && peakf(outl, 0, pos) < 70000 && e2 < e1 / 30, "DRONE: RING at the top howls by itself, held, and dies away after the track");
    ins_of(IT_DRONE, 24, 127, 127, 4, 2, f_sq);
    check(peakf(outl, 0, pos) < 190000 + 263000, "DRONE: a square at 6x full scale: bounded");
    ins_of(IT_DRONE, 24, 127, 127, 3, 0, f_quiet);
    check(peakf(outl, 0, pos) == 0, "DRONE: nothing in, nothing out");
}
static void t_drone_part(void)
{
    double a, b, hz;
    globals();
    part(0, 57);                                          /* A3, 220 Hz; the strings on it (NOTE) */
    trk[0].p[P_ITYPE] = IT_DRONE, trk[0].p[P_IMIX] = 127, trk[0].p[P_IA] = 127, trk[0].p[P_IB] = 127, trk[0].p[P_IC] = 100;
    pos = 0;
    mix(FS * 4);
    a = goertz(outl, FS * 3, FS * 4, 220);
    trk_note_off(&trk[0], 57), trk_note_on(&trk[0], 60, 100);
    mix(FS * 4);
    hz = peak_hz(261.63, FS * 7, FS * 8);
    b = goertz(outl, FS * 7, FS * 8, 220);
    printf("  drone: NOTE: A3 fed back %.0f; then C4 at %.1f Hz, A3 left %.0f\n", a, hz, b);
    check(a > 3000 && fabs(cents(hz, 261.63)) < 12 && b < a / 20, "DRONE on NOTE: the feedback follows the last note played");
    trk_note_off(&trk[0], 60);
    mix(FS * 2);
    a = rmsf(outl, FS * 9, FS * 10);
    mix(FS * 13);
    printf("  drone: the part silent: %.0f in the 2nd second, %.1f at the end\n", a, rmsf(outl, pos - FS, pos));
    check(a > 60 && peakf(outl, pos - FS, pos) <= 2 && !trk[0].tail, "DRONE: the strings ring on after the part's last note, to silence, and stop");
}
static void t_smash(void)
{
    double h0, r0, h1, r1, h2, r2;
    uint32_t a = FS + FS / 20, b = FS + FS / 3;
    globals();
    ins_of(IT_SMASH, 0, 0, 64, 2, 2, f_room);
    h0 = rmsf(outl, FS, FS + 1500), r0 = rmsf(outl, a, b);
    ins_of(IT_SMASH, 127, 0, 20, 2, 2, f_room);
    h1 = rmsf(outl, FS, FS + 1500), r1 = rmsf(outl, a, b);
    ins_of(IT_SMASH, 127, 0, 127, 2, 2, f_room);
    h2 = rmsf(outl, FS, FS + 1500), r2 = rmsf(outl, a, b);
    printf("  smash: hit / room %.0f / %.0f; SMASH full %.0f / %.0f; PUMP full %.0f / %.0f\n", h0, r0, h1, r1, h2, r2);
    check(h0 / r0 > 30 && h1 / r1 < 4 && r1 > 10 * r0 && r2 < r1 / 2, "SMASH: the room between the hits comes up to them; PUMP opens slowly");
    ins_of(IT_SMASH, 127, 0, 20, 1, 1, f_room);
    h1 = peakf(outl, FS / 2, FS / 2 + 200);
    ins_of(IT_SMASH, 127, 110, 20, 1, 1, f_room);
    h2 = peakf(outl, FS / 2, FS / 2 + 200);
    ins_of(IT_SMASH, 127, 127, 127, 2, 1, f_sq);
    printf("  smash: the attack %.0f, with PUNCH %.0f; loud square peak %.0f\n", h1, h2, peakf(outl, 0, pos));
    check(h2 > h1 * 1.2 && peakf(outl, 2000, pos) < 70000 && peakf(outl, FS + FS / 2, pos) < 3, "SMASH: PUNCH lets the attack through; bounded; silent after it");
}
static void t_wobble(void)
{
    double lo = 1e9, hi = 0, f, h;
    uint32_t i;
    globals();
    ins_of(IT_TAPE, 0, 0, 0, 2, 2, f_a220);
    f = freq(outl, FS, FS * 2), h = goertz(outl, FS, FS * 2, 220);
    printf("  tape: all at 0: %.2f Hz at %.0f of 12000\n", f, h);
    check(fabs(f - 220) < 0.05 && h > 10000, "TAPE at 0: the note as it was");
    ins_of(IT_TAPE, 127, 0, 0, 8, 8, f_a220);
    for (i = FS / 2; i + FS / 10 < pos; i += FS / 20) {
        f = freq(outl, i, i + FS / 10);
        lo = f < lo ? f : lo, hi = f > hi ? f : hi;
    }
    printf("  tape: WOW full: %.1f .. %.1f cents\n", cents(lo, 220), cents(hi, 220));
    check(cents(lo, 220) < -12 && cents(lo, 220) > -30 && cents(hi, 220) > 12 && cents(hi, 220) < 30, "TAPE: WOW wanders some 20 cents either way");
    check(click_of(outl, FS / 4, pos) < 12000 * pow(2 * M_PI * 220 / FS, 2) * 3, "TAPE: without a step");
    ins_of(IT_TAPE, 127, 127, 127, 3, 1, f_sq);
    printf("  tape: a loud square %.0f, after it %.0f\n", peakf(outl, 2000, pos), peakf(outl, FS * 2, pos));
    check(peakf(outl, 2000, pos) < 140000 && peakf(outl, FS * 2, pos) < 40, "TAPE: a square at 6x full scale: bounded; quiet after it");
}
static void t_sub_mix(void)
{
    double a, b;
    globals();
    part(0, 45);                                          /* A2, 110 Hz */
    mix(FS);
    a = goertz(outl, FS / 2, FS, 55);
    trk[0].p[P_ITYPE] = IT_SUB, trk[0].p[P_IMIX] = 127;
    mix(FS);
    b = goertz(outl, FS + FS / 2, FS * 2, 55);
    printf("  sub: in the mix, A2: 55 Hz %.0f -> %.0f\n", a, b);
    check(b > 10 * a + 500, "INSERT SUB on a part: the octave under it in the mix");
    globals();
    pos = 0;
    TDRUM->p[P_ITYPE] = IT_SUB, TDRUM->p[P_IMIX] = 127, TDRUM->p[P_PAN] = 0, song.g[G_DRREV] = 0;
    drum_on(36, 100);
    mix(FS / 2);
    {
        uint32_t i, same = 1;
        for (i = 0; i < pos; i++) same &= outl[i] == outr[i];
        check(TDRUM->ins_run && ins[NPART].type == IT_SUB && !ins[NPART + 1].w && !ins[NPART + 2].w && same,
              "INSERT SUB on the drums: one for left and right, in the middle");
    }
}
static double rt60(void)                                  /* from what is ringing now: the slope over up to 4 s */
{
    uint32_t a = pos, w = FS / 5, k = 2, k1;
    double l0, l1;
    buses(FS * 5, 300, 0, 0, 1);
    l0 = rmsf(outl, a + k * w, a + (k + 2) * w);
    for (k1 = k + 2; k1 < 23 && rmsf(outl, a + k1 * w, a + (k1 + 2) * w) > l0 / 60 && rmsf(outl, a + k1 * w, a + (k1 + 2) * w) > 5; k1++) ;
    l1 = rmsf(outl, a + k1 * w, a + (k1 + 2) * w);
    return 60 * (k1 - k) * 0.2 / (20 * log10(l0 / l1));
}
static void t_church(void)
{
    static const int SZ[3] = {0, 64, 127};
    double rt[3], hall, a, b;
    uint32_t k;
    globals();
    song.g[G_RSIZE] = 127, song.g[G_RDAMP] = 30, song.g[G_RMIC] = 127;
    buses(FS * 2, 300, 9000, 0, 1);
    hall = rt60();
    song.g[G_RTYPE] = 1;
    for (k = 0; k < 3u; k++) {
        pos = 0;
        song.g[G_RSIZE] = (int16_t)SZ[k];
        buses(FS * 4, 300, 9000, 0, 1);
        rt[k] = rt60();
    }
    printf("  church: RT60 at 300 Hz %.1f s, %.1f s, %.1f s (SIZE 0, 50, 100 %%); the hall's longest %.1f s\n", rt[0], rt[1], rt[2], hall);
    check(rt[0] > 0.7 && rt[1] > rt[0] * 1.4 && rt[2] > rt[1] * 1.5 && rt[2] > hall * 1.5, "CHURCH: RT60 by SIZE, longer than the hall");
    /* LOW: 220 Hz in, 110 Hz in the room */
    pos = 0;
    song.g[G_RSIZE] = 60;
    buses(FS * 3, 220, 9000, 0, 1);
    a = goertz(outl, FS * 2, FS * 3, 110);
    song.g[G_RLOW] = 127;
    buses(FS * 3, 220, 9000, 0, 1);
    b = goertz(outl, FS * 5, FS * 6, 110);
    printf("  church: LOW: 110 Hz under 220 Hz: %.1f -> %.0f\n", a, b);
    check(b > 100 && b > 20 * a, "CHURCH: LOW plays the octave under into the room");
    /* a drone, everything up: does the room clip? the lines at their ends, counted: as a track plays it, and at full scale */
    for (k = 0; k < 2u; k++) {
        uint32_t clip = 0, n = 0, i, j;
        song.g[G_RSIZE] = 127, song.g[G_RDIRT] = 127, song.g[G_RLOW] = 127;
        rev_clear();
        room.out = 0, room.type = 1;
        for (j = 0; j < 40u; j++) {
            pos = 0;
            buses(FS / 4, 146.8, k ? 30000 : 9000, 0, 1);
            for (i = 0; i < sizeof rev_line / 2u; i++, n++) clip += rev_line[i] >= 32767 || rev_line[i] <= -32768;
        }
        printf("  church: SIZE LOW DIRT full, a drone at %d for 10 s: %.3f %% of the lines at their ends, rms %.0f\n", k ? 30000 : 9000,
               100.0 * clip / n, rmsf(outl, 0, pos));
        check(clip * (k ? 100u : 1000u) < n, k ? "  .. at full scale: under 1 %" : "CHURCH: a drone, everything up: the room does not break up (under 0.1 %)");
    }
    /* the mic: near, the amps themselves; far, only the room (nothing at once) */
    for (k = 0; k < 2u; k++) {
        globals();
        rev_clear();
        room.out = 0, room.type = 1, song.g[G_RTYPE] = 1, song.g[G_RMIC] = k ? 127 : 0;
        pos = 0;
        buses(FS / 50, 300, 9000, 0, 1);
        if (!k) a = rmsf(outl, 0, pos); else b = rmsf(outl, 0, pos);
    }
    printf("  church: the first 20 ms: MIC near %.0f, far %.1f\n", a, b);
    check(a > 1000 && b < a / 50, "CHURCH: MIC near: the amps at once; far: only the room");
}
static void t_church_switch(void)
{
    double c, h0, h1;
    globals();
    buses(FS * 2, 220, 9000, 0, 1);
    song.g[G_RTYPE] = 1;
    buses(FS * 2, 220, 9000, 0, 1);
    song.g[G_RTYPE] = 0;
    buses(FS * 2, 220, 9000, 0, 1);
    c = click_of(outl, FS, pos), h0 = click_of(outl, FS, FS * 2), h1 = click_of(outl, FS * 3, FS * 4);
    printf("  church: HALL -> CHURCH -> HALL under a sine: worst step %.1f (the hall alone %.1f, the church %.1f)\n", c, h0, h1);
    check(c < 2 * (h0 > h1 ? h0 : h1) + 5 && room.type == 0 && !room.out, "HALL <-> CHURCH under a sound: no click, back to the hall as it was");
    song.g[G_RTYPE] = 1;
    buses(FS * 2, 220, 9000, 0, 1);
    pos = 0;
    rev_frz = 1;
    song.g[G_RTYPE] = 0;                                  /* (waits for the FREEZE's end) */
    buses(FS, 220, 0, 0, 1);
    h0 = rmsf(outl, FS / 2, pos);
    buses(FS * 9, 220, 0, 0, 1);
    h1 = rmsf(outl, pos - FS, pos);
    printf("  church: FREEZE: %.0f, 9 s later %.0f\n", h0, h1);
    check(h0 > 200 && fabs(h1 - h0) < 0.1 * h0 && room.type == 1, "FREEZE holds the church");
}
/* GLUE: a quiet part and a loud one, how far apart; a hit, how far it ducks the rest; 0: nothing */
static void t_glue(void)
{
    double q0, l0, q1, l1, d;
    uint32_t i;
    globals();
    part(0, 57), trk[0].p[P_LEVEL] = 40;
    mix(FS * 2);
    q0 = rmsf(outl, FS, FS * 2);
    song.g[G_GLUE] = 127;
    mix(FS * 3);
    q1 = rmsf(outl, FS * 4, FS * 5);
    d = click_of(outl, FS * 2 - FS / 4, FS * 3) / click_of(outl, FS, FS * 2 - FS / 4);
    globals();
    pos = 0, memset(&glue, 0, sizeof glue);
    for (i = 0; i < 3u; i++) {
        uint32_t k;
        part(i, 0), trk[i].p[P_LEVEL] = 127;
        for (k = 0; k < 4u; k++) trk_note_on(&trk[i], 40 + 12 * i + 5 * k, 127);
    }
    mix(FS * 2);
    l0 = rmsf(outl, FS, FS * 2);
    song.g[G_GLUE] = 127;
    mix(FS * 3);
    l1 = rmsf(outl, FS * 4, FS * 5);
    printf("  glue: a quiet part %.0f -> %.0f, three loud chords %.0f -> %.0f; turned up: worst step x%.2f\n", q0, q1, l0, l1, d);
    check(q1 > 2.5 * q0 && q1 < 4.6 * q0 && l1 < 1.3 * l0 && l1 / q1 < l0 / q0 / 2, "GLUE: quiet comes up, loud stays: the mix one body");
    check(d < 5, "GLUE: turned up without a click");
    song.g[G_GLUE] = 0;
    mix(FS);
    check(!glue.w, "GLUE at 0: out of the way again");
}
/* TEMPER: a chord's intervals; LOOSE: each note a little off, not the same each time */
static double note_hz(uint32_t k, uint32_t note, uint32_t to)
{
    double f;
    uint32_t a = pos;
    trk_note_on(&trk[k], note, 100);
    mix(FS);
    f = peak_hz(440 * pow(2, ((int)to - 69) / 12.0), a + FS / 4, a + FS);
    trk_note_off(&trk[k], note);
    mix(FS / 4);
    return cents(f, 440 * pow(2, ((int)to - 69) / 12.0));
}
static void t_temper(void)
{
    static const int8_t W[12] = {0, 12, 4, 16, -14, -2, -10, 2, 14, -16, -4, -12};
    double e = 0, lo = 99, hi = -99, a = 0;
    uint32_t i;
    globals();
    part(0, 0), trk[0].p[P_ROOT] = 9;
    for (i = 0; i < 3u; i++) pos = 0, a += fabs(note_hz(0, 57 + 4 * i, 57 + 4 * i));
    song.g[G_TEMPER] = 1;
    for (i = 0; i < 12u; i++) {
        double c;
        pos = 0, c = note_hz(0, 57 + i, 57 + i);
        e = fabs(c - W[i]) > e ? fabs(c - W[i]) : e;
    }
    song.g[G_TEMPER] = 2;
    for (i = 0; i < 12u; i++) {
        double c;
        pos = 0, c = note_hz(0, 60, 60);
        lo = c < lo ? c : lo, hi = c > hi ? c : hi;
    }
    printf("  temper: EQUAL off by %.0f; PURE within %.0f cents; LOOSE %.0f .. %.0f cents\n", a / 3, e, lo, hi);
    check(a / 3 <= 1 && e <= 2, "TEMPR PURE: every interval over the ROOT as strings tune it");
    check(lo >= -15 && hi <= 15 && hi - lo > 10, "TEMPR LOOSE: the same note, each time a little off");
}
/* SPRING: how long, where the energy is, the drip (its high notes later than the low), no blow-up, silent in the end */
static double cent_t(const float *x, uint32_t a, uint32_t b, double hz)      /* when hz comes, seconds after a */
{
    double m = 0, at = 0;
    uint32_t i;
    for (i = a; i + 220 < b; i += 22) {
        double g = goertz(x, i, i + 220, hz);
        if (g > m) m = g, at = (i + 110 - a) / (double)FS;
    }
    return at;
}
static void t_spring(void)
{
    double r1, r2, lo, hi, h;
    uint32_t i;
    globals();
    song.g[G_DMIX] = 0, song.g[G_RDAMP] = 0;
    pos = 0, buses(FS, 440, 0, 0, 0);
    buses(FS / 2, 330, 9000, 0, 1);
    h = rmsf(outl, FS + FS / 4, FS + FS / 2);
    song.g[G_RTYPE] = 2;
    buses(FS * 2, 440, 0, 0, 0);
    pos = 0;
    {   /* a click */
        static int32_t z[CTL], in[CTL], wl[CTL], wr[CTL];
        uint32_t b;
        for (b = 0; b < FS * 2 / CTL; b++) {
            memset(in, 0, sizeof in);
            if (!b) for (i = 0; i < 16u; i++) in[i] = 30000;
            fx_buses(z, z, in, wl, wr, CTL);
            for (i = 0; i < CTL; i++, pos++) outl[pos] = (float)wl[i], outr[pos] = (float)wr[i];
        }
    }
    lo = cent_t(outl, 0, FS / 14, 700), hi = cent_t(outl, 0, FS / 14, 2500);
    printf("  spring: a click's 700 Hz comes back after %.0f ms, its 2.5 kHz after %.0f ms\n", lo * 1000, hi * 1000);
    check(lo > 0.025 && hi > lo + 0.004, "SPRING: the drip, high notes behind the low");
    pos = 0;
    buses(FS / 2, 330, 9000, 0, 1);
    r1 = rmsf(outl, FS / 4, FS / 2);
    buses(FS * 6, 440, 0, 0, 0);
    r2 = rmsf(outl, FS, FS + FS / 2);
    printf("  spring: under a note %.0f (the hall %.0f), 0.5 .. 1 s after it %.0f, 6 s after %.1f\n", r1, h, r2, rmsf(outl, pos - FS / 2, pos));
    check(r1 > h / 2.5 && r1 < h * 2.5 && r2 > r1 / 40 && rmsf(outl, pos - FS / 2, pos) < 3, "SPRING: as loud as the hall, dies away");
    song.g[G_RSIZE] = 127, song.g[G_RDIRT] = 127, song.g[G_RLOW] = 127;
    pos = 0;
    buses(FS * 4, 110, 150000, 0, 1);
    buses(FS * 12, 110, 0, 0, 0);
    printf("  spring: SIZE LOW DIRT full, 5x full scale: %.0f, 12 s after %.1f\n", peakf(outl, 0, pos), peakf(outl, pos - FS, pos));
    check(peakf(outl, 0, pos) <= 98304 && peakf(outl, pos - FS, pos) < 5, "SPRING: everything up: bounded, silent in the end");
}
static void t_width(void)
{
    uint32_t i, same = 1;
    double s0 = 0, s1 = 0;
    globals();
    part(0, 57);
    trk[0].p[P_PAN] = -40, trk[0].p[P_REV] = 80;
    mix(FS);
    for (i = FS / 2; i < FS; i++) s0 += fabs(outl[i] - outr[i]);
    song.g[G_WIDTH] = 63;
    mix(FS);
    for (i = FS + FS / 2; i < FS * 2; i++) s1 += fabs(outl[i] - outr[i]);
    song.g[G_WIDTH] = -64;
    mix(FS);
    for (i = FS * 2 + FS / 2; i < FS * 3; i++) same &= fabs(outl[i] - outr[i]) <= 1;
    printf("  width: |left - right| %.0f -> %.0f at the top\n", s0 / (FS / 2), s1 / (FS / 2));
    check(s1 > 1.5 * s0 && same, "WIDTH: the top nearly twice as wide, the bottom mono");
}
static void t_fuzz(void)
{
    static const uint8_t G[17] = {G_GLUE, G_TEMPER, G_MORPH, G_DTAPE, G_DREV, G_THROW, G_DCUT, G_RTYPE, G_RLOW, G_RDIRT, G_RMIC, G_AIR, G_WIDTH, G_DTIME,
                                  G_DFDBK, G_RSIZE, G_BPM};
    uint32_t r = 12345, i, k, s;
    double pk = 0;
    globals();
    for (k = 0; k < NPART; k++) {
        part(k, 0);
        trk[k].p[P_REV] = 100, trk[k].p[P_DLY] = 100, trk[k].p[P_LEVEL] = 127;
        for (i = 0; i < 4u; i++) trk_note_on(&trk[k], 33 + 12 * k + 7 * i, 127);
    }
    for (i = 0; i < 16u; i++) dstep_set(&TDRUM->dstep[i], i % 5u, LV_HARD, i & 1u);
    TDRUM->p[P_SLEN] = 16, transport_req = 1, song.master_q12 = 4096;
#define RND(n) ((r = r * 1664525u + 1013904223u) >> 8) % (n)
    for (s = 0; s < 400u; s++) {
        uint32_t g = G[RND(17)];
        song.g[g] = (int16_t)(GP[g].min + (int32_t)(RND((uint32_t)(GP[g].max - GP[g].min + 1))));
        k = RND(NTRK);
        trk[k].p[P_ITYPE] = (int16_t)(RND(4) ? IT_SUB : RND(IT_N));
        trk[k].p[P_IA] = (int16_t)(RND(128)), trk[k].p[P_IB] = (int16_t)(RND(128)), trk[k].p[P_IC] = (int16_t)(RND(128));
        trk[k].p[P_MUTE] = !(RND(4)), song.sel = (uint8_t)(RND(NTRK)), song.solo = (uint8_t)(RND(5) ? 0 : 1u << RND(4));
        thr_req = (uint8_t)(RND(4)), punch.req = (int8_t)(RND(6) ? -1 : PX_FREEZE);
        drum_noecho = (uint16_t)(RND(65536)), drum_norev = (uint16_t)(RND(65536));
        pos = 0;
        mix(FS / 20);
        pk = peakf(outl, 0, pos) > pk ? peakf(outl, 0, pos) : pk, pk = peakf(outr, 0, pos) > pk ? peakf(outr, 0, pos) : pk;
    }
    for (k = 0; k < NPART; k++)
        for (i = 0; i < 4u; i++) trk_note_off(&trk[k], 33 + 12 * k + 7 * i);
    transport_req = 2, thr_req = 0, punch.req = -1, song.solo = 0, song.g[G_DFDBK] = 60, song.g[G_RSIZE] = 60;
    for (k = 0; k < NTRK; k++) trk[k].p[P_ITYPE] = 0;
    pos = 0;
    mix(FS * 22);
    printf("  fuzz: 400 random settings, everything loud: peak %.0f; 22 s after the last note %.1f\n", pk, peakf(outl, pos - FS, pos));
    check(pk <= 32767 && peakf(outl, pos - FS, pos) <= 8, "every setting at random: bounded, and silent in the end");
}
int main(void)
{
    static void (*const T[])(void) = {t_tape, t_tape_silent, t_torev, t_throw, t_cut, t_sends, t_air, t_sub, t_sub_mix, t_drone, t_drone_part, t_smash, t_wobble, t_church,
                                      t_church_switch, t_width, t_glue, t_temper, t_spring, t_fuzz};
    uint32_t i;
    int bad = 0;
    for (i = 0; i < sizeof T / sizeof T[0]; i++) {
        pid_t p;
        int st = 0;
        fflush(stdout);
        p = fork();
        if (!p) {
            T[i]();
            fflush(stdout);
            _exit(fails);
        }
        waitpid(p, &st, 0);
        if (WIFSIGNALED(st)) printf("space: test %u crashed (signal %d)\n", i, WTERMSIG(st));
        bad += WIFEXITED(st) ? WEXITSTATUS(st) : 1;
    }
    printf("space: %s\n", bad ? "FAILED" : "all checks ok");
    return bad;
}
