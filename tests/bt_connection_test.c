/* SPDX-License-Identifier: GPL-3.0-only */
/* Real SLOOP reconnect policy, Optimist's real remembered-device list, and
 * SLOOP's NOR settings transaction. Only the radio and the clock are fakes.
 * The donor's stopping flag deliberately remains set after detach ends. */
#define main storage_suite
#include "storage_test.c"
#undef main
#include "../firmware/src/sloop_bt.h"
#include "../firmware/vendor/optimist/ble/ble_util.h"
#include <assert.h>
static void str_cpy(char *dst, const char *src, uint32_t n) { snprintf(dst, n, "%s", src); }
#include "../firmware/vendor/optimist/bt/bta_mem.c"

enum { BTI_NO_TRIMS = 0xe1 };
static struct { int phase; } bti_st;
static unsigned st, pages, scans, stops, attempts[128], settings_later;
static unsigned stopping, rejoin, gave_up;
static const char *lost_reason;
static uint32_t fm1_ms;
static unsigned bta_state(void) { return st; }
static int link_live(void) { return st == BTA_S_LINKED || st == BTA_S_SETUP || st == BTA_S_STREAMING || st == BTA_S_REFUSED; }
static int bti_busy(void) { return st == BTA_S_PAGING || link_live() || st == BTA_S_SCANNING; }
static void bta_stop(void) { stops++; if (link_live()) stopping=1; else st=BTA_S_OFF; bta.mode=BTA_OFF; }
static void bta_start(uint32_t m) { bta_stop(); bta.mode=(uint8_t)m; if (!link_live()) st=BTA_S_READY; }
static void bta_hangup(void) { if (link_live()) stopping=1; else st=BTA_S_READY; }
static void bta_scan(int on) { if (on) { scans++; st=BTA_S_SCANNING; } else if (st==BTA_S_SCANNING) st=BTA_S_READY; }
static int sloop_bt_stopping(void) { return stopping && link_live(); }
static void bti_poll(void) {}
static int bta_page(const uint8_t a[6])
{ assert(pages<128); attempts[pages++]=a[0]; stopping=0; rejoin=0; gave_up=0; lost_reason=0; st=BTA_S_PAGING; return 1; }
static int bta_rejoin(void) { if (!rejoin || bti_busy() || !bta.nmem) return 0; rejoin=0; bta_page(bta.mem[bta.page_i].addr); return 1; }
static const char *bta_lost(void) { const char *r=lost_reason;lost_reason=0;return r; }
static int bta_gave_up(void) { return gave_up; }
static const char *bta_dev_name(uint32_t i) { return i < bta.n ? bta.d[i].name : "NONE"; }
#include "../firmware/src/sloop_bt.c"

typedef struct { uint8_t theme[80]; struct sloop_pairing bt; } side_t;
_Static_assert(sizeof(side_t) <= ST_SIDE_MAX, "settings side records overlap");
static void reset(void) {
    memset(&bta,0,sizeof bta); bt_auto=bt_linked=bt_attempts=bt_pending=0; bt_notice=0;
    fm1_ms=bt_due=0; st=BTA_S_OFF; pages=stops=scans=settings_later=0; bti_st.phase=0;
    stopping=rejoin=gave_up=0; lost_reason=0;
}
static void tick(uint32_t t) { fm1_ms=t; sloop_bt_poll(t); }
static void sight(unsigned i, unsigned addr, const char *nm) {
    bta.d[i].addr[0]=addr; str_cpy(bta.d[i].name,nm,sizeof bta.d[i].name); bta.n=i+1u;
}
static void bond(void) {
    bta.mem[bta.page_i].bonded=1;
    memset(bta.mem[bta.page_i].lk,0x43,sizeof bta.mem[0].lk);
}
static void win(void) { bond(); st=BTA_S_STREAMING; tick(fm1_ms+20); }
static void lost(uint32_t t,const char *why) { st=BTA_S_FAILED; stopping=1; lost_reason=why; tick(t); }
static unsigned check_count;
#define CHECK(x) do { assert(x); check_count++; } while (0)

