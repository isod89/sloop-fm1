/* SPDX-License-Identifier: GPL-3.0-only */
/* OMNI keyboard mode: a chord harp on top of the groovebox. Included by seq.c.
 * Chord button layout and strum plate voicing follow FoMni (charlesvestal/fm1-fomni, GPL-3.0-only).
 *
 * A synth track whose CHORD setting (SEL) is OMNI>1, OMNI>2 or OMNI>3 turns the keyboard into:
 *   black keys   11 chord buttons, played with THAT track's sound (hold ENV: minor, LFO: 7th, both: m7);
 *   white keys   16 strings of the last chord, played with the sound of the track named after ">".
 * Both go through the normal note input, so arp, KBD HOLD, STRUM, MIDI out and recording work. */
#define OMNI_FIRST 6                     /* P_CHORD: 0..5 SLOOP's chord types, 6..8 OMNI with the harp on track 1..3 */
#define OMNI_NPAD 11u

enum { OM_MAJ, OM_MIN, OM_7, OM_M7 };
static const uint8_t OMNI_PAD_ROOT[OMNI_NPAD] = {5, 0, 7, 2, 9, 4, 7, 4, 2, 10, 9};     /* F C G Dm Am Em G7 E7 D7 Bb A7 */
static const uint8_t OMNI_PAD_TYPE[OMNI_NPAD] = {OM_MAJ, OM_MAJ, OM_MAJ, OM_MIN, OM_MIN, OM_MIN,
                                                 OM_7, OM_7, OM_7, OM_MAJ, OM_7};
static volatile uint8_t omni_root, omni_type;     /* the chord the strings play; C major at power-on */
static uint32_t omni_mod_bit[2];                  /* ENV (minor), LFO (7th): the UI sets them (ui_layers.c) */
static uint8_t omni_chord_key;                    /* the key + 1 whose chord is sounding, 0 = none */
static volatile uint8_t omni_msg;                 /* a chord button was pressed: the UI names the chord */

static int omni_on(const track_t *t) { return !is_drum(t) && t->p[P_CHORD] >= OMNI_FIRST; }
static track_t *omni_harp(const track_t *t) { return &trk[(uint32_t)(t->p[P_CHORD] - OMNI_FIRST) % NPART]; }

/* is a note played on track t to be recorded? its own REC arm, or it is the harp of an armed OMNI track */
static int rec_armed(const track_t *t)
{
    uint32_t i = (uint32_t)(t - trk), c;
    if ((song.rec >> i) & 1u)
        return 1;
    for (c = 0; c < NPART; c++)
        if (((song.rec >> c) & 1u) && omni_on(&trk[c]) && omni_harp(&trk[c]) == t)
            return 1;
    return 0;
}

/* black key k -> its chord button 0..10, -1 = a white key */
static int32_t omni_pad_of_key(uint32_t k)
{
    static const uint8_t K[OMNI_NPAD] = {1, 3, 5, 8, 10, 13, 15, 17, 20, 22, 25};
    uint32_t i;
    for (i = 0; i < OMNI_NPAD; i++)
        if (K[i] == k)
            return (int32_t)i;
    return -1;
}

/* the lowest note >= lo with pitch class pc */
static int32_t omni_fold(int32_t pc, int32_t lo) { return lo + (((pc - lo) % 12) + 12) % 12; }

/* a chord button's type with the modifiers held */
static uint32_t omni_pad_type(uint32_t pad, uint32_t buttons)
{
    uint32_t mn = (buttons & omni_mod_bit[0]) != 0u, sv = (buttons & omni_mod_bit[1]) != 0u;
    return mn && sv ? OM_M7 : mn ? OM_MIN : sv ? OM_7 : OMNI_PAD_TYPE[pad % OMNI_NPAD];
}

/* the chord voice in F#3..F4: a triad gets its root as a bass note, a 7th chord its four tones -> 4 notes */
static uint32_t omni_chord_notes(uint32_t root, uint32_t type, int32_t trans, uint8_t *c)
{
    static const int8_t TONES[4][4] = {{0, 4, 7, -1}, {0, 3, 7, -1}, {0, 4, 7, 10}, {0, 3, 7, 10}};
    const int8_t *tn = TONES[type & 3u];
    int32_t r = (int32_t)root + trans;
    uint32_t i, n = 0;
    if (tn[3] < 0)
        c[n++] = (uint8_t)clamp(omni_fold(r, 36), 0, 127);
    for (i = 0; i < 4u; i++)
        if (tn[i] >= 0)
            c[n++] = (uint8_t)clamp(omni_fold(r + tn[i], 54), 0, 127);
    return n;
}

/* string w (0..15): root, third, fifth (or 7th) folded into five F#..F windows up from F#2, one more root on
 * top; each window's three sorted, so a run along the white keys only ever rises (FoMni keeps root-third-fifth
 * order inside a window) */
static uint32_t omni_string(uint32_t w, uint32_t root, uint32_t type, int32_t trans, int32_t oct)
{
    static const int8_t TONES[4][3] = {{0, 4, 7}, {0, 3, 7}, {0, 4, 10}, {0, 3, 10}};
    int32_t lo = 42 + 12 * (int32_t)(w / 3u) + 12 * oct, r = (int32_t)root + trans, n[3], x;
    uint32_t i, j;
    if (w >= 15u)
        return (uint32_t)clamp(omni_fold(r, lo), 0, 127);
    for (i = 0; i < 3u; i++) {
        x = omni_fold(r + TONES[type & 3u][i], lo);
        for (j = i; j > 0u && n[j - 1u] > x; j--)
            n[j] = n[j - 1u];
        n[j] = x;
    }
    return (uint32_t)clamp(n[w % 3u], 0, 127);
}

/* what key k of OMNI track t plays: the notes into c[] (their count), *dst the track that sounds them.
 * mods: the buttons held. A chord button also becomes the chord of the strings when `select` is set */
static uint32_t omni_key_notes(const track_t *t, uint32_t k, uint32_t mods, int select, uint8_t *c, track_t **dst)
{
    int32_t w = punch_key(k), pad = omni_pad_of_key(k);
    if (w >= 0) {
        track_t *h = omni_harp(t);
        c[0] = (uint8_t)omni_string((uint32_t)w, omni_root, omni_type, h->p[P_TRANS], song.octave);
        *dst = h;
        return 1;
    }
    *dst = &trk[(uint32_t)(t - trk) % NPART];
    if (pad < 0)
        return 0;
    {
        uint32_t type = omni_pad_type((uint32_t)pad, mods);
        if (select) {
            omni_root = OMNI_PAD_ROOT[pad];
            omni_type = (uint8_t)type;
            omni_msg = 1;
        }
        return omni_chord_notes(OMNI_PAD_ROOT[pad], type, t->p[P_TRANS], c);
    }
}
