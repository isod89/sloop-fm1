/* SPDX-License-Identifier: GPL-3.0-only */
/* The instrument owns the output policy. Optimist owns discovery, pairing
 * and the audio link; there's no second list of devices or pairing keys. */
#if !FELUCCA_CDC
static inline void con_puts(const char *s) { (void)s; }
static inline void con_putc(char c) { (void)c; }
static inline void con_dec(int32_t v) { (void)v; }
static inline void con_hex(uint32_t v, uint32_t d) { (void)v; (void)d; }
#include "../vendor/optimist/io/console_parse.h"
#endif
#define SY_TPS_Q8 ((uint32_t)((uint64_t)FM1_TICKS_PER_US * 256000000u / FS))
#define IN_POOL __attribute__((section(".bss.btbuf")))
#include "../vendor/optimist/ble/ble_util.h"
#include "../vendor/optimist/bt/bt_inq.c"
#undef IN_POOL
#undef SY_TPS_Q8

static int sloop_bt_stopping(void)
{
    /* bp.stopping survives completed detach and can also survive a later
     * inquiry. Only a still-running connection actually has to drain. */
    return bp.stopping && bti.mode == BTI_M_CONN && bti_st.phase == BTI_INQ_RUN;
}

/* Read-only RF status for the owner: never send trim values, Bluetooth
 * addresses or saved pairing material to the host. */
static void sloop_bt_rf_diag(uint8_t out[8])
{
    struct ble_vm_info info;
    struct ble_rf_trims trims;
    memset(out, 0, 8);
    out[0] = flash_ok;
    if (!flash_ok || (bti_st.rf_up && bti_busy())) return;
    out[1] = (uint8_t)ble_vm_scan(bti_vm_rd, 0, &info, &trims, 0, 0);
    for (uint32_t i = 0; i < BLE_VM_NCAND; i++)
        if (ble_vm_cand(i, 0) == info.area) out[2] = (uint8_t)(i + 1u);
    out[3] = info.have;
    out[4] = info.wrong_len;
    out[5] = info.ok187;
    out[6] = info.read_err;
    out[7] = (uint8_t)ble_min(info.nrec, 127);
}
