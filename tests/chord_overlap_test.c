/* Two keys that share notes (#268, #300): in chord mode, the first chord let go after the second is played must not
 * end the notes they have in common. Played on the keys (fm1_in.notes, keyboard_block), C major, TRIAD:
 * A3 = A C E, C4 = C E G.
 *   live       C and E go on until the second key is up, whichever key is let go first; nothing hangs
 *   CHORD+     a modifier that takes a note from one chord leaves it to the other
 *   recorded   the common notes last as long as they were held (at a tempo, and in a free take)
 *   MONO       a take plays back what sounded: a note lasts until its own chord is let go
 *   MIDI OUT   every note-on has its note-off
 *   ARP, HOLD  the arp and KBD HOLD keep them, and their key counts come back to 0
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

#define KEY(note) (1u << ((note) - 53u))    /* the FM-1's keys: F3 (53) .. G5 */
static int fails;
static uint32_t SB;                         /* blocks a step (1/16 at 120 BPM) */
static void check(int ok, const char *what) { printf("chord: %-72s %s\n", what, ok ? "ok" : "FAIL"); fails += !ok; }
static void run(uint32_t n) { int32_t out[CTL * 2]; while (n--) mix_block(out, CTL); }
static void keys(uint32_t mask, uint32_t blocks) { fm1_in.notes = mask; run(blocks); }
static int on(const track_t *t, uint32_t note)          /* a voice of it gated */
{
    uint32_t i;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].gate && t->v[i].note == note) return 1;
    return 0;
}
static uint32_t gated(const track_t *t)
{
    uint32_t i, n = 0;
    for (i = 0; i < NVOICE; i++) n += t->v[i].active && t->v[i].gate;
    return n;
}
static track_t *reset(int voice)
{
    track_t *t = &trk[1];
    uint32_t i;
    fm1_in.notes = fm1_in.buttons = 0;
    song.playing = 0;
    song.rec = 0;
    if (kb_prev) run(4);                                /* (the keys up, before the tracks are new) */
    host_tracks_init();
    for (i = 0; i < NTRK; i++) { steps_clear(&trk[i]); trk_all_off(&trk[i]); }
    song.g[G_BPM] = 120;
    host_preset(t, 1, 0);
    t->p[P_VOICE] = (int16_t)voice;
    t->p[P_CHORD] = 1;                                  /* TRIAD, C MAJ */
    t->p[P_SCALE] = 1;
    t->p[P_ROOT] = 0;
    t->p[P_SLEN] = 16;
    song.sel = 1;
    song.octave = 0;
    SB = div_samples(2) / CTL;
    run(4);
    return t;
}

static void live(void)
{
    track_t *t = reset(V_POLY);
    keys(KEY(57), 40);
    check(on(t, 57) && on(t, 60) && on(t, 64), "A3 plays A C E");
    keys(KEY(57) | KEY(60), 40);
    keys(KEY(60), 40);
    check(on(t, 60) && on(t, 64) && on(t, 67) && !on(t, 57), "A3 let go under C4: C E G go on, A ends");
    keys(0, 40);
    check(!gated(t), "C4 let go: nothing left on");
    keys(KEY(57), 40);
    keys(KEY(57) | KEY(60), 40);
    keys(KEY(57), 40);
    check(on(t, 57) && on(t, 60) && on(t, 64) && !on(t, 67), "C4 let go first: A C E go on, G ends");
    keys(0, 40);
    check(!gated(t), "A3 let go: nothing left on");
    t = reset(V_POLY);
    keys(KEY(57) | KEY(60), 40);
    keys(KEY(57) | KEY(60) | KEY(66), 40);              /* F#: A C# E and C D# G */
    check(on(t, 57) && on(t, 61) && on(t, 64) && on(t, 60) && on(t, 63) && on(t, 67),
          "CHORD+ F#: a note one chord loses stays while the other has it");
    keys(KEY(57) | KEY(60), 40);
    keys(KEY(60), 40);
    check(on(t, 60) && on(t, 64) && on(t, 67) && gated(t) == 3u, "CHORD+ let go, then A3: C E G only");
    keys(0, 40);
    check(!gated(t), "CHORD+: nothing left on");
}

/* A3 from step 0 to 8, C4 from just before to step 15: how long each note plays back (in steps) */
static void taken(int free_take, const char *what)
{
    track_t *t = reset(V_POLY);
    uint32_t k, c = 0, e = 0, a = 0, g = 0;
    char b[160];
    rec_tempo = 0;
    rec_count = 0;
    if (free_take) {
        rec_wait = 1;
        run(1);
    } else {
        song.rec = 2u;
        rec_wait = 0;
        transport_req = 1;
        run(1);
    }
    keys(KEY(57), 8u * SB - SB / 8u);
    keys(KEY(57) | KEY(60), SB / 4u);
    keys(KEY(60), 7u * SB - SB / 8u);
    keys(0, 1u * SB);
    if (free_take)
        ft_close();
    song.rec = 0;
    for (k = 0; k < 32u * SB && t->seq_idx != 0; k++) run(1);
    check(song.playing && t->seq_idx == 0, "the take plays back");
    for (k = 0; k < 16u * SB; k++) {
        run(1);
        a += (uint32_t)on(t, 57);
        c += (uint32_t)on(t, 60);
        e += (uint32_t)on(t, 64);
        g += (uint32_t)on(t, 67);
    }
    snprintf(b, sizeof b, "%s: C and E last 15 steps (%.1f, %.1f)", what, (double)c / SB, (double)e / SB);
    check(c >= 14u * SB && e >= 14u * SB && c <= 16u * SB - SB / 2u && e <= 16u * SB - SB / 2u, b);
    snprintf(b, sizeof b, "%s: A 8 steps, G 7 (%.1f, %.1f)", what, (double)a / SB, (double)g / SB);
    check(a >= 7u * SB && a <= 9u * SB + 2u && g >= 6u * SB && g <= 8u * SB, b);
    transport_req = 2;
    run(2);
}

