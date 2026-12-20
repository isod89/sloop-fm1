/* SPDX-License-Identifier: GPL-3.0-only */
/* Firmware adapter. Scene snapshots are already resident in RAM. No flash
 * operation, UI draw or allocation is allowed from these audio callbacks. */
#include "arranger.h"
static arr_config_t arrangement;
static arr_clock_t arrangement_clock;
static uint8_t arrangement_enabled;
/* (#142): per-track pattern selection for each song entry. The 16 track slots of the
 * four sections (4 x 4 x 64 steps = 1024 track-steps) are a shared pool of 64-step pattern blocks.
 * arr_pat[e][k] is the block track k plays at song entry e, or ARR_PAT_AUTO (the scene's own block,
 * as before). A block is section*4 + track; synth tracks may pick any synth block, the drum track
 * any drum block. Saved in the settings side record (ui.c side_fill/side_take), so older firmware
 * ignores it. */
#define ARR_PAT_AUTO 0xFFu
#define ARR_PAT_ROW ARR_PAT_AUTO, ARR_PAT_AUTO, ARR_PAT_AUTO, ARR_PAT_AUTO
static uint8_t arr_pat[ARR_STEPS][NTRK] = {
    ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW,
    ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW, ARR_PAT_ROW,
};
static uint8_t pat_dirty;                      /* arr_pat changed: write the settings side record */
static void arr_pat_defaults(void)
{
    memset(arr_pat, ARR_PAT_AUTO, sizeof arr_pat);
    pat_dirty = 0;
}
static void arr_pat_sane(void)                 /* a block must exist and match the track's kind */
{
    uint32_t e, k;
    for (e = 0; e < ARR_STEPS; e++)
        for (k = 0; k < NTRK; k++) {
            uint8_t b = arr_pat[e][k];
            if (b != ARR_PAT_AUTO && (b >= ARR_SCENES * NTRK || ((b % NTRK) == TRK_DRUM) != (k == TRK_DRUM)))
                arr_pat[e][k] = ARR_PAT_AUTO;
        }
}
static uint32_t arrangement_ready(void);              /* project.c */
static void arrangement_apply(uint32_t scene);         /* project.c */

static int arrangement_start(void)
{
    int scene;
    if (!arrangement_enabled) return 1;
    scene = arr_begin(&arrangement_clock, &arrangement, arrangement_ready());
    if (scene < 0) return 0;
    arrangement_apply((uint32_t)scene);
    song.rec = 0;                                    /* song playback does not overwrite patterns */
    return 1;
}
