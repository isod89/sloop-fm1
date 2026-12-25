/* SPDX-License-Identifier: GPL-3.0-only */
/* Real USB editor commands against a full simulated 1 MiB NOR. */
#include <string.h>

#if FELUCCA_BT_AUDIO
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
#endif
#include "editor_host.c"

static uint8_t saved[SMP_USER_SIZE], rr[SMP_USER_SIZE], rf[FM1_RF_VM_HI - FM1_RF_VM_LO];
static unsigned errors;
static void ck(int ok, const char *s) { printf("RF recovery: %-65s %s\n", s, ok ? "ok" : "FAIL"); errors += !ok; }
static void req(uint8_t cmd, const uint8_t *a, uint32_t n)
{
    uint8_t f[700] = {ED_HDR0, ED_HDR1, ED_HDR2, cmd};
    memcpy(f + 4, a, n);
    usb_sysex(f, n + 4);
}
static uint32_t p7(uint8_t *out, const uint8_t *p, uint32_t n)
{
    uint32_t w = 0;
    while (n) {
        uint32_t k = n > 7 ? 7 : n, m = 0;
        for (uint32_t i = 0; i < k; i++) m |= (uint32_t)(p[i] >> 7) << i;
        out[w++] = (uint8_t)m;
        for (uint32_t i = 0; i < k; i++) out[w++] = p[i] & 127u;
        p += k; n -= k;
    }
    return w;
}
static void u35(uint8_t *p, uint32_t n) { for (unsigned i = 0; i < 5; i++) p[i] = (n >> (7*i)) & 127; }
static uint32_t begin(uint32_t k, uint32_t len, int old)
{
    uint8_t a[] = {(uint8_t)k, len & 127u, (len >> 7) & 127u, (len >> 14) & 127u};
    req(ED_SMP_BEGIN, a, old ? 1u : 4u);
    return rx_n == 8 ? rx_last[6] : 99u;
}
static uint32_t write_page(uint32_t k, uint32_t off, const uint8_t *p, unsigned n)
{
    uint8_t a[310] = {(uint8_t)k, off & 127u, (off >> 7) & 127u, (off >> 14) & 127u};
    req(ED_SMP_WRITE, a, 4u + p7(a + 4, p, n));
    return rx_n == 11 ? rx_last[9] : 99u;
}
static uint32_t end(uint32_t k, const uint8_t *p)
{
    uint8_t a[550] = {(uint8_t)k};
    req(ED_SMP_END, a, 1u + p7(a+1,p,sizeof(smp_user_hdr_t)));
    return rx_n == 8 ? rx_last[6] : 99u;
}
static unsigned export_old(uint8_t *out, unsigned n)
{
    uint8_t a[8] = {35};
    req(ED_BK_LIST, a, 0);
    for (unsigned off = 0; off < n; off += 256) {
        unsigned c = n-off < 256 ? n-off : 256;
        u35(a+1, off); a[6] = c & 127; a[7] = c >> 7;
        req(ED_BK_GET, a, sizeof a);
        if (rx_n < 14 || rx_last[6]) return 0;
        for (unsigned k = 14, w = 0; w < c && k < rx_n-1;) {
            uint32_t m = rx_last[k++];
            for (unsigned j=0; j<7 && w<c && k<rx_n-1; j++) out[off+w++] = rx_last[k++] | (((m>>j)&1u)<<7);
        }
    }
    return 1;
}
static void old_sample(unsigned len)
{
    memset(nor + FM1_RF_VM_LO, 0xFF, SMP_USER_SIZE);
    smp_user_hdr_t *h = (smp_user_hdr_t *)(nor + FM1_RF_VM_LO);
    uint8_t *p = (uint8_t *)h + SMP_USER_DATA;
    memset(h, 0, sizeof *h);
    h->magic = SMP_USER_MAGIC; h->version = 1; h->nz = 1; h->data_len = len;
    memcpy(h->name, "OLD", 4);
    h->zone[0].n = 2*len; h->zone[0].le = 2*len-1; h->zone[0].rate = 0x8000;
    h->zone[0].root16 = 60*16; h->zone[0].lo = 0; h->zone[0].hi = 127;
    for (unsigned i = 0; i < len; i++) p[i] = (uint8_t)((i*193u + (i>>7)) ^ 0xA5u);
    h->crc = st_crc32(p, len);
    smp_user_scan(3);
}
int main(void)
{
    harness_init();
    unsigned max = SMP_USER_SIZE - SMP_USER_DATA;
    memset(nor + FM1_RF_VM_LO, 0x5A, sizeof rf);
    memcpy(rf, nor + FM1_RF_VM_LO, sizeof rf);
    smp_user_scan(3);
    ck(!smp_legacy && !usr_nz[3] && !export_old(rr, 256), "RF-only bytes are not exposed as a sample");
    unsigned first = fl_erases;
    ck(begin(3,0,1)!=0 && begin(3,SMP_USER4_SIZE-SMP_USER_DATA+1,0)!=0 && fl_erases==first,
       "lengthless/oversized protected USR4 refused before erase");
    ck(begin(3,SMP_USER4_SIZE-SMP_USER_DATA,0)==0 && fl_erases==first+1 &&
       !memcmp(rf,nor+FM1_RF_VM_LO,sizeof rf), "protected empty USR4 exact capacity; RF byte-identical");
    old_sample(max);
    memcpy(saved,nor+FM1_RF_VM_LO,sizeof saved);
    memcpy(rf,nor+FM1_RF_VM_LO,sizeof rf);
    ck(smp_legacy && usr_nz[3]==1 && smp_user_xip(3)==nor+FM1_RF_VM_LO, "complete 80KiB legacy object recognised read-only");
    ck(export_old(rr,sizeof rr) && !memcmp(saved,rr,sizeof rr), "normal BK_LIST/BK_GET exports all 80KiB exactly");
    first=fl_erases; unsigned progs=fl_progs;
    uint8_t k=3;
    req(ED_SMP_ERASE,&k,1);
    unsigned erase_rc=rx_last[6];
    ck(erase_rc!=0 && begin(3,64,0)!=0 && begin(3,0,1)!=0 &&
       write_page(3,SMP_USER_DATA,saved+SMP_USER_DATA,256)!=0 && end(3,saved)!=0 &&
       fl_erases==first && fl_progs==progs && !memcmp(saved,nor+FM1_RF_VM_LO,sizeof saved),
       "every legacy USR4 mutation rejected before any erase/program");
    for (k=0;k<3;k++) {
        int rc=begin(k,max,0);
        for (unsigned off=0;!rc && off<max;off+=256)
            rc=write_page(k,SMP_USER_DATA+off,saved+SMP_USER_DATA+off,256);
        if (!rc) rc=end(k,saved);
        ck(!rc && !memcmp(saved,nor+SMP_USER_OFF(k),sizeof saved) && !memcmp(saved,nor+FM1_RF_VM_LO,sizeof saved),
           "full 80KiB archive restored byte-for-byte to independent USR1/2/3; source untouched");
    }
    /* Every possible interrupted page of a maximum-sized transfer. The
       target will be invalid, never the sole original; then cold rescan. */
    unsigned cuts=0;
    for (unsigned cut=0;cut<max/256u;cut++) {
        unsigned rc=begin(0,max,0);
        for (unsigned off=0;!rc && off<=cut*256u;off+=256) {
            if (off==cut*256u) fl_fail_at=1;
            rc=write_page(0,SMP_USER_DATA+off,saved+SMP_USER_DATA+off,256);
        }
        smp_user_scan(0); smp_user_scan(3);
        if (rc && !usr_nz[0] && smp_legacy && !memcmp(saved,nor+FM1_RF_VM_LO,sizeof saved)) cuts++;
    }
    ck(cuts==max/256u, "every interrupted payload page leaves complete legacy source intact");
    ck(begin(0,max,0)==0, "begin after interrupted copy");
    for (unsigned off=0;off<max;off+=256) if (write_page(0,SMP_USER_DATA+off,saved+SMP_USER_DATA+off,256)) errors++;
    fl_fail_at=1;
    unsigned torn_header=end(0,saved);
    smp_user_scan(0); smp_user_scan(3);
    ck(torn_header && !usr_nz[0] && smp_legacy && !memcmp(saved,nor+FM1_RF_VM_LO,sizeof saved),
       "interrupted header commit leaves original recoverable");
    old_sample(4096);
    nor[FM1_RF_VM_LO+SMP_USER_DATA+7]^=1;
    smp_user_scan(3);
    ck(!smp_legacy && !usr_nz[3] && !export_old(rr,256), "CRC-damaged legacy payload never exposed");
    old_sample(4096);
    ((smp_user_hdr_t *)(nor+FM1_RF_VM_LO))->zone[0].off=0xFFFFFFFFu;
    smp_user_scan(3);
    ck(!smp_legacy && !usr_nz[3] && !export_old(rr,256), "invalid legacy zone never exposed");
    /* Opaque settings suffix survives this radio-less firmware. */
    persist_t p; persist_fill(&p);
    uint8_t side[ST_SIDE_MAX], side_after[ST_SIDE_MAX];
    memset(side,0xA7,sizeof side); side_fill((side_rec_t *)side);
    st_side=side; st_side_len=sizeof side;
    int rc=st_save(OBJ_SETTINGS,&p,sizeof p); st_side=0;
    rc|=settings_write(&p);
    rc|=st_side_load(OBJ_SETTINGS,side_after,sizeof side_after);
    unsigned opaque = sizeof(side_rec_t);
#if FELUCCA_BT_AUDIO
    opaque += sizeof(struct sloop_pairing);
#endif
    ck(!rc && !memcmp(side+opaque,side_after+opaque,ST_SIDE_MAX-opaque),
       "opaque settings suffix retained through default-profile settings save");
    ck(!fl_bad,"no illegal flash driver operation");
    return errors!=0;
}
