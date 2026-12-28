/* SPDX-License-Identifier: GPL-3.0-only */
/* Dub and drone (FX > DUB, CHURCH, SPACE; INSERT SUB), included by fx.c. After two ways of making records:
 *   the dub mix of a live band (Zak with Fishmans): an echo that is an instrument (its speed, its runaway), thrown from
 *   one sound at a time, on into the reverb; parts cut to their echoes, everything but the lead stepped back into the air;
 *   drones played back into a church (John 'Spud' Murphy with Lankum): clean, an octave down and distorted together, the
 *   room recorded near or far, squashed and laid under the dry sound.
 * Every setting's default is off, and off nothing here runs: the mix is SLOOP's, bit for bit (tests/golden.txt).
 *
 * TAPE (G_DTAPE): the delay line as a tape loop, everything turned up together by one knob:
 *   the read head glides to a new TIME or tempo (the pitch bends, up to 3/8 faster or slower), wow (0.55 Hz) and flutter
 *   (6.3 Hz) move it, the loop loses lows (110 Hz) and highs at every turn, the recording saturates (tanh, 1.5 .. 3x,
 *   its gain taken back for a small signal). FDBK past 2/3 goes on to 1.25: past ~88 % the echo feeds itself, held by the
 *   saturation, until FDBK comes down. Silence stays silence: the last +-3 steps are not fed back. */
static struct {
    int32_t k;                                          /* TAPE now, Q8: glides (46 ms for all of it); 0: the clean delay */
    int32_t rd, r1;                                     /* the read head: its place (Q12 samples back), with the wow */
    int32_t hp;                                         /* the loop's low cut, Q8 */
    uint32_t wow, flut;                                 /* phases */
} tape;
static int32_t dly_out[CTL];                            /* the delay's return this block */

static __attribute__((noinline)) void dly_tape(const int32_t *in, uint32_t n, uint32_t dl, int32_t fb, int32_t col, int32_t dmix)
{
    int32_t to = (int32_t)(dl << 12), d = to - tape.rd, k, kb, r0 = tape.r1, r1, dr, drive, inv, mx, i, hk, m;
    int32_t lp = fx.dly_lp, hp = tape.hp;
    uint32_t w = fx.dly_w;
    tape.k += clamp((clamp(song.g[G_DTAPE], 0, 127) << 8) - tape.k, -512, 512);
    k = tape.k >> 8;
    kb = tape.k >= 4096 ? 65536 : tape.k << 4;          /* the saturation and the wider FDBK: all in by TAPE 16 */
    tape.rd = d < 128 && d > -128 ? to : tape.rd + clamp(d >> 7, -(12 << 12), 12 << 12);
    tape.wow += 1714000u, tape.flut += 19634000u;       /* 0.55 and 6.3 Hz, a block at a time */
    m = ((32767 + osc_sine(tape.wow)) * 25 >> 1) + ((32767 + osc_sine(tape.flut)) >> 1);   /* +-100 and +-4 samples */
    r1 = tape.r1 = clamp(tape.rd + mulq16(m, (uint32_t)tape.k * 2u), 16 << 12, (int32_t)(DLY_LEN - 2u) << 12);
    dr = r1 - r0;
    if (song.g[G_DFDBK] > 80)
        fb += mulq16(18400 + (song.g[G_DFDBK] - 80) * 565 - song.g[G_DFDBK] * 230, (uint32_t)kb);
    fb >>= 2;                                           /* (Q13: past 1) */
    col -= (col * k) >> 9;                              /* a quarter darker at full */
    hk = k * 258;
    drive = 6144 + k * 48;                              /* Q12, 1.5 .. 3x */
    inv = (int32_t)((4096u << 15) / (uint32_t)drive);
    mx = (dmix >> 1) + ((dmix * k) >> 9);               /* the return, Q13 of the line x 2: up to 1.5x (the saturation) */
    for (i = 0; i < (int32_t)n; i++, w++) {
        int32_t r = r0 + ((dr * i) >> CTL_LOG2), x, y, v, s;
        uint32_t p = w - ((uint32_t)r >> 12);
        x = dly_buf[p & (DLY_LEN - 1u)];
        x += ((dly_buf[(p - 1u) & (DLY_LEN - 1u)] - x) * (r & 4095)) >> 12;
        lp += mulq15(x - lp, col);
        hp += ((lp << 8) - hp) >> 6;
        y = lp - mulq15(hp >> 8, hk);
        if ((uint32_t)(y + 3) <= 6u)
            y = 0;
        v = clamp((in[i] >> 1) + ((y * fb) >> 13), -131071, 131071);
        s = mulq15(softclip((v * drive) >> 12), inv);
        dly_buf[w & (DLY_LEN - 1u)] = (int16_t)clamp(v + mulq16(s - v, (uint32_t)kb), -32768, 32767);
        dly_out[i] = (x * mx) >> 13;
    }
    fx.dly_w = w;
    fx.dly_lp = lp;
    tape.hp = hp;
}

