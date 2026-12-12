/* SPDX-License-Identifier: MPL-2.0
 * From felucca-bsp's chip/fm1_sys.h (fm1-base, commit 146c05c): fm1_power_stock. */
/* The rest of M-VAVE's power set-up (fm1_supplies_stock, fm1_sys.h, has the 1.60 V and 1.38 V): the 1.3 V supply on its
 * DC-DC, VDDIO 3.2 V, WiFi's regulator automatic. fm1-base runs it at every boot; SLOOP runs it only when Bluetooth
 * starts (bt.c radio_begin, inside the radio's quiet second), so a SLOOP without Bluetooth keeps its power as before.
 * 1: the DC-DC was switched on here. */
#pragma once
#include "fm1_sys.h"
#include "fm1_time.h"
#define FM1_P3_ANA_CON0 0x00u                   /* bit 2 LDO13_EN, bit 3 DCDC13_EN, bit 7 RC_250k_EN */
#define FM1_P3_ANA_CON1 0x01u
#define FM1_P3_ANA_CON2 0x02u                   /* bit 6 VDDOK_DIS */
#define FM1_P3_ANA_CON5 0x05u                   /* [3:0] VDDIOM, [5:4] VDDIOW, [7:6] VDDIO drive */
#define FM1_P3_ANA_CON7 0x07u                   /* the DC-DC's bias, duty, oscillator */
#define FM1_P3_ANA_CON8 0x08u                   /* the DC-DC's V2I, current sense, comparator, zero, ramp */
#define FM1_P3_ANA_KEEP 0x16u
#define FM1_P3_WLDO12_AUTO 0x74u
static int fm1_power_stock(void)
{
    int moved = 0;
    if (!(fm1_p33_read(FM1_P3_ANA_CON0) & 0x08u)) {
        fm1_p33_or(FM1_P3_ANA_CON0, 0x04u);             /* the regulator on (it is) */
        fm1_delay_us(1000);
        fm1_p33_or(FM1_P3_ANA_CON0, 0x08u);             /* the DC-DC on beside it */
        fm1_delay_us(1000);
        fm1_p33_and(FM1_P3_ANA_CON0, (uint8_t)~0x04u);  /* the regulator off */
        fm1_delay_us(1000);
        moved = 1;
    }
    fm1_p33_write(FM1_P3_ANA_CON1, 0x20u);
    fm1_p33_write(FM1_P3_ANA_CON7, 0xA5u);
    fm1_p33_write(FM1_P3_ANA_CON8, 0x96u);
    fm1_p33_write(FM1_P3_ANA_CON5, (uint8_t)((fm1_p33_read(FM1_P3_ANA_CON5) & 0xC0u) | 4u));   /* VDDIOM 4, VDDIOW 0 */
    fm1_p33_or(FM1_P3_ANA_CON0, 0x80u);
    fm1_p33_and(FM1_P3_ANA_KEEP, 0xC0u);
    fm1_p33_or(FM1_P3_ANA_CON2, 0x40u);
    fm1_p33_write(FM1_P3_WLDO12_AUTO, 0xC0u);
    return moved;
}
