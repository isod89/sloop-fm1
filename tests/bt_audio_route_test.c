/* SPDX-License-Identifier: GPL-3.0-only */
/* Regression for the actual audio.c routing boundary. Synthetic, distinct
 * stereo/master/full-scale samples are used deliberately: a muted channel or
 * mistaken tap will fail sample-for-sample. Radio transport is a stand-in;
 * this is not a test that an SBC packet reaches a physical headset.
 *
 * cc -O2 -Wall -Wextra -Wno-unused-function -DFELUCCA_BT_AUDIO=1 \
 *     tests/bt_audio_route_test.c -o /tmp/bt_audio_route && /tmp/bt_audio_route
 * Also build with FELUCCA_BT_AUDIO=0 to check the original local/USB path.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CTL 32u
#define HALF_FRAMES 256u
#define FS 44100u
#define FM1_TICKS_PER_US 24u
#define FM1_AUDIO_HALF 1u
#define FELUCCA_UAC 1
#define FELUCCA_CPU1 0

static uint8_t usb_full_now, usb_full;
static struct { uint8_t feed; } uac;
static struct { uint32_t cpu_q8; } song;
static int32_t usb_out[2 * CTL];
static int16_t vis_tap[2 * CTL];
static int32_t expected[2 * CTL], received_usb[2 * CTL], received_bt[2 * CTL];
static uint32_t blocks, usb_calls, bt_calls, errors;
enum { RADIO_OFF, RADIO_PAIRING, RADIO_STREAMING, RADIO_LOST, RADIO_RECONNECTING };
static unsigned radio, enabled;
static int sloop_bt_enabled(void) { return (int)enabled; }

static void check(int good, const char *msg)
{
    if (!good) {
        fprintf(stderr, "block %u: %s\n", blocks, msg);
        ++errors;
    }
}

/* Distinct test vectors every block. Left/right and full scale are never
 * equal, so swapping channels or accidentally selecting USB FULL is caught. */
static void mix_block(int32_t *out, uint32_t n)
{
    ++blocks;
    for (uint32_t i = 0; i < n; ++i) {
        expected[2 * i] = 17 + (int32_t)(blocks * 17 + i * 13);
        expected[2 * i + 1] = 81 + (int32_t)(blocks * 31 + i * 9);
        out[2 * i] = expected[2 * i];
        out[2 * i + 1] = expected[2 * i + 1];
        usb_out[2 * i] = expected[2 * i] * 5;
        usb_out[2 * i + 1] = expected[2 * i + 1] * 5;
        vis_tap[2 * i] = (int16_t)(expected[2 * i] * 3);
        vis_tap[2 * i + 1] = (int16_t)(expected[2 * i + 1] * 3);
    }
}
static void uac_tap(const int32_t *pcm, uint32_t n)
{
    ++usb_calls;
    check(n == CTL, "USB receives full block");
    memcpy(received_usb, pcm, 2 * n * sizeof *pcm);
}
static int bt_audio_feed(const int32_t *pcm, uint32_t n)
{
    ++bt_calls;
    check(n == CTL, "Bluetooth receives full block");
    check(pcm != 0, "Bluetooth PCM pointer non-null");
    if (pcm) memcpy(received_bt, pcm, 2 * n * sizeof *pcm);
    return radio == RADIO_STREAMING;
}

/* HAL/ISR stand-ins. audio_block and its exact tap/mute/shift logic below are
 * the real production code; we do not copy that logic into the test. */
static uint8_t fm1_audio_pending(void) { return 0; }
static uint32_t fm1_ticks(void) { return 0; }
static void fm1_audio_ack_aux(uint8_t p) { (void)p; }
static void fm1_audio_ack_half(void) {}
static uint32_t fm1_audio_free_half(void) { return 0; }
static void shed_voice(void) {}
static void uac_render_start(void) {}
void isr_alnk0(void) {}
static void fm1_audio_init(int32_t *b, uint32_t w, void (*h)(void), uint32_t p)
{
    (void)b; (void)w; (void)h; (void)p;
}
#ifdef __APPLE__
/* The target's reset-preserved section has no equivalent on Mach-O and
 * doesn't participate in this test; strip attributes for this include only. */
#define __attribute__(x)
#endif
#include "../firmware/src/audio.c"
#ifdef __APPLE__
#undef __attribute__
#endif

static void block(unsigned state, unsigned on, unsigned full)
{
    int32_t out[2 * CTL + 2];
    unsigned stream = FELUCCA_BT_AUDIO && on && state == RADIO_STREAMING;
    radio = state;
    enabled = on;
    usb_full_now = (uint8_t)full;
    memset(out, 0xcc, sizeof out);
    memset(received_usb, 0xcc, sizeof received_usb);
    memset(received_bt, 0xcc, sizeof received_bt);
    uint32_t old_usb = usb_calls, old_bt = bt_calls, old_scope = scope_w;
    int32_t before = out[0], after = out[2 * CTL + 1];
    audio_block(out + 1, CTL);
    check(usb_calls == old_usb + 1, "USB tapping happens exactly once");
#if FELUCCA_BT_AUDIO
    check(bt_calls == old_bt + on, "enabled Bluetooth is polled once per audio block, even on loss; off is never fed");
    if (on)
        check(memcmp(received_bt, expected, sizeof expected) == 0, "Bluetooth uses master PCM before shift, unaffected by USB FULL");
#else
    check(bt_calls == old_bt, "non-Bluetooth build never touches radio");
#endif
    check(memcmp(received_usb, full ? usb_out : expected, sizeof expected) == 0, "USB taps the original unmuted MASTER or FULL");
    for (uint32_t i = 0; i < 2 * CTL; ++i) {
        int32_t want = stream ? 0 : expected[i] * (1 << OUT_SHIFT);
        check(out[1 + i] == want, "speaker output must mute only while streaming and immediately resume on loss");
    }
    check(out[0] == before && out[2 * CTL + 1] == after, "no writes outside audio block");
    check(scope_w == old_scope + CTL / 2, "oscilloscope keeps advancing");
    for (uint32_t i = 0; i < CTL / 2; ++i) {
        uint32_t k = (old_scope + i) & (SCOPE_N - 1u);
        check(scope_buf[k] == vis_tap[4 * i + 2] && scope_bufr[k] == vis_tap[4 * i + 3],
              "oscilloscope keeps the original mix even with Bluetooth selected");
    }
}

int main(void)
{
    for (unsigned full = 0; full < 2; ++full) {
        block(RADIO_OFF, 0, full);
        block(RADIO_PAIRING, 1, full);
        block(RADIO_STREAMING, 1, full);
        block(RADIO_STREAMING, 1, full);
        block(RADIO_LOST, 1, full);
        block(RADIO_RECONNECTING, 1, full);
        block(RADIO_STREAMING, 1, full);
        /* Explicit OFF immediately restores speaker, even though the old
         * stream may be ready until the radio completes its detach. */
        block(RADIO_STREAMING, 0, full);
        block(RADIO_OFF, 0, full);
        block(RADIO_PAIRING, 1, full);
        block(RADIO_STREAMING, 1, full);
    }
    printf("BT audio route (%s): %u blocks, %u failed assertions\n",
           FELUCCA_BT_AUDIO ? "enabled" : "legacy", blocks, errors);
    return errors ? EXIT_FAILURE : EXIT_SUCCESS;
}
