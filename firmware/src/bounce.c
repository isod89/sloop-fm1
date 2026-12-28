/* SPDX-License-Identifier: GPL-3.0-only */
/* BOUNCE (SAVE > BOUNCE, SPOOL): the loop as it sounds, echo, room and texture with it, into a user sample slot, to build
 * on: more layers than the FM-1 has tracks. 1 .. 8 bars, mono; it plays once through first, so the echo and the room of
 * its end are there at its start. AS:
 *   BED     GLO > TEXTURE plays it under the mix, in time (fx.c texture_gen): the four tracks are free again
 *   LOOP    a sound for a track (SAMPLE, GRAIN, SLICE: SET / SRC USR1..): an octave down is half as fast
 *   CHOPS   16 equal pieces: a drum kit (KIT USR1..), or SLICE's slices
 * The recording is IMA ADPCM, in the punch-in FX's ring (they wait meanwhile), at 44.1 kHz or a half, a third, a quarter
 * of it, as much as 64 KB hold (3, 6, 9, 12 s); then the transport stops and it is written (editor.c bounce_poll: a flash
 * write silences the audio). Before GLUE, DUST and the master: they are not on it twice. Runs in the audio ISR */
enum { BN_OFF, BN_WAIT, BN_REC, BN_DONE, BN_DROP };      /* DONE, DROP: the main loop's turn */
enum { BA_BED, BA_LOOP, BA_CHOPS };
#define BN_X 64u                                        /* a loop's first samples again after its end: it loops from there */
#define BN_F 512u                                       /* what came before its first one, faded in over its last (a drone,
                                                         * a tail: no seam) */
static struct {
    volatile uint8_t st;
    uint8_t slot, as, bars, dec, cnt, seen, idx, ls_idx;
    int16_t ls_pred;
    int32_t pred;
    uint32_t n, p, len, chop, span;                        /* samples written, to write, in a chop; the last span seen */
    tsvf_t c;
    int32_t z[2];
    int16_t pre[BN_F], head[BN_X];
} bnc;
/* BARS at this tempo: the rate's divisor that fits (0: none), the samples it makes */
static uint32_t bounce_plan(uint32_t bars, uint32_t *n)
{
    uint32_t d;
    for (d = 1; d <= 4u; d++) {
        *n = (uint32_t)FS * 240u * bars / ((uint32_t)song.g[G_BPM] * d);
        if (*n + BN_X <= PUNCH_N * 4u)
            return d;
    }
    return 0;
}
static void bounce_put(int32_t x)
{
    uint8_t *b = (uint8_t *)punch_ring + (bnc.n >> 1);
    int32_t st, vd, d, c = 0;
    if (bnc.as == BA_CHOPS && !(bnc.n % bnc.chop))
        bnc.pred = 0, bnc.idx = 0;                      /* (each piece from rest, as its voice reads it) */
    if (bnc.n == BN_X)
        bnc.ls_pred = (int16_t)bnc.pred, bnc.ls_idx = bnc.idx;
    st = IMA_STEP[bnc.idx], vd = st >> 3;
    d = clamp(x, -32767, 32767) - bnc.pred;
    if (d < 0)
        c = 8, d = -d;
    if (d >= st)
        c |= 4, d -= st, vd += st;
    if (d >= st >> 1)
        c |= 2, d -= st >> 1, vd += st >> 1;
    if (d >= st >> 2)
        c |= 1, vd += st >> 2;
    bnc.pred = clamp(bnc.pred + (c & 8 ? -vd : vd), -32768, 32767);
    bnc.idx = (uint8_t)clamp(bnc.idx + IMA_IDX[c & 7], 0, 88);
    *b = (uint8_t)(bnc.n & 1u ? *b | c << 4 : c);
    bnc.n++;
}
/* a sample at the slot's rate */
static void bounce_in(int32_t x)
{
    uint32_t i = bnc.n, e = bnc.len - BN_X;
    if (bnc.st == BN_WAIT) {
        bnc.pre[bnc.p++ % BN_F] = (int16_t)(x >> 1);
        return;
    }
    if (bnc.as != BA_CHOPS) {
        if (i < BN_X)
            bnc.head[i] = (int16_t)(x >> 1);
        if (i >= e - BN_F)
            x += ((bnc.pre[bnc.p++ % BN_F] * 2 - x) * (int32_t)((i - (e - BN_F)) >> 1)) >> 8;
        if (i == e - 1u) {
            bounce_put(x);
            for (i = 0; i < BN_X - 1u; i++)
                bounce_put(bnc.head[i] * 2);
            x = bnc.head[i] * 2;
        }
    }
    bounce_put(x);
    if (bnc.n >= bnc.len) {
        bnc.st = BN_DONE;
        transport_req = 2;
    }
}
static __attribute__((noinline)) void bounce_feed(const int32_t *l, const int32_t *r, uint32_t n)
{
    uint32_t i, s = clk_beat / (4u * bnc.bars);
    if (bnc.st > BN_REC)
        return;
    if (!song.playing) {
        if (bnc.seen)
            bnc.st = BN_DROP;                           /* STOP */
        return;
    }
    if (bnc.st == BN_WAIT) {                            /* once through, then from its top */
        if (bnc.seen && s && s != bnc.span)
            bnc.st = BN_REC;
        bnc.seen = 1, bnc.span = s;
    }
    for (i = 0; i < n && bnc.st <= BN_REC; i++) {
        int32_t x = clamp((l[i] + r[i]) >> 2, -32767, 32767);
        if (bnc.dec > 1u)
            x = tsvf_lp(&bnc.c, x, &bnc.z[0], &bnc.z[1]);
        if (++bnc.cnt >= bnc.dec) {
            bnc.cnt = 0;
            bounce_in(x);
        }
    }
}
