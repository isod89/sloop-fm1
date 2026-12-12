/* SPDX-License-Identifier: GPL-3.0-only */
/* Bluetooth's record (bt.c): the two switches of MENU > BT and what the stack keeps (struct plat_ble_rec, bt/bt_plat.h:
 * the address, the remembered audio devices and their keys), in the flash sector FL_BT_LO (0xFB000, hal/fm1_flash.h),
 * which no SLOOP used before. Needs st_read / st_prog / st_erase, st_crc32 (storage.c) and flash_ok. */
/* ---- SLOOP's record: on / off, and what Bluetooth keeps (struct plat_ble_rec), in the sector 0xFB000 ----------------
 * 16 slots of 256 bytes written in turn (a slot is a page): the newest valid one is read; a save takes the next blank
 * slot, and when none is left the sector is erased first (once in 16 saves). A power cut while a slot is written leaves
 * the one before (the torn slot is passed over); while the sector is erased (~50 ms, once in 16), the pairings and the
 * two switches go (re-pair the headphones). */
#define BT_REC_MAGIC 0x31544253u                  /* "SBT1" */
#define BT_SLOTS 16u
#define BT_SLOT 256u
struct bt_rec {
    uint32_t magic, seq, crc;                     /* crc: st_crc32 of what follows */
    uint8_t midi_on, audio_on, rsv[2];
    struct plat_ble_rec ble;
};
_Static_assert(sizeof(struct bt_rec) <= BT_SLOT, "the Bluetooth record fits a slot");
static struct bt_rec bt_rec;                      /* what is kept, as it stands (RAM) */
static uint8_t bt_have_ble;                       /* bt_rec.ble holds an address (else the stack makes one) */
static uint8_t bt_save_due;                       /* bt_rec changed: written once SLOOP is quiet (bt_poll) */
static uint32_t bt_slot_next;
static uint32_t bt_rec_crc(const struct bt_rec *r) { return st_crc32(&r->midi_on, sizeof *r - 12u); }
static void bt_store_load(void)
{
    uint32_t k, best = BT_SLOTS, seq = 0;
    struct bt_rec r;
    memset(&bt_rec, 0, sizeof bt_rec);
    bt_slot_next = 0;
    if (!flash_ok)
        return;
    for (k = 0; k < BT_SLOTS; k++) {
        if (st_read(FL_BT_LO + k * BT_SLOT, &r, sizeof r))
            continue;
        if (r.magic == BT_REC_MAGIC && r.crc == bt_rec_crc(&r) && (best == BT_SLOTS || (int32_t)(r.seq - seq) > 0)) {
            best = k;
            seq = r.seq;
            bt_rec = r;
        }
    }
    if (best == BT_SLOTS)
        return;
    bt_slot_next = best + 1u;                     /* (BT_SLOTS: none left, the next save erases) */
    bt_have_ble = (uint8_t)((bt_rec.ble.addr[5] >> 6) == 3u);   /* (a static random address: one was kept) */
}
static int bt_slot_blank(uint32_t k)              /* the whole slot reads erased */
{
    uint8_t b[64];
    uint32_t off, i;
    for (off = 0; off < BT_SLOT; off += sizeof b) {
        if (st_read(FL_BT_LO + k * BT_SLOT + off, b, sizeof b))
            return 0;
        for (i = 0; i < sizeof b; i++)
            if (b[i] != 0xFFu)
                return 0;
    }
    return 1;
}
static int bt_store_write(void)                   /* the next blank slot (a torn one is passed over); none: the sector
                                                   * afresh, slot 0 */
{
    uint32_t k = bt_slot_next;
    int rc;
    if (!flash_ok)
        return -1;
    bt_rec.magic = BT_REC_MAGIC;
    bt_rec.seq++;
    bt_rec.crc = bt_rec_crc(&bt_rec);
    while (k < BT_SLOTS && !bt_slot_blank(k))
        k++;
    if (k == BT_SLOTS) {
        if ((rc = st_erase(FL_BT_LO)) != 0)
            return rc;
        k = 0;
    }
    bt_slot_next = k + 1u;                        /* (past this one, written or torn) */
    return st_prog(FL_BT_LO + k * BT_SLOT, &bt_rec, sizeof bt_rec);
}
int app_ble_load(struct plat_ble_rec *r)          /* bt_own.c own_load, at Bluetooth's start */
{
    if (!bt_have_ble)
        return 0;
    *r = bt_rec.ble;
    return 1;
}
int app_ble_save(const struct plat_ble_rec *r)    /* bt_own.c own_save: kept, written when SLOOP is quiet */
{
    bt_rec.ble = *r;
    bt_have_ble = 1;
    bt_save_due = 1;
    return 0;
}