/* SUB: the sound an octave down, every note of a chord or a drone at once (INSERT SUB; the church's LOW). The last 46 ms
 * at 22.05 kHz, read at half the speed: the read head falls behind and jumps forward again where the wave is most like
 * the place it leaves (the least sum of differences over 5 ms, searched over 6 blocks), fading over 3 ms: whole periods of
 * anything down to ~45 Hz. */
#define SUB_LEN 1024u
#define SUB_FAR 900u                                    /* samples behind: the search starts (the jump 48 later) */
#define SUB_JMAX 736
#define SUB_JMIN 250
#define SUB_NC 21                                       /* jumps tried a block, 4 samples apart: 6 blocks for all */
typedef struct {
    int16_t r[SUB_LEN];                                 /* at a quarter (headroom) */
    int32_t o[CTL];                                     /* in: the half-rate samples; out: the octave down */
    union {
        struct {
            uint32_t w, rp, rx;                         /* next write; the read heads (Q2): now, the one fading out */
            int32_t xf;                                 /* the fade left, Q2 samples read */
            uint32_t sr, be;                            /* the search: where the head will be, the least difference */
            int32_t j, bj;                              /* the next jump to try, the best */
            uint8_t sk;                                 /* blocks of it left */
        };
        struct {                                        /* INSERT DRONE (fx.c ins_drone): four strings share r */
            int32_t dl[4], dlp[4], dhp[4];              /* their lengths (Q8, 0: not yet), damping, DC */
            uint16_t dw[4];                             /* where each writes next */
        };
    };
    int32_t env, g, px;                                 /* INSERT SUB: SQSH's envelope and gain (Q12); the last input */
} sub_t;
static sub_t sub_v[NPART + 2u];                         /* the parts, the drum track, the church */

static uint32_t sub_diff(const sub_t *u, int32_t j, uint32_t np, uint32_t st)
{
    uint32_t k, a = u->sr, b = u->sr + (uint32_t)j, s = 0;
    for (k = 0; k < np; k++, a += st, b += st) {
        int32_t d = u->r[a & (SUB_LEN - 1u)] - u->r[b & (SUB_LEN - 1u)];
        s += (uint32_t)(d < 0 ? -d : d);
    }
    return s;
}
/* m (<= CTL / 2) samples at 22.05 kHz in u->o -> the octave down in u->o: st 1: 2 m samples at 44.1 kHz, 2: m at 22.05 */
static __attribute__((noinline)) void sub_run(sub_t *u, uint32_t m, uint32_t st)
{
    uint32_t i, no = st == 1u ? 2u * m : m;
    for (i = 0; i < m; i++, u->w++)
        u->r[u->w & (SUB_LEN - 1u)] = (int16_t)clamp((u->o[i] + 2) >> 2, -32767, 32767);
    if (u->sk) {
        for (i = 0; i < SUB_NC && u->j >= SUB_JMIN; i++, u->j -= 4) {
            uint32_t e = sub_diff(u, u->j, 24, 5);
            if (e < u->be)
                u->be = e, u->bj = u->j;
        }
        if (!--u->sk) {                                 /* found: to the sample, then the jump */
            int32_t j, c = u->bj;
            u->be = 0xFFFFFFFFu;
            for (j = c + 3; j >= c - 3; j--) {
                uint32_t e = sub_diff(u, j, 48, 2);
                if (e < u->be)
                    u->be = e, u->bj = j;
            }
            u->rx = u->rp;
            u->rp += (uint32_t)u->bj * 4u;
            u->xf = 256;
        }
    } else if (u->xf <= 0 && (u->w * 4u - u->rp) >> 2 >= SUB_FAR) {
        u->sk = 6;
        u->sr = (u->rp >> 2) + 6u * (m >> 1);
        u->be = 0xFFFFFFFFu;
        u->j = u->bj = SUB_JMAX;
    }
    for (i = 0; i < no; i++) {
        int32_t a = u->r[(u->rp >> 2) & (SUB_LEN - 1u)], b = u->r[((u->rp >> 2) + 1u) & (SUB_LEN - 1u)];
        int32_t y = a * 4 + (b - a) * (int32_t)(u->rp & 3u);
        u->rp += st;
        if (u->xf > 0) {
            a = u->r[(u->rx >> 2) & (SUB_LEN - 1u)], b = u->r[((u->rx >> 2) + 1u) & (SUB_LEN - 1u)];
            a = a * 4 + (b - a) * (int32_t)(u->rx & 3u);
            y += ((a - y) * u->xf) >> 8;
            u->rx += st;
            u->xf -= (int32_t)st;
        }
        u->o[i] = y;
    }
}
static void sub_reset(sub_t *u)
{
    memset(u, 0, sizeof *u);
    u->rp = 0u - 64u * 4u;                              /* 64 samples behind */
    u->g = 4096;
}

