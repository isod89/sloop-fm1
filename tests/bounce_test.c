/* SPDX-License-Identifier: GPL-3.0-only */
/* SPOOL, SAVE > BOUNCE (firmware/src/bounce.c, editor.c bounce_poll) on the whole firmware (editor_host.c): the loop as it
 * sounds into a user sample slot, and back: as a bed under the mix in time with the transport, as a sound, as 16 chops.
 *   plan     every BARS at every tempo: inside the ring and the slot, the best rate that fits
 *   bed      the loop bounced, its tracks cleared: the same music from GLO > TEXTURE, as loud, on the beat, for minutes, at
 *            another tempo too; bounced again with a new part on top: both are on it
 *   seam     a drone over the loop's end: no click
 *   loop     its pitch as a sound of a track; an octave down is half as fast
 *   chops    16 zones, each its piece of the loop, on the drum track's lanes
 *   safe     a slot in use asks first; STOP, GO again: nothing written; a flash error said; the punch-ins work after it
 * Each in a fork()ed child. Exit status: the number of failed checks. */
#include "editor_host.c"
#include <sys/wait.h>
static int fails;
static void check(int ok, const char *what)
{
    printf("bounce: %-92s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}
#define MAXN (FS * 40u)
static float rec[MAXN], rec2[MAXN];
static uint32_t pos;
/* nf frames of the UI, the audio kept in x (as ui_frame, editor_host.c) */
static void play(float *x, uint32_t blocks)
{
    static int32_t o[CTL * 2];
    uint32_t q, i;
    for (q = 0; q < blocks; q++) {
        mix_block(o, CTL);
        for (i = 0; x && i < CTL && pos < MAXN; i++) x[pos++] = (float)(o[2u * i] + o[2u * i + 1u]) / 2;
        if (q % 22u == 21u) { ed_service(); ui_input(); ui_draw(); bounce_poll(); sections_flush(); fm1_ms += 16; }
    }
}
static double rmsf(const float *x, uint32_t a, uint32_t b)
{
    double e = 0; uint32_t i;
    for (i = a; i < b; i++) e += (double)x[i] * x[i];
    return sqrt(e / (b - a));
}
static double goertz(const float *x, uint32_t a, uint32_t b, double hz)
{
    double w = 2 * M_PI * hz / FS, c = 2 * cos(w), s1 = 0, s2 = 0, s0, n = (double)(b - a); uint32_t i;
    for (i = a; i < b; i++) s0 = (0.5 - 0.5 * cos(2 * M_PI * (i - a) / n)) * x[i] + c * s1 - s2, s2 = s1, s1 = s0;
    return sqrt(fabs(s1 * s1 + s2 * s2 - c * s1 * s2)) * 4 / n;
}
/* how alike y at b is to x at a (n samples), at the best shift within +-m; the shift */
static double alike(const float *x, uint32_t a, const float *y, uint32_t b, uint32_t n, int m, int *shift)
{
    double best = -2; int k;
    for (k = -m; k <= m; k += 2) {
        double xy = 0, xx = 0, yy = 0; uint32_t i;
        for (i = 0; i < n; i += 3u) { double p = x[a + i], q = y[(int)(b + i) + k]; xy += p * q, xx += p * p, yy += q * q; }
        xy /= sqrt(xx * yy) + 1e-9;
        if (xy > best) best = xy, *shift = k;
    }
    return best;
}
static uint32_t bar_n(void) { return FS * 240u / (uint32_t)song.g[G_BPM]; }
static void blank(void)
{
    uint32_t k;
    fm1_irq_off();
    for (k = 0; k < NTRK; k++) steps_clear(&trk[k]), trk[k].p[P_SLEN] = 16, trk[k].p[P_MUTE] = 0;
    fm1_irq_on();
    song.g[G_DMIX] = 0;
}
static void note(uint32_t k, uint32_t st, uint32_t n)
{
    step_t *q = &trk[k].step[st];
    q->n = 1, q->note[0] = (uint8_t)n, q->time = ST_NOTE, q->vel = 100;
}
static void loop_a(void)                                  /* a bass line and a kick */
{
    static const uint8_t N[8] = {33, 45, 36, 48, 40, 52, 43, 38};
    uint32_t i;
    blank();
    for (i = 0; i < 8u; i++) note(0, 2u * i, N[i] + 12u);
    for (i = 0; i < 16u; i += 4u) dstep_set(&TDRUM->dstep[i], 0, LV_NORM, 0);
    trk[0].p[P_REV] = 30;
}
/* the knob: a detent arms, the next acts */
static void go(void)
{
    ui.menu = 0; go_home(); ui_input();
    while (strcmp(PAGES[ui.page].title, "BOUNCE")) { open_family(FAM_SAVE); ui_input(); }
    encs[panel.enc[EN_K4]] = 1; ui_input();
    encs[panel.enc[EN_K4]] = 1; ui_input();
}
static int bounce(uint32_t slot, uint32_t bars, uint32_t as)     /* GO .. written; 0: it did not get there */
{
    uint32_t i;
    song.g[G_BSLOT] = (int16_t)slot, song.g[G_BBARS] = (int16_t)bars, song.g[G_BAS] = (int16_t)as;
    go();
    if (!bnc.st) return 0;
    for (i = 0; i < 6000u && bnc.st; i++) play(0, 22);
    return !bnc.st && usr_nz[slot] && !fl_bad;
}
static void stop(void) { transport_req = 2; play(0, FS * 3 / CTL); }

static void t_plan(void)
{
    uint32_t b, t, n, d; int ok = 1;
    for (t = 40; t <= 240u; t++)
        for (b = 1; b <= 8u; b *= 2u) {
            double want;
            song.g[G_BPM] = (int16_t)t;
            d = bounce_plan(b, &n), want = 240.0 * b * FS / t;
            ok &= d ? n + BN_X <= PUNCH_N * 4u && (n + BN_X) / 2u <= SMP_USER_SIZE - SMP_USER_DATA && fabs((double)n * d - want) < d + 1 &&
                      (d == 1u || want / (d - 1u) + BN_X > PUNCH_N * 4u)
                    : want / 4 + BN_X > PUNCH_N * 4u;
        }
    song.g[G_BPM] = 90;
    printf("  plan: at 90: 1 bar 1/%u, 2 bars 1/%u, 4 bars 1/%u, 8 bars %u\n", bounce_plan(1, &n), bounce_plan(2, &n), bounce_plan(4, &n), bounce_plan(8, &n));
    check(ok, "BARS at every tempo: the best rate that fits the ring and the slot, or none");
}
static void t_bed(void)
{
    double a, b, l0, l1, a2; int s0 = 0, s1 = 0, s2 = 0, ok; uint32_t bar;
    song.g[G_BPM] = 100, bar = bar_n();
    loop_a();
    transport_req = 1, pos = 0;
    play(rec, bar * 4 / CTL);
    stop();
    ok = bounce(0, 1, BA_BED);                            /* 2 bars into USR1 */
    check(ok && !song.playing && usr_nz[0] == 1u && usr_bars[0] == 2u && usr_bpm[0] == 100u && song.g[G_TXSRC] == TX_USR1 && song.g[G_TXLVL] == 127,
          "GO: once through, 2 bars recorded, stopped, written to USR1, under the mix");
    blank(), trk[0].p[P_REV] = 0;
    play(0, FS / CTL);
    transport_req = 1, pos = 0;
    play(rec2, bar * 12 / CTL);
    a = alike(rec, bar * 2, rec2, bar * 2, bar, 400, &s0), b = alike(rec, bar * 2, rec2, bar * 10, bar, 400, &s1);
    l0 = rmsf(rec, bar * 2, bar * 4), l1 = rmsf(rec2, bar * 2, bar * 4);
    printf("  bed: like the loop %.3f (%+.1f ms), 8 bars on %.3f (%+.1f ms); level %.0f -> %.0f\n", a, s0 * 1000.0 / FS, b, s1 * 1000.0 / FS, l0, l1);
    check(a > 0.9 && b > 0.9 && abs(s0) < 220 && abs(s1) < 220, "BED: the tracks cleared, the same music, on the beat (5 ms), bar after bar");
    check(l1 > l0 * 0.8 && l1 < l0 * 1.2, "BED: as loud as it was");
    {   /* minutes on */
        uint32_t k;
        for (k = 0; k < 60u; k++) play(0, bar * 2 / CTL);
        while (clk_beat % 8u || clk_pos > 200u * BEAT_U / 20000u) play(0, 1);
        pos = 0, play(rec2, bar * 2 / CTL);
        a2 = alike(rec, bar * 2, rec2, 400, bar, 399, &s2);
        printf("  bed: %u bars later %.3f (%+.1f ms)\n", clk_beat / 4u, a2, (s2 + 400) * 1000.0 / FS);
        check(a2 > 0.9 && abs(s2 + 400) < 300, "BED: still on the beat after 5 minutes");
    }
    stop();
    song.g[G_BPM] = 120;                                  /* faster: the tape too */
    transport_req = 1, pos = 0;
    play(rec2, bar_n() * 6 / CTL);
    {
        double f0 = goertz(rec2, bar_n() * 4, bar_n() * 4 + bar_n() / 8, 220 * 1.2 / 2), f1 = goertz(rec2, bar_n() * 4, bar_n() * 4 + bar_n() / 8, 110);
        uint32_t at = tx.upos % (usr_zone[0][0].le - usr_zone[0][0].ls + 1u), n = usr_zone[0][0].le - usr_zone[0][0].ls + 1u;
        printf("  bed: at 120: 132 Hz %.0f, 110 Hz %.0f; %.3f of the loop at a line\n", f0, f1, (double)at / n);
        check(f0 > 3 * f1 && (at < n / 100u || at > n - n / 100u), "BED at another tempo: faster and higher, as a tape, still on the beat");
    }
    stop();
    song.g[G_BPM] = 100;
    note(1, 0, 76), note(1, 8, 79);                       /* a tune on top, bounced with the bed into another slot */
    ok = bounce(1, 1, BA_BED);
    blank();
    play(0, FS / CTL);
    transport_req = 1, pos = 0;
    play(rec2, bar * 4 / CTL);
    a = goertz(rec2, bar * 2, bar * 2 + bar / 8, 659.3), b = goertz(rec2, bar * 2, bar * 2 + bar / 8, 110);
    printf("  bed: with a tune on top, bounced again: the tune %.0f, the bass %.0f\n", a, b);
    check(ok && song.g[G_TXSRC] == TX_USR1 + 1 && a > 100 && b > 100, "bounced again with a part on top: both on the new bed");
}
static void t_seam(void)
{
    double w0 = 0, w1 = 0; uint32_t bar, i, n; int ok;
    song.g[G_BPM] = 120, bar = bar_n();
    blank();
    TDRUM->p[P_MUTE] = 1;
    host_preset(&trk[0], 0, 0);
    trk[0].p[P_E4] = 40, trk[0].p[P_SUS] = 127, trk[0].p[P_LEVEL] = 100;
    trk[0].p[P_SLEN] = 16, trk[0].p[P_SGATE] = 127;
    for (i = 0; i < 16u; i++) note(0, i, 45), trk[0].step[i].time = i ? ST_TIE : ST_NOTE;
    song.g[G_DMIX] = 0;
    trk[0].p[P_REV] = 100, song.g[G_RSIZE] = 127;
    ok = bounce(2, 1, BA_BED);
    blank(), trk[0].p[P_REV] = 0;
    play(0, FS * 8 / CTL);
    transport_req = 1, pos = 0;
    play(rec2, bar * 8 / CTL);
    n = bar * 2;
    for (i = FS / 4; i + 2 < bar * 8; i++) {              /* the slope's largest step: near the loop's ends, elsewhere */
        double d = fabs(rec2[i + 1] - 2 * rec2[i] + rec2[i - 1]);
        uint32_t q = i % n;
        if (q < 300u || q > n - 300u) w1 = d > w1 ? d : w1; else w0 = d > w0 ? d : w0;
    }
    printf("  seam: a drone's worst step at the loop's ends %.0f, elsewhere %.0f (rms %.0f)\n", w1, w0, rmsf(rec2, bar, bar * 8));
    check(ok && w1 <= w0 * 1.2 && rmsf(rec2, bar, bar * 8) > 100, "a drone over the loop's end: no click");
}
static void t_loop(void)
{
    double f, g; int ok;
    song.g[G_BPM] = 120;
    blank();
    host_preset(&trk[0], 0, 0), trk[0].p[P_SUS] = 127, trk[0].p[P_LEVEL] = 100, trk[0].p[P_SLEN] = 16;
    { uint32_t i; for (i = 0; i < 16u; i++) note(0, i, 57), trk[0].step[i].time = i ? ST_TIE : ST_NOTE; }
    TDRUM->p[P_MUTE] = 1, trk[0].p[P_REV] = 0;
    ok = bounce(3, 0, BA_LOOP);
    ok &= !song.g[G_TXSRC];
    blank();
    trk[1].eng_req = 0; while (strcmp(ENGINES[trk[1].eng_req]->name, "SAMPLE")) trk[1].eng_req++;
    trk[1].engine = trk[1].eng_req;
    trk[1].p[P_E0] = SMP_NSETS + 3, trk[1].p[P_E1] = 0, trk[1].p[P_E2] = 0, trk[1].p[P_E3] = 1, trk[1].p[P_E4] = 127, trk[1].p[P_E6] = 0;
    trk[1].p[P_SUS] = 127, trk[1].p[P_LEVEL] = 100, trk[1].p[P_REV] = trk[1].p[P_DLY] = trk[1].p[P_CHOR] = 0;
    trk_note_on(&trk[1], 60, 100);
    pos = 0, play(rec2, FS / CTL);
    f = goertz(rec2, FS / 4, FS, 220);
    trk_note_off(&trk[1], 60), play(0, FS / CTL), trk_note_on(&trk[1], 48, 100);
    pos = 0, play(rec2, FS / CTL);
    g = goertz(rec2, FS / 4, FS, 110);
    printf("  loop: A3 back at C4: 220 Hz %.0f; an octave down 110 Hz %.0f (220: %.0f)\n", f, g, goertz(rec2, FS / 4, FS, 220));
    check(ok && f > 300 && g > 300 && g > 2 * goertz(rec2, FS / 4, FS, 220), "LOOP: on a track at its pitch, an octave down half as fast");
}
static void t_chops(void)
{
    uint32_t i, bar; int ok, sh = 0; double worst = 1;
    song.g[G_BPM] = 100, bar = bar_n();
    loop_a();
    trk[0].p[P_REV] = 0;
    for (i = 0; i < 16u; i++) note(0, i, 45u + i * 5u % 17u);
    transport_req = 1, pos = 0, play(rec, bar * 4 / CTL), stop();
    ok = bounce(0, 0, BA_CHOPS);                          /* 1 bar */
    ok &= usr_nz[0] == 16u && !usr_bars[0];
    for (i = 0; ok && i < 16u; i++) ok &= usr_zone[0][i].lo == LANE_NOTE[i] && !usr_zone[0][i].looped;
    check(ok, "CHOPS: 16 pieces on the drum track's 16 lanes");
    blank();
    for (i = 0; i < NPART; i++) trk[i].p[P_MUTE] = 1;
    TDRUM->p[P_E0] = DRUM_USR;
    for (i = 0; i < 16u; i++) dstep_set(&TDRUM->dstep[i], i, LV_HARD, 0);     /* in order: the loop again */
    song.g[G_DRREV] = 0, song.g[G_DRLVL] = 127;
    transport_req = 1, pos = 0, play(rec2, bar * 4 / CTL);
    for (i = 0; i < 16u; i++) {
        double q = alike(rec, bar + i * bar / 16u + 300, rec2, bar + i * bar / 16u + 300, bar / 16u - 700, 250, &sh);
        worst = q < worst ? q : worst;
    }
    printf("  chops: played in order, each like its sixteenth of the loop: the least %.3f\n", worst);
    check(worst > 0.8, "CHOPS: a kit whose sounds in order are the loop");
}
static void t_safe(void)
{
    uint32_t e, i; int ok; uint8_t keep[600];
    song.g[G_BPM] = 120;
    loop_a();
    ok = bounce(0, 0, BA_LOOP);
    memcpy(keep, smp_user_xip(0), sizeof keep), e = fl_erases;
    ui.arm = 0;
    encs[panel.enc[EN_K4]] = 1, ui_input();
    check(ok && !bnc.st && ui.arm == G_BGO, "a slot in use: GO asks first");
    encs[panel.enc[EN_K4]] = 1, ui_input();
    play(0, 2200);
    ok = bnc.st == BN_REC || bnc.st == BN_WAIT;
    transport_req = 2;
    play(0, 2200);
    check(ok && !bnc.st && fl_erases == e && !memcmp(keep, smp_user_xip(0), sizeof keep) && usr_nz[0], "STOP meanwhile: nothing written, the slot as it was");
    go(), play(0, 220), ok = bnc.st != 0, encs[panel.enc[EN_K4]] = 1, ui_input(), transport_req = 2, play(0, 2200);
    check(ok && !bnc.st && fl_erases == e, "GO again meanwhile: called off");
    song.g[G_BPM] = 60, song.g[G_BBARS] = 3, go();
    check(!bnc.st && fl_erases == e, "8 bars at 60: too long, said");
    song.g[G_BPM] = 120, song.g[G_BBARS] = 0;
    for (i = 0, ok = 1; i < PUNCH_N; i++) ok &= !punch_ring[i] || punch.w;
    transport_req = 1, play(0, 3000);
    pos = 0, play(rec, 700), punch.req = PX_LOOP8, pos = 0, play(rec2, 1400), punch.req = -1;
    check(rmsf(rec2, 5000, 40000) > rmsf(rec, 0, 20000) / 6 && audio_bad == 0, "the punch-in FX work again after it");
    stop();
    flash_ok = 0;
    ok = !bounce(1, 0, BA_BED) && !bnc.st && !usr_nz[1] && !song.g[G_TXSRC];
    flash_ok = 1;
    check(ok, "no flash: said, nothing changed");
}
int main(void)
{
    static void (*const T[])(void) = {t_plan, t_bed, t_seam, t_loop, t_chops, t_safe};
    uint32_t i;
    pid_t p[8];
    int bad = 0;
    harness_init();
    go_home();
    ui_frame();
    for (i = 0; i < sizeof T / sizeof T[0]; i++) {
        fflush(stdout);
        p[i] = fork();
        if (!p[i]) { T[i](); fflush(stdout); _exit(fails); }
    }
    for (i = 0; i < sizeof T / sizeof T[0]; i++) {
        int st = 0;
        waitpid(p[i], &st, 0);
        if (WIFSIGNALED(st)) printf("bounce: test %u crashed (signal %d)\n", i, WTERMSIG(st));
        bad += WIFEXITED(st) ? WEXITSTATUS(st) : 1;
    }
    printf("bounce: %s\n", bad ? "FAILED" : "all checks ok");
    return bad;
}
