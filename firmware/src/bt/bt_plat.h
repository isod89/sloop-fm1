/* SPDX-License-Identifier: GPL-3.0-only OR MPL-2.0 */
/* What fm1-base's own Bluetooth glue (bt_own.c, bt_own_audio.c, from fm1-base device/, MPL-2.0) and its stack (bt/)
 * take from fm1-base's plat.h, for SLOOP: the configuration (fm1-base fm1.toml ble = true, ble_stack = "own",
 * bt_audio = true, no ble_central, ble_diag = false, no bt_log, no ble_pairing: SLOOP's set), the enums, the stored
 * record, and the few platform calls the glue makes. The values are plat.h's (fm1-base 146c05c), so the copied files
 * compile unchanged. */
#pragma once
#include <stdint.h>

/* ---- the configuration (fm1-base tools/build.py build_app's flags for that fm1.toml) */
#define FM1B_BLE 1
#define FM1B_BLE_OWN 1
#define FM1B_BT_AUDIO 1
#define FM1B_BLE_CENTRAL 0                /* the FM-1 a peripheral only: computers, phones, tablets connect to it */
#define FM1B_BLE_MIDI_TIME 0
#define FM1B_BT_LOG 0
#define FM1B_BTA_MEM 0                    /* (bt_audio_mem "static") */
#define FM1B_BTA_JOBS 0                   /* (the SBC frames encoded at the feed, in the render) */
#define FM1B_WIFI 0
#define SHIM_WIFI 0
#define BLE_DIAG 0
#define APP_BLE_STORE 1                   /* the address and the remembered audio devices: SLOOP's own record (bt.c) */
#define BLE_DEVICE_NAME "SLOOP"           /* advertised as "SLOOP XXXX" (XXXX from its address) */
#define BT_LOCAL_NAME "SLOOP"             /* the name the headphones are given over the link (bt_page.c; fm1-base's:
                                          * "OPTIMIST BT") */

/* big zero-initialised buffers: SLOOP's .pool region (app.ld) */
#define PLAT_POOL __attribute__((section(".pool")))

/* ---- MIDI ports (plat.h): the computer's link comes in as PORT_BLE */
enum { PORT_USB, PORT_BLE, PORT_TRS, NPORTS };
#define TO_USB (1u << PORT_USB)
#define TO_BLE_HOST (1u << PORT_BLE)
#define TO_BLE_DEV (1u << 3)
#define TO_BLE (TO_BLE_HOST | TO_BLE_DEV)

/* ---- Bluetooth MIDI's state (plat.h) */
enum { BLE_OFF, BLE_STARTING, BLE_READY, BLE_FAILED };
enum { BLE_DEV_OFF, BLE_DEV_SCANNING, BLE_DEV_CONNECTING, BLE_DEV_SEARCHING, BLE_DEV_READY };

/* ---- what Bluetooth keeps (plat.h struct plat_ble_rec): SLOOP keeps it in its own record (bt.c bt_store) */
struct plat_ble_rec {
    uint8_t addr[6];                   /* our BLE address (static random: the top two bits 1) */
    uint8_t bonded, rsv;               /* (no pairing in SLOOP's set: unused) */
    uint16_t bond_ediv;
    uint8_t bond_rand[8], bond_ltk[16];
    uint8_t bta_addr[6], bta_addr_set;   /* Bluetooth audio: our BR/EDR address, once made */
    uint8_t bta_n;                     /* the remembered audio devices, the last one first */
    struct plat_bta_dev {
        uint8_t addr[6], bonded, link_key[16];   /* link_key: from its pairing (air order), when bonded */
        char name[17];
    } bta[4];
};
int app_ble_load(struct plat_ble_rec *r);
int app_ble_save(const struct plat_ble_rec *r);

/* ---- Bluetooth audio's state (plat.h: the same values as bt_audio.h's BTA_S_*) */
enum { PLAT_BTA_OFF, PLAT_BTA_SCANNING, PLAT_BTA_FOUND, PLAT_BTA_NONE, PLAT_BTA_PAGING, PLAT_BTA_LINKED, PLAT_BTA_SETUP,
       PLAT_BTA_STREAMING, PLAT_BTA_REFUSED, PLAT_BTA_NO_LAST, PLAT_BTA_FAILED, PLAT_BTA_READY };
enum { PLAT_BTA_LOST_NONE, PLAT_BTA_LOST_LINK, PLAT_BTA_LOST_PAIRING, PLAT_BTA_LOST_ENCRYPTION, PLAT_BTA_LOST_SETUP,
       PLAT_BTA_LOST_STREAMING, PLAT_BTA_LOST_REFUSED };

/* an app's own MIDI stream to the computer (plat.h; SLOOP has none: bt_own_stream.h's hook stays empty) */
struct plat_ble_stream {
    int (*peek)(uint32_t *pkt);
    void (*pop)(void);
    int (*mid)(void);
};

/* ---- the platform calls the glue makes */
/* the flash's unique ID: SLOOP's HAL has no read of it, so none (plat_uid.h: -1); bt_own.c own_addr then makes a
 * random static address, kept in SLOOP's record, the same every start after */
static inline const uint8_t *plat_chip_uid(void) { return 0; }
#include "plat_uid.h"
int plat_ble_connected(void);
static uint32_t plat_midi_count(int port, int link);
static uint32_t plat_midi_ago(int port, int link);
uint32_t plat_lock(void);
void plat_unlock(uint32_t f);
