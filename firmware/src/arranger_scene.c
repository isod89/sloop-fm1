/* SPDX-License-Identifier: GPL-3.0-only */
/* Shared scene application for firmware and host audio integration tests. */
static uint32_t arrangement_ready(void)
{
    uint32_t i, ready = 0;
    for (i = 0; i < ARR_SCENES; i++)
        if (proj_ok(sect(i))) ready |= 1u << i;
    return ready;
}

/* the bars a section's loop takes (its longest pattern: ceil(LEN x step / bar), at least 1): the quick
 * chain (seq.c chain_*) plays each of its sections this long */
static uint32_t section_bars(uint32_t s)
{
    const project_t *p = sect(s);
    uint32_t k, bars = 1;
    if (!proj_ok(p))
        return 1;
    for (k = 0; k < NTRK; k++) {
        uint32_t len = (uint32_t)clamp(p->t[k].p[P_SLEN], 1, NSTEP), u = div_units((uint32_t)p->t[k].p[P_SDIV] % NDIV_STEP);
        uint32_t b = (len * u + 4u * BEAT_U - 1u) / (4u * BEAT_U);   /* (64 x 8 beats fits 32 bits) */
        if (b > bars)
            bars = b;
    }
    return bars > 64u ? 64u : bars;
}

/* Called only at an audio-block boundary, after validation of all slots at
 * start. The song keeps one tempo and global FX across every section (only the drum
 * level and reverb come from it). */
/* MORPH (fx.c): what every track sounds like now, and, the new section applied, which of it has to glide */
static int8_t mo_was[NTRK][P_COUNT];
UI_SMALL static void morph_from(void)
{
    uint32_t i, k;
    for (k = 0; k < NTRK; k++) {
        int16_t sv[MO_N];
        int32_t q = morph_in(&trk[k], sv);              /* (one still on its way: from where it is) */
        for (i = 0; i < P_COUNT; i++)
            mo_was[k][i] = (int8_t)trk[k].p[i];
        morph_out(&trk[k], sv, q);
    }
}
UI_SMALL static void morph_to(void)
{
    uint32_t i, k;
    mo.left = mo.len = song.playing && song.g[G_MORPH] ? (4u * BEAT_U) << (song.g[G_MORPH] - 1) : 0u;
    for (k = 0; k < NTRK; k++) {
        const track_t *t = &trk[k];
        int ty = mo_was[k][P_ITYPE] == t->p[P_ITYPE];
        mo.n[k] = 0;
        if (!mo_was[k][P_ITYPE])
            mo_was[k][P_IMIX] = 0;                      /* (an INSERT that was off fades in) */
        for (i = 0; i < P_COUNT && mo.n[k] < MO_N; i++)
            if (p_lockable(i) && mo_was[k][i] != t->p[i] && !(i >= P_IA && i <= P_IC && !ty) &&
                !(i >= P_E0 && (k == TRK_DRUM || t->engine != t->eng_req || ENGINES[t->engine]->edit[i - P_E0].names)) &&
                (i >= P_E0 || !TP[i].names)) {
                mo.id[k][mo.n[k]] = (uint8_t)i;
                mo.from[k][mo.n[k]++] = mo_was[k][i];
            }
    }
}
static void arrangement_apply(uint32_t scene)
{
    uint32_t k;
    for (k = 0; k < NTRK; k++) {
        track_t *t = &trk[k];
        seq_release(t);
        kh_release(t);                            /* (2.7: KBD HOLD's notes, and their MIDI note-offs) */
        trk_all_off(t);
        t->nheld = t->arp_phys = t->arp_note = t->rh_n = t->rskip_n = 0;
        t->arp_ch[0] = t->arp_ch[1] = t->arp_ch[2] = 0;
        t->rskip_lanes = 0;
    }
    morph_from();
    proj_apply(sect(scene), 0);
    morph_to();
    trk_sec_all(scene + 1u);
    sync_reload = 1;
    ui.force = 1;
}

/* SPOOL, a track pick (SAVE held + KNOB 1..4): track k plays the pattern it has in section s (the steps with their
 * locks, LEN DIV SWING GATE), with the sound and the mix it has now; it joins on the beat grid, so its bar 3 falls on
 * the loop's bar 3. The section is a valid one (the UI checked it). From the audio ISR on a bar, or with the IRQ off */
static void pattern_from(uint32_t k, uint32_t s)
{
    track_t *t = &trk[k];
    const proj_trk_t *q = &sect(s)->t[k];
    uint32_t i;
    seq_release(t);
    locks_restore(t);
    for (i = P_SLEN; i <= P_SGATE; i++)
        t->p[i] = (int16_t)clamp(q->p[i], TP[i].min, TP[i].max);
    proj_pattern(t, q, k, t->eng_req);
    t->seq_abs = t->rskip_abs = SEQ_NONE;          /* (the step the grid is in plays from the new pattern) */
    t->rskip_n = t->rh_n = 0;
    t->rskip_lanes = 0;
    song.rec &= (uint8_t)~(1u << k);               /* (a take does not run on into another pattern) */
    trk_sec[k] = (uint8_t)(s + 1u);
    sync_reload = 1;
    ui.force = 1;
}

/* ---- song mode keeps the loop you made: PLAY in song mode puts it aside (each section then plays
 * over the tracks), STOP (or the song's end) brings it back */
static project_t song_keep __attribute__((section(".pool")));
static uint8_t song_kept;
static void song_backup(void)                  /* (audio ISR: seq_start) */
{
    proj_capture(&song_keep);
    song_kept = 1;
}
static void song_restore(void)                 /* (audio ISR: seq_stop) */
{
    uint32_t i;
    if (!song_kept)
        return;
    song_kept = 0;
    for (i = 0; i < NTRK; i++) {
        kh_release(&trk[i]);                      /* (2.7: KBD HOLD's notes, and their MIDI note-offs) */
        trk_all_off(&trk[i]);
        trk[i].nheld = trk[i].arp_phys = trk[i].arp_note = 0;
        trk[i].arp_ch[0] = trk[i].arp_ch[1] = trk[i].arp_ch[2] = 0;
    }
    proj_apply(&song_keep, 1);
    song.sel = (uint8_t)(song_keep.sel < NTRK ? song_keep.sel : 0u);
    sync_reload = 1;
    ui.force = 1;
}
