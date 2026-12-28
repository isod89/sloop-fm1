/* SPDX-License-Identifier: GPL-3.0-only */
/* SPOOL: FEEL. When every drum sound and note really starts, measured block by block on the whole firmware
 * (editor_host.c): LATE and SWING of one sound, a part's LATE, HUMAN, ratchets and nudges under them, nothing lost or
 * played twice; a step's CHANCE and 2ND TIME; the project and its sections keep them, an older project has none. */
#include "editor_host.c"

static int fails;
static void check(int ok, const char *what)
{
    printf("feel: %-92s %s\n", what, ok ? "ok" : "FAIL");
    fails += !ok;
}
#define MAXH 4000
static struct { uint32_t at; uint8_t lane; } hit[MAXH];      /* every drum hit: its block since PLAY */
static uint32_t nhit, on_at[MAXH], non;                      /* every new note of part 1 */
static void play(uint32_t bars)
{
    static int32_t o[CTL * 2];
    uint32_t b, n = bars * 4u * 60u * FS / (uint32_t)song.g[G_BPM] / CTL, l;
    uint32_t age = 0;
    nhit = non = 0;
    transport_req = 2;
    for (b = 0; b < 40u; b++)
        mix_block(o, CTL);
    drums.hits = 0;
    transport_req = 1;
    for (b = 0; b < n; b++) {
        uint32_t i, mx = age;
        mix_block(o, CTL);
        for (l = 0; l < DRUM_LANES; l++)
            if ((drums.hits >> l) & 1u && nhit < MAXH)
                hit[nhit].at = b, hit[nhit++].lane = (uint8_t)l;
        drums.hits = 0;
        for (i = 0; i < NVOICE; i++)
            if (trk[0].v[i].active && trk[0].v[i].age > mx)
                mx = trk[0].v[i].age;
        if (mx != age && non < MAXH)
            on_at[non++] = b;
        age = mx;
    }
    transport_req = 2;
    for (b = 0; b < 40u; b++)
        mix_block(o, CTL);
}
static double ms(uint32_t blocks) { return blocks * 1000.0 * CTL / FS; }
static double lane_ms(uint32_t l, uint32_t k)                 /* when lane l hits for the k-th time */
{
    uint32_t i;
    for (i = 0; i < nhit; i++)
        if (hit[i].lane == l && !k--)
            return ms(hit[i].at);
    return -1;
}
static uint32_t lane_n(uint32_t l) { uint32_t i, n = 0; for (i = 0; i < nhit; i++) n += hit[i].lane == l; return n; }
static int near_ms(double a, double b) { double d = a - b; return (d < 0 ? -d : d) < 1.5; }     /* (a block is 0.73 ms) */
static void late_set(uint32_t l, int32_t v) { fl_late[l / 8u] = (fl_late[l / 8u] & ~(15u << (4u * (l % 8u)))) | ((uint32_t)v & 15u) << (4u * (l % 8u)); }
static void sw_set(uint32_t l, uint32_t v) { fl_sw = (fl_sw & ~(3u << (2u * l))) | v << (2u * l); }
static void feel_zero(void)
{
    fl_late[0] = fl_late[1] = fl_sw = 0;
    song.g[G_HUMAN] = song.g[G_LATE1] = song.g[G_LATE2] = song.g[G_LATE3] = 0;
    TDRUM->p[P_SSWING] = 0;
}

