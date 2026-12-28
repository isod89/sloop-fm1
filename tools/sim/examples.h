/* SPDX-License-Identifier: GPL-3.0-only */
/* Six loops that show what SPOOL adds to SLOOP, written into the firmware's own tracks (tools/sim/sim.c EXAMPLE) */
static void run(double sec)                            /* time passes, unheard */
{
    static int32_t o[CTL * 2];
    static uint32_t c;
    uint32_t q, n = (uint32_t)(sec * FS / CTL);
    for (q = 0; q < n; q++) {
        mix_block(o, CTL);
        if (++c % 22u == 0) { ed_service(); ui_input(); ui_draw(); bounce_poll(); sections_flush(); fm1_ms += 16; }
    }
}

static void snd(uint32_t k, const char *n)
{
    uint32_t i; bank_resolve();
    for (i = 0; i < NBANK; i++) if (!strcmp(BANK[i].name, n)) { set_engine_of(&trk[k], BANK[i].e); apply_preset_to(&trk[k], bank_pi[i]); run(0.02); return; }
    printf("no sound %s\n", n); exit(1);
}
static void nt(uint32_t k, uint32_t st, uint32_t len, const char *notes)       /* "50 57 62" */
{
    uint32_t i; step_t *q = &trk[k].step[st]; char b[64], *p; strcpy(b, notes); q->n = 0;
    for (p = strtok(b, " "); p && q->n < 4; p = strtok(0, " ")) q->note[q->n++] = (uint8_t)atoi(p);
    q->time = ST_NOTE, q->vel = 100;
    for (i = 1; i < len; i++) trk[k].step[st + i] = *q, trk[k].step[st + i].time = ST_TIE;
}
static void dr(uint32_t lane, const char *p)                                    /* x hit, o soft, . none */
{
    uint32_t i, n = (uint32_t)strlen(p), len = (uint32_t)TDRUM->p[P_SLEN];
    for (i = 0; i < len; i++) if (p[i % n] != '.') dstep_set(&TDRUM->dstep[i], lane, p[i % n] == 'x' ? LV_NORM : LV_SOFT, 0);
}
static void clear(uint32_t len) { uint32_t k; for (k = 0; k < NTRK; k++) steps_clear(&trk[k]), trk[k].p[P_SLEN] = (int16_t)len, trk[k].p[P_MUTE] = 0; }
static void insert(uint32_t k, int t, int a, int b, int c, int mix) { int16_t *p = trk[k].p; p[P_ITYPE] = t, p[P_IA] = a, p[P_IB] = b, p[P_IC] = c, p[P_IMIX] = mix; }
static void late(uint32_t l, int32_t v) { fl_late[l / 8u] = (fl_late[l / 8u] & ~(15u << (4u * (l % 8u)))) | ((uint32_t)v & 15u) << (4u * (l % 8u)); }
#define G(x) song.g[G_##x]
#define KIT(n) do { uint32_t z; for (z = 0; z < DRUM_KITS; z++) if (!strcmp(DRUM_KIT_NAMES[z], n)) break; if (z == DRUM_KITS) { printf("no kit %s\n", n); exit(1); } TDRUM->p[P_E0] = (int16_t)z; } while (0)

static void ex_drone(void)
{
    int a = 1;
    G(BPM) = 60; clear(64); KIT("DEEP");
    {
        clear(64);
        snd(0, a ? "HARMONIUM" : "ACCORDION"); snd(1, a ? "HURDYGURDY" : "CELLO BOW"); snd(2, "CELLO BOW");
        nt(0, 0, 32, "50 57"); nt(0, 32, 16, "50 55"); nt(0, 48, 16, "50 57"); nt(1, 0, 64, "38");
        nt(2, 0, 12, "62"); nt(2, 12, 4, "64"); nt(2, 16, 16, "65"); nt(2, 32, 12, "67"); nt(2, 44, 4, "65"); nt(2, 48, 16, "64");
        trk[0].p[P_LEVEL] = 92, trk[1].p[P_LEVEL] = 92, trk[2].p[P_LEVEL] = 88;
        dr(1, "x..............................."); TDRUM->p[P_MUTE] = 0; G(DRREV) = 40;
        if (a) {
            G(RTYPE) = 1, G(RSIZE) = 110, G(RLOW) = 80, G(RDIRT) = 50, G(RMIC) = 90, G(TEMPER) = 1, G(GLUE) = 80, G(WIDTH) = 25;
            for (int k = 0; k < NPART; k++) trk[k].p[P_ROOT] = 2;
            insert(2, 9, 40, 80, 60, 70); trk[2].p[P_REV] = 90; G(DRREV) = 110;
        }
    }
}

