/* SPDX-License-Identifier: GPL-3.0-only */
/* The app area: flash [0x4000, FL_APP_END), written by the update loader (firmware/loader), SFC-encrypted with the
 * chip key, read through the decrypted XIP window. Above it the flash reads plain (fm1_flash.h
 * fl_plain_window_init: Felucca's store, the user samples).
 *
 * 0x93000 up to SLOOP 2.8.5, 0x97000 since (room for Bluetooth). Only the built-in samples run on into
 * 0x93000..0x96FFF (app.ld .smp_data; tools/build.py checks), which no SLOOP ever used (the store starts at 0x97000,
 * storage.c), so an install keeps every saved project, sample and setting; going back to 2.8.5 leaves stale bytes
 * there that 2.8.5 never reads. The flash head and the SPL are not
 * touched. fm1-base does the same with its app_end (felucca-bsp fm1_flash_policy.h FL_APP_END).
 *
 * Kept in step with it (tools/build.py checks): firmware/app.ld (XIP LENGTH = FL_APP_END - 0x5044, app.bin's room
 * after the app area's head and the SDK's cfg files), tools/fm1pkg_make.py (reads FL_APP_END from here). */
#pragma once
#define FL_APP_END 0x00097000u
#define FL_APP_END_OLD 0x00093000u                  /* 2.8.5's end: a loader from then writes no further */