int main(void)
{
    uint32_t i, k;
    int ok;
    harness_init();
    song.g[G_BPM] = 90;                                       /* a 1/16: 166.7 ms; 1/128 beat: 5.2 ms */
    for (i = 0; i < NTRK; i++)
        steps_clear(&trk[i]), trk[i].p[P_SLEN] = 16;
    for (i = 0; i < 16u; i++) {                               /* kick 1 + 9, snare 5 + 13, hats on every step */
        dstep_set(&TDRUM->dstep[i], 2, LV_NORM, 0);
        if (i % 8u == 0u) dstep_set(&TDRUM->dstep[i], 0, LV_NORM, 0);
        if (i % 8u == 4u) dstep_set(&TDRUM->dstep[i], 1, LV_NORM, 0);
    }
    for (i = 0; i < 16u; i += 4u)
        trk[0].step[i].n = 1, trk[0].step[i].note[0] = 48, trk[0].step[i].time = ST_NOTE, trk[0].step[i].vel = 100;
    trk[0].p[P_AMODE] = 0;
    feel_zero();
    play(4);
    ok = lane_n(2) == 64u && lane_n(0) == 8u && lane_n(1) == 8u && non == 16u;
    for (i = 0; i < 64u; i++)
        ok &= near_ms(lane_ms(2, i), i * 166.667);
    check(ok, "FEEL at 0: every hit on the grid, 64 hats, 8 kicks, 8 snares, 16 notes in four bars");

    late_set(1, -4), late_set(0, 5);
    play(4);
    ok = lane_n(2) == 64u && lane_n(0) == 8u && lane_n(1) == 8u;
    for (i = 0; i < 64u; i++)
        ok &= near_ms(lane_ms(2, i), i * 166.667);
    for (i = 0; i < 8u; i++)
        ok &= near_ms(lane_ms(1, i), (4 + 8 * i) * 166.667 - 20.8) && near_ms(lane_ms(0, i), 8 * i * 166.667 + 26.0);
    printf("feel:   snare %.1f ms early, kick %.1f ms late\n", 4 * 166.667 - lane_ms(1, 0), lane_ms(0, 1) - 8 * 166.667);
    check(ok, "LATE: the snare 21 ms early, the kick 26 ms late, the hats still on the grid, nothing lost or twice");

    late_set(2, -8);
    play(2);
    check(lane_ms(2, 0) < 1.5 && near_ms(lane_ms(2, 1), 166.667 - 41.7) && lane_n(2) == 33u,
          "an early sound on step 1: with PLAY the first time, then early (into the bar before)");

    feel_zero();
    TDRUM->p[P_SSWING] = 60;                                  /* the odd steps 60 / 200 of a step late: 50 ms */
    play(2);
    ok = near_ms(lane_ms(2, 1), 166.667 + 50) && near_ms(lane_ms(2, 2), 333.333);
    sw_set(2, SW_OFF);
    play(2);
    ok &= lane_n(2) == 32u;
    for (i = 0; i < 32u; i++)
        ok &= near_ms(lane_ms(2, i), i * 166.667);
    sw_set(2, SW_HALF);
    play(1);
    ok &= near_ms(lane_ms(2, 1), 166.667 + 25);
    sw_set(2, SW_MORE);
    play(1);
    ok &= near_ms(lane_ms(2, 1), 166.667 + 75) && near_ms(lane_ms(2, 2), 333.333);
    check(ok, "SWING of one sound: as the track, OFF (straight over a swung beat), HALF, MORE");

    feel_zero();
    late_set(2, 6);
    dstep_set(&TDRUM->dstep[3], 2, LV_NORM, 2);               /* x3 on step 4 */
    TDRUM->micro[5] = -20;
    play(1);
    ok = lane_n(2) == 18u && near_ms(lane_ms(2, 3), 3 * 166.667 + 31.25) && near_ms(lane_ms(2, 4), 3 * 166.667 + 31.25 + 55.55) &&
         near_ms(lane_ms(2, 7), 5 * 166.667 - 52.1 + 31.25);
    dstep_set(&TDRUM->dstep[3], 2, LV_NORM, 0);
    TDRUM->micro[5] = 0;
    check(ok, "a ratchet and a nudge under LATE: the ratchet's hits from the late one, the nudge added");

    feel_zero();
    for (k = 0, ok = 1; k < 4u; k++) {                        /* everything at its end, at every speed and division */
        static const uint8_t DV[4] = {2, 3, 5, 1};
        TDRUM->p[P_SDIV] = DV[k];
        song.g[G_BPM] = (int16_t)(60 + 60 * k);
        fl_late[0] = 0x87878787u, fl_late[1] = 0x78787878u, fl_sw = 0xE4E4E4E4u;
        TDRUM->p[P_SSWING] = 100;
        song.g[G_HUMAN] = 127;
        for (i = 0; i < 16u; i++)
            TDRUM->micro[i] = (int8_t)(i & 1u ? MICRO_MIN : MICRO_MAX);
        {   /* (counted by the voices started: two hits of a sound may fall in one block here) */
            uint32_t a0 = drums.age, steps = 16u * 4u * DIV_DEN[DV[k]] / 4u, n, all = steps + steps / 4u;
            play(4);
            n = drums.age - a0;
            ok &= n + 3u >= all && n <= all + 3u;
            if (!ok)
                printf("feel:   div %u: %u hits of %u\n", DV[k], n, all);
        }
        memset(TDRUM->micro, 0, sizeof TDRUM->micro);
    }
    TDRUM->p[P_SDIV] = 2;
    song.g[G_BPM] = 90;
    check(ok, "every value at its end at once, 60 .. 240 BPM, 1/16 1/32 1/16T 1/8: every hit once");

    feel_zero();
    song.g[G_LATE1] = 6;
    play(4);
    ok = non == 16u;
    for (i = 0; i < non; i++)
        ok &= near_ms(ms(on_at[i]), i * 4 * 166.667 + 31.25);
    song.g[G_LATE1] = -3;
    play(4);
    ok &= near_ms(ms(on_at[1]), 4 * 166.667 - 15.6) && lane_n(2) == 64u && near_ms(lane_ms(2, 5), 5 * 166.667);
    check(ok, "GLO > FEEL: LATE1 moves part 1 only, late or early");

    feel_zero();
    song.g[G_HUMAN] = 127;
    {
        double worst = 0, sum = 0, bar = 0;
        play(8);
        for (i = 0; i < lane_n(2); i++) {
            double d = lane_ms(2, i) - i * 166.667;
            worst = (d < 0 ? -d : d) > worst ? (d < 0 ? -d : d) : worst;
            sum += d < 0 ? -d : d;
            if (i >= 16u && i < 32u)
                bar += (lane_ms(2, i) - i * 166.667) - (lane_ms(2, i - 16u) - (i - 16.0) * 166.667) > 1.5;
        }
        printf("feel:   HUMAN 100 %%: up to %.1f ms, %.1f ms on average\n", worst, sum / lane_n(2));
        check(lane_n(2) == 128u && worst > 6 && worst < 14 && sum / lane_n(2) > 3 && bar >= 3,
              "HUMAN: up to 12 ms either way at 90 BPM, no two bars alike, every hit there");
    }

    feel_zero();
    step_fill_set(TDRUM, 0, FC_2ND);
    play(4);
    ok = lane_n(0) == 4u + 2u && lane_ms(0, 0) > 8 * 166 && near_ms(lane_ms(0, 1), 16 * 166.667);
    step_fill_set(TDRUM, 0, FC_NORM);
    check(ok, "2ND TIME: silent the first time round, there the second");
    step_chance_set(TDRUM, 0, 63);
    step_chance_set(&trk[0], 4, 0);
    play(60);
    printf("feel:   CHANCE 50 %%: step 1 played %u of 60 times\n", lane_n(0) - 60u);
    ok = lane_n(0) - 60u > 18u && lane_n(0) - 60u < 42u && non == 180u && lane_n(1) == 120u;
    step_chance_set(TDRUM, 0, 127);
    step_chance_set(&trk[0], 4, 127);
    play(2);
    ok &= lane_n(0) == 4u && non == 8u && lock_find(TDRUM, 0, P_APROB, 0) < 0 && TDRUM->p[P_APROB] == 127;
    check(ok, "CHANCE: 50 % about half the time, 0 % never, 100 % always (and no lock left behind)");

    {   /* kept: a project, a section; one of an older SLOOP */
        static project_t p, q;
        uint32_t a, b, c;
        fl_late[0] = 0x12F48070u, fl_late[1] = 0x9ABCDEF0u, fl_sw = 0xC0E4B21Bu;
        song.g[G_LATE1] = -8, song.g[G_LATE2] = 7, song.g[G_LATE3] = -1, song.g[G_HUMAN] = 99;
        step_fill_set(&trk[0], 7, FC_2ND);
        a = fl_late[0], b = fl_late[1], c = fl_sw;
        proj_capture(&p);
        for (k = 0, ok = 1; k < 2u; k++) {
            feel_zero();
            step_fill_set(&trk[0], 7, FC_NORM);
            proj_apply(&p, (int)k);
            ok &= fl_late[0] == a && fl_late[1] == b && fl_sw == c && song.g[G_LATE1] == -8 && song.g[G_LATE2] == 7 &&
                  song.g[G_LATE3] == -1 && song.g[G_HUMAN] == 99 && step_fill(&trk[0], 7) == FC_2ND;
            for (i = 0; i < 8u; i++)
                ok &= TDRUM->p[FEEL_AT[i]] == TP[FEEL_AT[i]].def;
        }
        check(ok, "a project and a song section keep the feel; the drum track's own values stay as they come");
        q = p;
        for (i = 0; i < 8u; i++)
            q.t[TRK_DRUM].p[FEEL_AT[i]] = TP[FEEL_AT[i]].def;
        proj_apply(&q, 1);
        check(!feel_on() && !song.g[G_LATE1] && !song.g[G_LATE2] && !song.g[G_LATE3], "a project saved by SLOOP 2.8.5: on the grid");
    }
    printf("feel: %s\n", fails ? "FAILED" : "all ok");
    return fails != 0;
}
