/* SPDX-License-Identifier: GPL-3.0-only */
/* Real editor protocol and protected sample layout over simulated NOR.
 * Bluetooth radio is not needed for testing the flash-write preflight. */
#include <stdint.h>
#include <string.h>
#define FELUCCA_BT_AUDIO 1
#include "../firmware/src/sloop_bt.h"
static void sloop_bt_rf_diag(uint8_t out[8]) { memset(out, 0, 8); }
static void sloop_bt_link_diag(uint8_t out[5]) { memset(out, 0, 5); }
static int sloop_bt_enabled(void) { return 0; }
static int sloop_bt_can_scan(void) { return 1; }
static const char *sloop_bt_state_text(void) { return "SPEAKER"; }
static uint32_t sloop_bt_rows(void) { return 0; }
static const char *sloop_bt_row_name(uint32_t i) { (void)i; return ""; }
static int sloop_bt_is_remembered(uint32_t i) { (void)i; return 0; }
static int sloop_bt_can_forget(uint32_t i) { (void)i; return 0; }
static void sloop_bt_open(void) {}
static void sloop_bt_close(void) {}
static void sloop_bt_rescan(void) {}
static void sloop_bt_off(void) {}
static void sloop_bt_choose(uint32_t i) { (void)i; }
static void sloop_bt_forget(uint32_t i) { (void)i; }
static void sloop_bt_load(const struct sloop_pairing *p) { (void)p; }
static void sloop_bt_store(struct sloop_pairing *p) { memset(p, 0, sizeof *p); }
#include "editor_host.c"

static uint8_t before[SMP_USER4_SIZE], rf_before[FM1_RF_VM_HI - FM1_RF_VM_LO];
static unsigned errors;
static void check(int ok, const char *s)
{
    printf("editor RF: %-68s %s\n", s, ok ? "ok" : "FAIL");
    errors += !ok;
}
static uint32_t begin(uint32_t k, uint32_t len, int legacy)
{
    uint8_t f[] = {ED_HDR0, ED_HDR1, ED_HDR2, ED_SMP_BEGIN, (uint8_t)k,
        (uint8_t)(len & 127u), (uint8_t)((len >> 7) & 127u), (uint8_t)((len >> 14) & 127u)};
    usb_sysex(f, legacy ? 5u : sizeof f);
    return rx_n == 8u ? rx_last[6] : 99u;
}
int main(void)
{
    harness_init();
    const uint32_t max = SMP_USER4_SIZE - SMP_USER_DATA;
    memset(nor + SMP_USER4_BASE, 0x5a, sizeof before);
    memset(nor + FM1_RF_VM_LO, 0xa5, sizeof rf_before);
    memcpy(before, nor + SMP_USER4_BASE, sizeof before);
    memcpy(rf_before, nor + FM1_RF_VM_LO, sizeof rf_before);
    const uint32_t first = fl_erases;
    check(begin(3, 0, 1) != 0 && fl_erases == first && !ed_smp_open[3] &&
        !memcmp(before, nor + SMP_USER4_BASE, sizeof before),
        "old no-length editor refused BEFORE erasing USR4 (all bytes intact)");
    check(begin(3, max + 1u, 0) != 0 && fl_erases == first && !ed_smp_open[3] &&
        !memcmp(before, nor + SMP_USER4_BASE, sizeof before),
        "oversized new upload refused BEFORE erasing USR4");
    check(begin(3, 0, 0) != 0 && fl_erases == first, "zero-length upload refused");
    check(begin(3, max, 0) == 0 && fl_erases == first + 1u && ed_smp_open[3],
        "exact-fit valid preflight erases the header sector only");
    check(!memcmp(before + 0x1000u, nor + SMP_USER4_BASE + 0x1000u, sizeof before - 0x1000u),
        "the remainder of USR4 remains untouched until writes");
    check(begin(2, 0, 1) == 0 && fl_erases == first + 2u, "legacy editor still works on unchanged USR1–3");
    check(!memcmp(rf_before, nor + FM1_RF_VM_LO, sizeof rf_before) && !fl_bad,
        "all three RF sectors preserved; no rejected out-of-range writes");
    return errors != 0;
}