/* MONO: A3 from step 0 to 12, C4 over it from 4 to 8: the take holds no G after step 8 */
static void mono_taken(int free_take, const char *what)
{
    track_t *t = reset(V_MONO);
    uint32_t k, late = 0, g = 0;
    char b[160];
    rec_tempo = 0;
    rec_count = 0;
    if (free_take) {
        rec_wait = 1;
        run(1);
    } else {
        song.rec = 2u;
        rec_wait = 0;
        transport_req = 1;
        run(1);
    }
    keys(KEY(57), 4u * SB);
    keys(KEY(57) | KEY(60), 4u * SB);
    keys(KEY(57), 4u * SB);
    keys(0, 4u * SB - 2u);
    if (free_take)
        ft_close();
    else
        run(2);
    song.rec = 0;
    for (k = 0; k < 32u * SB && t->seq_idx != 0; k++) run(1);
    for (k = 0; k < 16u * SB; k++) {
        run(1);
        g += (uint32_t)on(t, 67);
        late += k >= 9u * SB && on(t, 67);
    }
    snprintf(b, sizeof b, "MONO, %s: G ends with C4 (%.1f steps, %u blocks late)", what, (double)g / SB, late);
    check(g >= 3u * SB && !late, b);
    transport_req = 2;
    run(2);
}

/* MIDI OUT: the notes on, less the notes off, of each note since the last call: 0 everywhere = nothing hangs */
static int midi_level(uint32_t *ons)
{
    int lv[128] = {0}, i, bad = 0;
    for (*ons = 0; mo_r != mo_w; mo_r++) {
        uint32_t p = midi_out_q[mo_r % MQ], st = (p >> 8) & 0xF0u, n = (p >> 16) & 127u;
        if (st == 0x90u) { lv[n]++; (*ons)++; }
        else if (st == 0x80u) lv[n]--;
    }
    for (i = 0; i < 128; i++) bad += lv[i] != 0;
    return bad;
}
static void midi(void)
{
    uint32_t ons;
    track_t *t = reset(V_POLY);
    usb.config = 1;                                     /* (a computer there: the notes go out) */
    midi_level(&ons);
    keys(KEY(57), 10); keys(KEY(57) | KEY(60), 10); keys(KEY(60), 10); keys(0, 10);
    check(!midi_level(&ons) && ons == 6u, "MIDI OUT: two chords: 6 notes on, each with its note off");
    keys(KEY(57) | KEY(60), 10); keys(KEY(57) | KEY(60) | KEY(66), 10); keys(KEY(57) | KEY(60), 10); keys(KEY(57), 10); keys(0, 10);
    check(!midi_level(&ons) && ons >= 6u, "MIDI OUT: CHORD+ over two chords: each note on has its note off");
    t->p[P_AHOLD] = 1;
    run(4);
    keys(KEY(57), 10); keys(KEY(57) | KEY(60), 10); keys(KEY(60), 10); keys(0, 10);
    t->p[P_AHOLD] = 0;
    run(8);
    check(!midi_level(&ons) && ons == 6u, "MIDI OUT: KBD HOLD, then off: each note on has its note off");
}

static void counted(void)
{
    track_t *t = reset(V_POLY);
    t->p[P_AMODE] = 1;
    run(4);
    keys(KEY(57), 40);
    keys(KEY(57) | KEY(60), 40);
    keys(KEY(60), 40);
    check(t->nheld == 3u && t->arp_phys == 3u, "ARP: A3 let go under C4: the arp keeps C E G");
    {   /* the notes kept are C4's: they follow the scale from it (C MAJ -> C MIN: C Eb G) */
        uint32_t list[16 * 4 + 8], n = 0, i, set = 0;
        t->p[P_SCALE] = 2;
        arp_list(t, list, &n);
        for (i = 0; i < n; i++) set |= list[i] == 60u ? 1u : list[i] == 67u ? 2u : 4u;
        check(n == 3u && (set & 3u) == 3u, "ARP: the scale changed: the notes kept follow C4, not A3");
        t->p[P_SCALE] = 1;
    }
    keys(0, 40);
    check(!t->nheld && !t->arp_phys, "ARP: all let go: no note, no key counted");
    t = reset(V_POLY);
    t->p[P_AHOLD] = 1;
    run(4);
    keys(KEY(57), 40);
    keys(KEY(57) | KEY(60), 40);
    keys(KEY(60), 40);
    keys(0, 40);
    check(on(t, 57) && on(t, 60) && on(t, 64) && on(t, 67) && !kh_phys[1], "KBD HOLD: both chords go on, no key counted");
    keys(KEY(62), 40);
    check(on(t, 62) && on(t, 65) && on(t, 69) && gated(t) == 3u, "KBD HOLD: the next chord replaces them");
    keys(0, 40);
    t->p[P_AHOLD] = 0;
    run(8);
    check(!gated(t), "KBD HOLD off: nothing left on");
    t = reset(V_MONO);
    keys(KEY(57), 40);
    keys(KEY(57) | KEY(60), 40);
    keys(KEY(60), 40);
    check(gated(t) == 1u && !on(t, 57), "MONO: A3 let go under C4: one note of C4");
    keys(0, 40);
    check(!gated(t), "MONO: nothing left on");
}

int main(void)
{
    setvbuf(stdout, 0, _IONBF, 0);
    live();
    taken(0, "recorded");
    taken(1, "free take");
    mono_taken(0, "recorded");
    mono_taken(1, "free take");
    midi();
    counted();
    printf("chord: %d failed\n", fails);
    return fails;
}
