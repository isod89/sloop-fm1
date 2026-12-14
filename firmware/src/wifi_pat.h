/* SPDX-License-Identifier: GPL-3.0-only
 * SLOOP Wi-Fi: moving a track's pattern to and from the web page (MIDI file save / load).
 * The browser turns the steps into a Standard MIDI File and back (wifi_web.h); the FM-1 only moves the raw
 * 10-byte steps (core.h step_t / dstep_t) as hex in small GET requests:
 *   GET /api/patget?t=T&o=O           -> {"t","drum","len","div","bpm","o","h"}: up to WP_GET_MAX steps from O
 *   GET /api/patput?t=T&o=O&h=HEX     -> up to WP_PUT_MAX steps into a staging copy (o=0 starts a new one)
 *       [&end=1&n=LEN[&bpm=B]]        -> the last request: the staging copy becomes the track's pattern
 * Pure byte helpers (no firmware state), so the host tests use them as they are. */
#ifndef SLOOP_WIFI_PAT_H
#define SLOOP_WIFI_PAT_H

#include <stdint.h>

#ifndef UI_SMALL
#define UI_SMALL
#endif

#define WP_STEP_B   10u          /* bytes of a step (sizeof step_t == sizeof dstep_t) */
#define WP_GET_MAX  32u          /* steps in one /api/patget reply (640 hex chars) */
#define WP_PUT_MAX  8u           /* steps in one /api/patput request (160 hex chars: fits the 256-byte query) */
#define WP_BAD      0xFFFFFFFFu

/* step_t bytes (core.h): note[4], n, time, flags, vel, lvl, rat */
#define WP_S_N      4u
#define WP_S_TIME   5u
#define WP_S_FLAGS  6u
#define WP_S_VEL    7u
#define WP_T_NOTE   0u           /* ST_NOTE */
#define WP_T_REST   2u           /* ST_REST */
#define WP_F_KEEP   3u           /* SF_ACCENT | SF_SLIDE: what a written step may carry (as editor.c ed_step_in) */

UI_SMALL static int wp_hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

/* hex text -> bytes; WP_BAD on an odd length, a non-hex character or more than max bytes */
UI_SMALL static uint32_t wp_hex_dec(const char *h, uint8_t *out, uint32_t max)
{
    uint32_t n = 0;
    while (h[0]) {
        int a = wp_hexval(h[0]), b;
        if (a < 0 || !h[1] || (b = wp_hexval(h[1])) < 0 || n >= max)
            return WP_BAD;
        out[n++] = (uint8_t)(a << 4 | b);
        h += 2;
    }
    return n;
}

/* bytes -> lower-case hex (stops at end) */
UI_SMALL static char *wp_hex_enc(char *p, char *end, const uint8_t *b, uint32_t n)
{
    static const char HX[] = "0123456789abcdef";
    while (n-- && p + 2 <= end) {
        *p++ = HX[*b >> 4];
        *p++ = HX[*b & 15u];
        b++;
    }
    return p;
}

/* an empty step: a REST on a synth part, no lane on the drum track (as seq.c steps_clear) */
UI_SMALL static void wp_step_empty(uint8_t *b, int drum)
{
    uint32_t k;
    for (k = 0; k < WP_STEP_B; k++)
        b[k] = 0;
    if (!drum)
        b[WP_S_TIME] = WP_T_REST;
}

/* a step from the page made safe for the sequencer. Drum steps: every bit pattern is a valid set of lanes,
 * levels and ratchets. Synth steps: at most 4 notes, notes and velocity 0..127, a known time, accent / slide only */
UI_SMALL static void wp_step_clean(uint8_t *b, int drum)
{
    uint32_t k;
    if (drum)
        return;
    if (b[WP_S_N] > 4u)
        b[WP_S_N] = 4u;
    for (k = 0; k < 4u; k++)
        b[k] &= 0x7Fu;
    if (b[WP_S_TIME] > WP_T_REST)
        b[WP_S_TIME] = WP_T_REST;
    if (b[WP_S_TIME] == WP_T_NOTE && !b[WP_S_N])
        b[WP_S_TIME] = WP_T_REST;
    b[WP_S_FLAGS] &= WP_F_KEEP;
    b[WP_S_VEL] &= 0x7Fu;
}

/* the step plays something */
UI_SMALL static int wp_step_used(const uint8_t *b, int drum)
{
    return drum ? (b[0] | b[1]) != 0 : b[WP_S_N] && b[WP_S_TIME] == WP_T_NOTE;
}

#endif /* SLOOP_WIFI_PAT_H */