/* CHURCH (G_RTYPE): the hall's four lines and two diffusers (fx.c rev_core) at half the rate: twice the room, 70 .. 126 ms
 * between its walls, 1.5 .. 11 s by SIZE, dark. The reverb send plays into it as through amps set up in the nave: clean,
 * LOW an octave down (sub_run), DIRT distorted (with the octave: its harmonics), all together; MIC: from beside the amps
 * (them, and the first reflections: two more diffusers) to the far end (the room alone). What goes in is held back while
 * the room is near its limit (room.in): a loud drone fills it without breaking up. HALL <-> CHURCH: the old room
 * fades out, the lines are cleared, the new one fades in (12 ms each); not while FREEZE holds it. */
static const uint16_t CH_AP[2] = {191, 277};
#define SP_N 32u                                        /* SPRING: all-passes a spring */
static struct {
    uint8_t type;                                       /* the room running */
    int32_t out;                                        /* faded out by, Q15 (0: heard) */
    int32_t lp, hp, pl, pr;                             /* the way in (to 22.05 kHz), DIRT's low cut (Q8), the last sample out */
    int32_t low, dirt;                                  /* LOW, DIRT now, Q15: glide */
    int32_t in;                                         /* how much is held back of what goes in, Q15 (0: nothing) */
    uint16_t api[2];
    union {
        int16_t ap[191 + 277];
        struct { int32_t a[2][2][SP_N], lp[2], pl[2], hp[2]; uint16_t w[2]; } sp;   /* SPRING's */
    };
} room;

static void rev_clear(void)
{
    memset(rev_line, 0, sizeof rev_line);
    memset(rev_ap, 0, sizeof rev_ap);
    memset(fx.line_i, 0, sizeof fx.line_i);
    memset(fx.ap_i, 0, sizeof fx.ap_i);
    memset(fx.line_lp, 0, sizeof fx.line_lp);
    memset(&room, 0, sizeof room);
}
static void rev_core(const int32_t *in, int32_t *l, int32_t *r, uint32_t n, uint32_t sh, int32_t ig, int32_t g, int32_t lpk,
                     int32_t ma, int32_t mb);           /* fx.c */
static __attribute__((noinline)) void room_amps(const int32_t *in, int32_t *h, uint32_t m)     /* what plays into it */
{
    sub_t *u = &sub_v[NPART + 1u];
    uint32_t i;
    int32_t low = song.g[G_RLOW] * 258;
    for (i = 0; i < m; i++) {                           /* down to 22.05 kHz: a one-pole at ~7 kHz, then the pairs' mean */
        int32_t a;
        room.lp += ((clamp(in[2u * i], -165000, 165000) - room.lp) * 5) >> 3;
        a = room.lp;
        room.lp += ((clamp(in[2u * i + 1u], -165000, 165000) - room.lp) * 5) >> 3;
        h[i] = (a + room.lp) >> 1;
    }
    if (low | room.low) {
        if (!room.low)
            sub_reset(u);
        room.low += clamp(low - room.low, -1024, 1024);
        for (i = 0; i < m; i++)
            u->o[i] = h[i];
        sub_run(u, m, 2);
        for (i = 0; i < m; i++)
            h[i] += mulq16(u->o[i], (uint32_t)room.low * 2u);
    }
    room.dirt += clamp(song.g[G_RDIRT] * 160 - room.dirt, -640, 640);
    if (room.dirt)
        for (i = 0; i < m; i++) {                       /* ~55 Hz low cut, 5x into the tanh */
            int32_t x = clamp(h[i], -165000, 165000);
            room.hp += ((x << 8) - room.hp) >> 6;
            h[i] = x + mulq15(softclip((x - (room.hp >> 8)) * 5), room.dirt);
        }
}
/* SPRING (G_RTYPE 2): the tank of a guitar amp: two springs (left, right) at 11.025 kHz, 34 and 42 ms long. 32 all-passes
 * in each (two samples a step) hold its notes back the longer the nearer they are to 2.7 kHz, more every time around: the
 * drip and splash. SIZE: how long
 * it swings (0.5 .. 4 s), DAMP: darker; LOW and DIRT play into it as into the church (MIC does nothing) */
