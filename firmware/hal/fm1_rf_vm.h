/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once

/* Board calibration and BTIF: never use these sectors for samples, app
 * updates, or arbitrary settings. Optimist BLE-HW-FACTS §14–15. */
#define FM1_RF_VM_LO 0x000E7000u
#define FM1_RF_VM_HI 0x000EA000u
#define FM1_RF_SAMPLE_HI 0x000FC000u
#define FM1_RF_SAMPLE_SIZE (FM1_RF_SAMPLE_HI - FM1_RF_VM_HI)

/* The updater's application and record areas are distinct: never allow
 * a single operation to cross their boundary, even without Bluetooth. */
#if FELUCCA_BT_AUDIO
#define FM1_LOADER_RANGE_OK(off, n) (FL_IN(off, n, 0x4000u, 0x93000u) || \
    FL_IN(off, n, 0x93000u, FM1_RF_VM_LO) || FL_IN(off, n, FM1_RF_VM_HI, 0xFC000u))
#else
#define FM1_LOADER_RANGE_OK(off, n) (FL_IN(off, n, 0x4000u, 0x93000u) || FL_IN(off, n, 0x93000u, 0xFC000u))
#endif
