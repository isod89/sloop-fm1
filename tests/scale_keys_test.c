/* SPDX-License-Identifier: GPL-3.0-only */
/* SEQ > SCALE KEYS: in the SEQ layer the black keys the layer leaves unused play the track's scale, and with the
 * setting off every key is routed exactly as before. Build with the same generated headers and flags as scale_test.c. */
#include <assert.h>
#define main hostsim_main
#include "hostsim.c"
#undef main

static const uint8_t FREE_KEYS[SK_KEYS] = {10, 13, 15, 17, 20, 22, 25};
static const uint8_t PAGE_KEYS[4] = {1, 3, 5, 8};

static void setup(uint32_t scale, int root, int octave)
{
    track_t *t = &trk[0];
    memset(trk, 0, sizeof trk);
    memset(&song, 0, sizeof song);
    host_tracks_init();
    kb_prev = 0;
    usb.config = 1;
    mo_w = mo_r = 0;
    t->p[P_QUANT] = 0;
    t->p[P_SCALE] = (int16_t)scale;
    t->p[P_ROOT] = (int16_t)root;
    song.octave = (int8_t)octave;
    song.sel = 0;
    ly_bit[LY_STEP] = 1u << 11;                                    /* (the buttons: any bits) */
    fm1_in.buttons = ly_bit[LY_STEP];
    fm1_in.notes = 0;
    seq_scale_keys = 0;
}

/* press key k alone and let it go; what it did */
struct press { uint32_t ui_events, midi_events, note; };
static struct press press_key(uint32_t k)
{
    struct press p;
    uint32_t ui0, mo0 = mo_w;
    lk_r = lk_w;                                                   /* (the UI task would have read the queue) */
    ui0 = lk_w;
    fm1_in.notes = 1u << k;
    keyboard_block();
    p.ui_events = lk_w - ui0;
    p.midi_events = mo_w - mo0;
    p.note = p.midi_events ? (midi_out_q[mo_w - 1u] >> 16) & 127u : 255u;
    fm1_in.notes = 0;
    keyboard_block();
    return p;
}

static void off_is_unchanged(void)
{
    uint32_t k;
    setup(1, 0, 0);
    for (k = 0; k < 27u; k++) {
        struct press p = press_key(k);
        if (p.ui_events != 1 || p.midi_events != 0)
            fprintf(stderr, "key %u: ui %u midi %u\n", (unsigned)k, (unsigned)p.ui_events, (unsigned)p.midi_events);
        assert(p.ui_events == 1 && p.midi_events == 0);        /* every key still goes to the SEQ layer, silently */
    }
    puts("scale keys: off, all 27 keys go to the SEQ layer and play nothing, as before");
}

static void major_on(void)
{
    static const uint8_t C_MAJOR[7] = {60, 62, 64, 65, 67, 69, 71};
    uint32_t i, k;
    setup(1, 0, 0);
    seq_scale_keys = 1;
    for (i = 0; i < SK_KEYS; i++) {
        struct press p = press_key(FREE_KEYS[i]);
        assert(p.ui_events == 0 && p.note == C_MAJOR[i]);
        assert(pen_n == 1 && pen_note[0] == C_MAJOR[i] && last_note == C_MAJOR[i]);   /* the next step is set with it */
    }
    for (i = 0; i < 4u; i++) {                                    /* the page keys are untouched */
        struct press p = press_key(PAGE_KEYS[i]);
        assert(p.ui_events == 1 && p.midi_events == 0);
    }
    for (k = 0; k < 27u; k++) {                                   /* so is every other key */
        struct press p;
        uint32_t free_key = 0;
        for (i = 0; i < SK_KEYS; i++)
            free_key |= k == FREE_KEYS[i];
        if (free_key)
            continue;
        p = press_key(k);
        assert(p.ui_events == 1 && p.midi_events == 0);
    }
    puts("scale keys: C major on the 7 free black keys; page keys and every other key unchanged");
}

static void release_and_octave(void)
{
    uint32_t before;
    setup(1, 2, 1);                                                /* D major, octave +1 */
    seq_scale_keys = 1;
    fm1_in.notes = 1u << FREE_KEYS[0];
    keyboard_block();
    assert(mo_w == 1 && ((midi_out_q[0] >> 16) & 127u) == 74u && ((midi_out_q[0] >> 8) & 255u) == 0x90u);
    before = mo_w;
    fm1_in.notes = 0;
    keyboard_block();
    assert(mo_w == before + 1 && ((midi_out_q[before] >> 8) & 255u) == 0x80u);   /* the note ends with its key */
    puts("scale keys: root, octave and note-off");
}

static void shorter_and_longer_scales(void)
{
    static const uint8_t DIM_HW[7] = {60, 61, 63, 64, 66, 67, 69};
    uint32_t i;
    setup(5, 0, 0);                                                /* PEN: 5 notes on 7 keys, one spare each side */
    seq_scale_keys = 1;
    for (i = 0; i < SK_KEYS; i++) {
        struct press p = press_key(FREE_KEYS[i]);
        if (i == 0 || i == 6)
            assert(p.ui_events == 1 && p.midi_events == 0);        /* a spare key behaves as with the setting off */
        else
            assert(p.ui_events == 0 && p.midi_events == 1);
    }
    setup(14, 0, 0);                                               /* DIMHW: 8 notes, the first seven */
    seq_scale_keys = 1;
    for (i = 0; i < SK_KEYS; i++) {
        struct press p = press_key(FREE_KEYS[i]);
        assert(p.ui_events == 0 && p.note == DIM_HW[i]);
    }
    puts("scale keys: a 5-note scale sits centred, an 8-note scale gives its first seven");
}

static void guarded_cases(void)
{
    uint32_t k;
    setup(1, 0, 0);
    seq_scale_keys = 1;
    song.rec = 1;                                                  /* a track records or is armed: as before */
    for (k = 0; k < SK_KEYS; k++) {
        struct press p = press_key(FREE_KEYS[k]);
        assert(p.ui_events == 1 && p.midi_events == 0);
    }
    song.rec = 0;
    song.sel = TRK_DRUM;                                           /* the drum track keeps its own black keys */
    for (k = 0; k < SK_KEYS; k++) {
        struct press p = press_key(FREE_KEYS[k]);
        assert(p.ui_events == 1);
    }
    song.sel = 0;
    fm1_in.buttons = 0;                                            /* outside the SEQ layer the keys play as ever */
    assert(press_key(FREE_KEYS[0]).ui_events == 0);
    puts("scale keys: not while recording, not on the drum track, not outside the SEQ layer");
}

int main(void)
{
    host_tracks_init();
    off_is_unchanged();
    major_on();
    release_and_octave();
    shorter_and_longer_scales();
    guarded_cases();
    return 0;
}
