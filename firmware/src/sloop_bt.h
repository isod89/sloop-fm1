/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include "../vendor/optimist/bt/bt_audio.h"

/* Stored in the unused tail of the existing settings side record, not in a
 * project or a settings backup. A flash write is deferred until audio is idle. */
#define SLOOP_BT_BONDS 2u
struct sloop_pairing {
    uint32_t crc;
    uint8_t version, enabled, own_set, count, own[6];
    struct bta_mem devices[SLOOP_BT_BONDS];
};
_Static_assert(sizeof(struct sloop_pairing) == 96u, "Keep the existing settings side-record format");
static void sloop_bt_rf_diag(uint8_t out[8]);
static void sloop_bt_link_diag(uint8_t out[5]);
static int sloop_bt_enabled(void), sloop_bt_can_scan(void);
static const char *sloop_bt_state_text(void);
static uint32_t sloop_bt_rows(void);
static const char *sloop_bt_row_name(uint32_t);
static int sloop_bt_is_remembered(uint32_t), sloop_bt_can_forget(uint32_t);
static void sloop_bt_open(void), sloop_bt_close(void), sloop_bt_rescan(void), sloop_bt_off(void);
static void sloop_bt_choose(uint32_t), sloop_bt_forget(uint32_t);
static void sloop_bt_load(const struct sloop_pairing *), sloop_bt_store(struct sloop_pairing *);
int bt_audio_feed(const int32_t *, uint32_t);