static void ex_dub(void)
{
    int a = 1;
    G(BPM) = 82; KIT("ACOUSTIC");
    {
        clear(32);
        snd(0, a ? "DUB BASS" : "ROUND BASS"); snd(1, "REGGAE ORG"); snd(2, "PAN FLUTE");
        nt(0, 0, 3, "50"); nt(0, 4, 2, "50"); nt(0, 7, 3, "57"); nt(0, 12, 2, "53"); nt(0, 14, 2, "55"); nt(0, 16, 3, "55"); nt(0, 20, 2, "55"); nt(0, 23, 3, "62"); nt(0, 28, 4, "57");
        nt(1, 4, 1, "62 65 69"); nt(1, 12, 1, "62 65 69"); nt(1, 20, 1, "62 67 71"); nt(1, 28, 1, "62 67 71");
        nt(2, 2, 4, "81"); nt(2, 8, 6, "77"); nt(2, 18, 3, "79"); nt(2, 22, 8, "74");
        dr(0, "x.......x.x....."); dr(2, "....x.......x..."); dr(4, "x.xxx.x.x.xxx.x."); trk[2].p[P_LEVEL] = 84;
        G(DTIME) = 6; song.sel = 2;                              /* the flute: FX + OCT+ throws it */
        if (a) {
            G(DTAPE) = 80, G(DREV) = 60, G(DCUT) = 1, G(THROW) = 1, G(DFDBK) = 72, G(DMIX) = 100, G(RTYPE) = 2, G(DRDLY) = 50, G(DRREV) = 40;
            drum_noecho = 1u << 0 | 1u << 4; trk[1].p[P_DLY] = 85; trk[1].p[P_REV] = 60; trk[2].p[P_DLY] = 60; trk[0].p[P_DLY] = 0; insert(1, 12, 60, 40, 70, 127);
        }
    }
}

static void ex_feel(void)
{
    int a = 1;
    G(BPM) = 86; KIT("BOOMBAP");
    {
        clear(32);
        snd(0, "UP BASS"); snd(1, a ? "WORN EP" : "RHODES"); snd(2, "VIBES");
        nt(0, 0, 3, "41"); nt(0, 7, 2, "41"); nt(0, 10, 2, "44"); nt(0, 16, 3, "46"); nt(0, 23, 2, "46"); nt(0, 27, 3, "39");
        nt(1, 0, 6, "56 60 63 67"); nt(1, 10, 4, "55 58 62 65"); nt(1, 16, 6, "53 58 61 65"); nt(1, 27, 4, "55 58 61 65");
        nt(2, 6, 2, "75"); nt(2, 14, 2, "72"); nt(2, 22, 3, "70");
        dr(0, "x......x..x....."); dr(2, "....x.......x..."); dr(4, "x.x.x.x.x.x.x.x."); dr(8, "........................o......o"); trk[2].p[P_LEVEL] = 86;
        if (a) {
            late(2, -2), late(0, 2), late(4, 1); fl_sw = SW_MORE << (2 * 0) | SW_OFF << (2 * 4); G(HUMAN) = 34; G(LATE1) = 3, G(LATE2) = 5; TDRUM->p[P_SSWING] = 30;
            insert(3, 11, 50, 50, 50, 64); G(GLUE) = 40; insert(2, 12, 50, 50, 70, 127); G(TXSRC) = 1, G(TXLVL) = 50;
            lock_set(&trk[2], 14, P_APROB, 60); step_fill_set(&trk[2], 22, 3); step_fill_set(TDRUM, 31, 3);
        }
    }
}

static void ex_noise(void)
{
    int a = 1;
    G(BPM) = 132; KIT("ACOUSTIC");
    {
        clear(32);
        snd(0, "PLUCK BASS"); snd(1, "STEEL GTR"); snd(2, a ? "FEEDBACK" : "STEEL GTR");
        for (int i = 0; i < 32; i += 2) { nt(0, i, 2, i < 16 ? "52" : i < 24 ? "48" : "50"); nt(1, i, 2, i < 16 ? "52 59 64 68" : i < 24 ? "48 55 64 67" : "50 57 62 66"); }
        nt(2, 0, 16, "64"); nt(2, 16, 8, "67"); nt(2, 24, 8, "66");
        dr(0, "x.....x.x......."); dr(2, "....x.......x..."); dr(a ? 5 : 4, "x.x.x.x."); if (a) dr(11, "x..............................."); trk[1].p[P_LEVEL] = 92; trk[2].p[P_LEVEL] = 86;
        if (a) {
            insert(1, 4, 90, 88, 84, 127); insert(0, 1, 70, 90, 96, 127); insert(3, 11, 90, 100, 40, 90); G(RTYPE) = 2, G(DRREV) = 40; trk[1].p[P_REV] = 60; G(GLUE) = 100; G(WIDTH) = 30; G(HUMAN) = 14; G(TEMPER) = 2;
        }
    }
}