int main(void)
{
    side_t r={0},saved; uint8_t old[88]={0},chk[88],diag[5]; unsigned before;
    reset(); memset(nor,0xff,sizeof nor);
    for (unsigned i=0;i<sizeof r.theme;i++) r.theme[i]=(uint8_t)i;
    st_side=r.theme; st_side_len=sizeof r.theme; CHECK(!st_save(OBJ_SETTINGS,old,sizeof old));
    CHECK(!st_side_load(OBJ_SETTINGS,&saved,sizeof saved));
    sloop_bt_load(&saved.bt); tick(100000); CHECK(!pages && !bt_auto);
    sloop_bt_open(); CHECK(scans==1 && !strcmp(sloop_bt_state_text(),"SPEAKER / SEARCHING")); sight(0,11,"AirPods");
    sloop_bt_choose(0); CHECK(attempts[0]==11 && !strcmp(sloop_bt_state_text(),"SPEAKER / CONNECTING"));
    CHECK(!sloop_bt_is_remembered(0) && sloop_bt_can_forget(0));
    sloop_bt_store(&r.bt); CHECK(!r.bt.count && !r.bt.enabled); /* not paired */

    /* Exact hardware failure: bond established, stack intentionally detaches,
     * stopping remains true AFTER it becomes idle. A fresh page is required. */
    st=BTA_S_LINKED; bond(); rejoin=stopping=1; tick(100300);
    CHECK(pages==1 && sloop_bt_is_remembered(0));
    st=BTA_S_FAILED; tick(100601);
    CHECK(pages==2 && attempts[1]==11 && !stopping && !rejoin);
    win(); CHECK(!strcmp(sloop_bt_state_text(),"HEADPHONES"));
    sloop_bt_open(); sloop_bt_rescan(); CHECK(scans==1 && st==BTA_S_STREAMING);
    sloop_bt_choose(0); CHECK(pages==2 && st==BTA_S_STREAMING); /* do not interrupt a live stream */
    sloop_bt_close();
    bta.own_set=1; bta.own[0]=0x56;
    sloop_bt_store(&r.bt); CHECK(r.bt.count==1 && r.bt.enabled);
    st_side=&r; st_side_len=sizeof r; CHECK(!st_save(OBJ_SETTINGS,old,sizeof old));
    CHECK(st_load(OBJ_SETTINGS,chk,sizeof chk)==sizeof old && !memcmp(chk,old,sizeof old));
    CHECK(!st_side_load(OBJ_SETTINGS,&saved,sizeof saved) && !memcmp(saved.theme,r.theme,sizeof r.theme));

    /* Reboot, last headset direct-pages without discovery. A remote detach
     * (e.g. Mac takes AirPods) must retry EVEN WITH BT MENU OPEN. */
    reset(); sloop_bt_load(&saved.bt); CHECK(bta.own_set && bta.own[0]==0x56 && bta.mem[0].lk[15]==0x43);
    sloop_bt_open(); CHECK(!scans);
    tick(1499); CHECK(!pages); tick(1500); CHECK(attempts[0]==11); win();
    lost(2000,"LOST WHILE STREAMING"); CHECK(!strcmp(sloop_bt_state_text(),"LOST WHILE STREAMING"));
    tick(3199); CHECK(pages==1); tick(3200); CHECK(pages==2 && attempts[1]==11 && !stopping);
    lost(8200,0); CHECK(!strcmp(sloop_bt_state_text(),"NO ANSWER"));
    tick(9399); CHECK(pages==2); tick(9400); CHECK(pages==3 && attempts[2]==11);
    lost(14400,0); tick(15600); CHECK(pages==4); /* third retry in this outage */
    lost(20600,0); tick(29999); CHECK(pages==4);
    /* Explicit OCT+ while the saved device is in cooldown bypasses wait,
     * reuses the existing pairing, and never scans. */
    tick(30000); sloop_bt_choose(0); CHECK(pages==5 && attempts[4]==11 && bta.mem[0].bonded && !scans);
    CHECK(bta.mem[0].lk[15]==0x43);

    /* Refusal vs setup timeout: do not forget/re-pair, wait until detach ends.
     * An actual disconnect flag lingering in idle is not a reason to stall. */
    st=BTA_S_REFUSED; gave_up=0; tick(31000);
    CHECK(stopping && !strcmp(sloop_bt_state_text(),"HEADSET REFUSED") && pages==5);
    st=BTA_S_FAILED; tick(31400); CHECK(bta.mem[0].bonded && pages==5);
    tick(32599); CHECK(pages==5); tick(32600); CHECK(pages==6 && attempts[5]==11);
    st=BTA_S_REFUSED; gave_up=1; tick(34000); CHECK(!strcmp(sloop_bt_state_text(),"TIMED OUT"));
    st=BTA_S_FAILED; tick(34400); tick(35600); CHECK(pages==7);
    win(); sloop_bt_link_diag(diag); CHECK(diag[0]==BTA_S_STREAMING && diag[1] && !diag[2] && !diag[3] && diag[4]==1);

    /* Use Speaker disables automatic attempts, including with the menu open. */
    sloop_bt_off(); st=BTA_S_OFF; tick(90000);
    CHECK(pages==7 && !bt_auto && bta.nmem==1 && !strcmp(sloop_bt_state_text(),"SPEAKER"));

    /* Discovery is user-actionable with a remembered device. A second
     * headset is stored but cannot receive audio without being selected. */
    sloop_bt_open(); CHECK(!scans); sloop_bt_rescan(); CHECK(scans==1);
    sight(0,22,"Headphones"); sloop_bt_choose(1); win(); sloop_bt_close();
    CHECK(bta.nmem==2 && attempts[7]==22 && !strcmp(sloop_bt_row_name(1),"AirPods"));
    sloop_bt_store(&r.bt); reset(); sloop_bt_load(&r.bt);
    tick(1500); CHECK(attempts[0]==22);
    lost(6500,0); tick(7700); CHECK(attempts[1]==22);
    lost(12700,0); tick(13900); CHECK(attempts[2]==22);
    lost(18900,0); tick(48900); CHECK(attempts[3]==22); win();

    /* Manual switch waits for the graceful detach, and then ignores its
     * stale flag and reconnects the desired, already-bonded device. */
    before=pages; sloop_bt_choose(1); CHECK(pages==before && stopping && !strcmp(sloop_bt_state_text(),"SPEAKER / SWITCHING"));
    st=BTA_S_FAILED; tick(fm1_ms+300); CHECK(pages==before);
    tick(fm1_ms+200); CHECK(pages==before+1 && attempts[before]==11);
    win(); CHECK(bta.mem[0].addr[0]==11);
    before=stops; sloop_bt_forget(1);
    CHECK(stops==before && st==BTA_S_STREAMING && bta.nmem==1);

    /* Two good saved bonds survive a failed third pairing and reboot does
     * not route to an older headset when the chosen one never bonded. */
    reset();
    uint8_t a11[6]={11}, a22[6]={22};
    bta_remember(a11,"A"); bond(); bta_remember(a22,"B"); bond();
    sight(0,33,"C"); sloop_bt_choose(2);
    CHECK(bta.nmem==3 && !bta.mem[0].bonded && attempts[0]==33);
    sloop_bt_store(&r.bt);
    CHECK(r.bt.count==2 && !r.bt.enabled && r.bt.devices[0].addr[0]==22 && r.bt.devices[1].addr[0]==11);
    reset(); sloop_bt_load(&r.bt); tick(100000);
    CHECK(!pages && !bt_auto && bta.nmem==2);
    sight(0,33,"C"); sloop_bt_choose(2); lost(105000,0);
    sight(0,44,"D"); sloop_bt_choose(3);
    CHECK(bta.nmem==3 && bta.mem[0].addr[0]==44 && bta.mem[1].addr[0]==22 && bta.mem[2].addr[0]==11);
    win(); CHECK(bta.nmem==2 && bta.mem[0].addr[0]==44 && bta.mem[1].addr[0]==22);
    sloop_bt_store(&r.bt); CHECK(r.bt.count==2 && r.bt.enabled);
    reset(); sloop_bt_load(&r.bt); tick(1500); before=pages; sloop_bt_forget(1);
    CHECK(bt_auto && pages==before && st==BTA_S_PAGING && bta.mem[0].addr[0]==44);

    /* The RF safety gate prevents repeated impossible attempts. */
    lost(fm1_ms+100,0); bti_st.phase=BTI_NO_TRIMS; before=pages; tick(fm1_ms+90000);
    CHECK(pages==before && !strcmp(sloop_bt_state_text(),"RF CALIBRATION MISSING")); bti_st.phase=0;

    /* Preserve the original settings/theme and two-device bond storage on
     * power interruption; settings are independent of the current project. */
    sloop_bt_off(); st=BTA_S_OFF; sloop_bt_store(&r.bt);
    st_side=&r; st_side_len=sizeof r; fail_after=1;
    CHECK(st_save(OBJ_SETTINGS,old,sizeof old)!=0); fail_after=-1;
    CHECK(!st_side_load(OBJ_SETTINGS,&saved,sizeof saved) && saved.bt.enabled);
    CHECK(!st_save(OBJ_SETTINGS,old,sizeof old)); reset();
    CHECK(!st_side_load(OBJ_SETTINGS,&saved,sizeof saved)); sloop_bt_load(&saved.bt);
    tick(100000); CHECK(!pages && !bt_auto && bta.nmem==1);
    sloop_bt_forget(0); CHECK(!sloop_bt_rows() && !bt_auto); reset();
    saved.bt.devices[0].addr[0]^=1; sloop_bt_load(&saved.bt); CHECK(!bta.nmem);

    /* A user-requested inquiry is not interrupted by a due retry. As soon
     * as the inquiry is over, direct reconnect resumes in the open menu. */
    reset(); sight(0,11,"AirPods"); sloop_bt_choose(0); win();
    lost(6000,0); sloop_bt_open(); CHECK(!scans);
    sloop_bt_rescan(); CHECK(scans==1 && st==BTA_S_SCANNING);
    tick(8000); CHECK(pages==1);
    st=BTA_S_READY; tick(18000); CHECK(pages==2 && attempts[1]==11);

    /* Millisecond wrap (49 days uptime) must not stop reconnect. */
    reset(); fm1_ms=0xfffffc18u; sight(0,11,"AirPods"); sloop_bt_choose(0); win();
    lost(0xffffff00u,0); tick(943); CHECK(pages==1); tick(944); CHECK(pages==2 && attempts[1]==11);
    printf("PASS: %u checks, genuine bond/rejoin, stale stop flag, in-menu direct retry, Apple-side refusal, cooldown, last-device preference, switch, NOR and wrap\n",check_count);
    return 0;
}