static __attribute__((noinline)) void rev_spring(const int32_t *in, int32_t *l, int32_t *r, uint32_t n)
{
    static int32_t h[CTL / 2u];
    uint32_t i, j, k, q = n >> 2;
    int32_t fb = 21000 + song.g[G_RSIZE] * 80, lk = 30000 - song.g[G_RDAMP] * 160;
    room_amps(in, h, n >> 1);
    for (k = 0; k < 2u; k++) {
        int16_t *c = rev_line + (k ? 512u : 0u);
        int32_t *o = k ? r : l, len = k ? 463 : 375;
        for (i = 0; i < q; i++) {
            int32_t y = c[room.sp.w[k]], x = clamp((h[2u * i] + h[2u * i + 1u]) >> 1, -165000, 165000), d, *s = room.sp.a[k][i & 1u];
            room.sp.hp[k] += ((x << 6) - room.sp.hp[k]) >> 6;   /* (~28 Hz) */
            x = (rev_frz ? y : mulq15(y, fb)) * 8 + (x - (room.sp.hp[k] >> 6)) * 4;     /* (x 8: no hum left by the rounding) */
            y *= 3;
            d = y - room.sp.pl[k];                /* out: what comes back from its end, 4 samples for each */
            for (j = 0; j < 4u; j++)
                o[4u * i + j] = room.sp.pl[k] + ((d * (int32_t)(j + 1u)) >> 2);
            room.sp.pl[k] = y;
            for (j = 0; j < SP_N; j++) {                /* (0.62 + zz) / (1 + 0.62 zz) */
                int32_t v = mulq16(x, 40632) + s[j];
                s[j] = x - mulq16(v, 40632);
                x = v;
            }
            room.sp.lp[k] = rev_frz ? x : room.sp.lp[k] + mulq16(x - room.sp.lp[k], (uint32_t)lk * 2u);   /* (FREEZE: as it is) */
            c[room.sp.w[k]] = (int16_t)clamp((room.sp.lp[k] + (room.sp.lp[k] < 0 ? 7 : 0)) >> 3, -32767, 32767);
            room.sp.w[k] = (uint16_t)(room.sp.w[k] + 1u < (uint32_t)len ? room.sp.w[k] + 1u : 0u);
        }
    }
}
static __attribute__((noinline)) void rev_church(const int32_t *in, int32_t *l, int32_t *r, uint32_t n, int32_t ma, int32_t mb)
{
    static int32_t h[CTL / 2u], el[CTL / 2u], er[CTL / 2u];
    sub_t *u = &sub_v[NPART + 1u];
    uint32_t i, k, m = n >> 1;
    int32_t size = song.g[G_RSIZE], mic = clamp(song.g[G_RMIC], 0, 127), ig = 13000 - size * 15, ng, fg, pk = 0;
    room_amps(in, h, m);
    ig -= mulq15(ig, room.in);
    for (i = 0; i < m; i++) {
        int32_t a = mulq15(clamp(h[i], -165000, 165000), ig), d = a;
        int16_t *c = room.ap;
        for (k = 0; k < 2u; k++) {
            int32_t b = c[room.api[k]], v = a + (b >> 1);
            c[room.api[k]] = (int16_t)clamp(v, -32768, 32767);
            a = b - (v >> 1);
            if (++room.api[k] >= CH_AP[k])
                room.api[k] = 0;
            c += CH_AP[k];
            (k ? er : el)[i] = k ? d + a : d - a;       /* (the first all-pass turns the sound over) */
        }
        h[i] = a;
    }
    rev_core(h, h, u->o, m, CTL_LOG2 - 1u, 32767, 21000 + size * 78, 30000 - song.g[G_RDAMP] * 200, ma, mb);
    for (i = 0; i < m; i++) {
        int32_t a = h[i] < 0 ? -h[i] : h[i], b = u->o[i] < 0 ? -u->o[i] : u->o[i];
        pk = a > pk ? a : pk, pk = b > pk ? b : pk;
    }
    room.in += pk > 20000 ? (32767 - room.in) >> 3 : -(room.in >> 8) - (room.in > 0);   /* (down in ~6 ms, back in ~0.2 s) */
    ng = (127 - mic) * 56, fg = 9830 + mic * 180;       /* near: Q12, to 1.7x; far: Q15, 0.3 .. 1 */
    for (i = 0; i < m; i++) {                           /* and back up, between the samples */
        int32_t a = mulq15(h[i], fg) + ((el[i] * ng) >> 12), b = mulq15(u->o[i], fg) + ((er[i] * ng) >> 12);
        l[2u * i] = (room.pl + a) >> 1, l[2u * i + 1u] = a;
        r[2u * i] = (room.pr + b) >> 1, r[2u * i + 1u] = b;
        room.pl = a, room.pr = b;
    }
}