static void ex_morph(void)
{
    G(BPM) = 74; KIT("LO-FI"); clear(64);
    snd(0, "ONDES"); snd(1, "WORN EP"); snd(2, "SOFT PAD");
    nt(0, 0, 14, "69"); nt(0, 16, 12, "72"); nt(0, 28, 4, "71"); nt(0, 32, 14, "67"); nt(0, 48, 14, "64");
    for (int i = 0; i < 64; i += 4) { static const char *const A[4] = {"57", "64", "60", "69"}, *const B[4] = {"53", "60", "57", "65"}, *const C[4] = {"48", "55", "64", "67"}, *const D[4] = {"52", "59", "56", "64"};
        nt(1, i, 3, (i < 16 ? A : i < 32 ? B : i < 48 ? C : D)[i / 4 % 4]); if (i % 16 == 12) lock_set(&trk[1], i, P_APROB, 70); if (i % 16 == 8) step_fill_set(&trk[1], i, 3); }
    nt(2, 0, 16, "45 52 57"); nt(2, 16, 16, "41 48 57"); nt(2, 32, 16, "48 52 55"); nt(2, 48, 16, "40 47 56");
    dr(0, "x.........x....."); dr(2, "........x......."); dr(4, "..x...x...x...x."); G(TEMPER) = 2;
    trk[0].p[P_LEVEL] = 76; TDRUM->p[P_MUTE] = 0; G(DRLVL) = 60;
    section_store(0);
    /* B: the same, drowned: a MORPH takes four bars to get there */
    trk[1].p[P_REV] = 120, trk[1].p[P_DLY] = 90, trk[1].p[P_TFLT] = -30; trk[2].p[P_LEVEL] = 112, trk[2].p[P_CHOR] = 100, trk[2].p[P_REV] = 100; trk[0].p[P_REV] = 120; insert(2, 9, 30, 90, 70, 110);
    TDRUM->p[P_TFLT] = -36; G(RTYPE) = 1; section_store(1); run(0.1);
    section_load(0); run(0.3); G(RTYPE) = 1; G(DTAPE) = 70, G(DREV) = 50; G(MORPH) = 3;
}

static void ex_bounce(void)
{
    uint32_t i; 
    G(BPM) = 72; clear(64); KIT("DEEP");
    snd(0, "HARMONIUM"); snd(1, "HURDYGURDY"); snd(2, "BOWED MTL");
    nt(0, 0, 64, "50 57 62"); nt(1, 0, 64, "38"); nt(2, 0, 32, "69"); nt(2, 32, 32, "65"); trk[2].p[P_LEVEL] = 84;
    G(RTYPE) = 1, G(RLOW) = 90, G(RDIRT) = 60, G(TEMPER) = 1; for (i = 0; i < NPART; i++) trk[i].p[P_ROOT] = 2;
    G(BSLOT) = 0, G(BBARS) = 1, G(BAS) = 0;
    if (!bounce_go()) exit(1);
    for (i = 0; i < 4000 && bnc.st; i++) run(0.016);
    run(1);
    /* the bed alone, then four new tracks over it */
    clear(32); snd(0, "DUB BASS"); snd(1, "WORN EP"); snd(2, "ONDES"); G(TXLVL) = 100;
    nt(0, 0, 6, "50"); nt(0, 10, 4, "50"); nt(0, 16, 6, "53"); nt(0, 26, 4, "48"); nt(1, 4, 4, "65 69 72"); nt(1, 12, 3, "64 67 72"); nt(1, 20, 4, "65 69 74"); nt(2, 0, 14, "81"); nt(2, 16, 14, "77");
    dr(0, "x.....x...x....."); dr(2, "....x.......x..."); dr(4, "x.x.x.x."); trk[2].p[P_LEVEL] = 78;
}

static void (*const EXAMPLES[])(void) = {ex_drone, ex_dub, ex_feel, ex_noise, ex_morph, ex_bounce};
#define NEXAMPLE (sizeof EXAMPLES / sizeof EXAMPLES[0])
