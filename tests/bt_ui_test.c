/* SPDX-License-Identifier: GPL-3.0-only */
/* Real SLOOP drawing and panel paths; a controllable audio-device backend. */
#include <stdint.h>
#define FELUCCA_BT_AUDIO 1
static const char *names[] = {"AirPods Pro", "Studio Headset", "Travel Speaker", "Headphones", "Fifth", "Sixth", "Seventh", "Eighth"};
static unsigned bt_n, bt_retained, bt_saved_mask, bt_opened, bt_closed, bt_scans, bt_offs, bt_chose, bt_forgot, bt_forget_calls;
static int bt_enabled, bt_busy;
static const char *bt_state = "SPEAKER";
static int sloop_bt_enabled(void) { return bt_enabled; }
static int sloop_bt_can_scan(void) { return !bt_busy; }
static const char *sloop_bt_state_text(void) { return bt_state; }
static uint32_t sloop_bt_rows(void) { return bt_n; }
static const char *sloop_bt_row_name(uint32_t row) { return names[row]; }
static void sloop_bt_open(void) { bt_opened++; }
static void sloop_bt_close(void) { bt_closed++; }
static void sloop_bt_choose(uint32_t row) { bt_chose = row + 1u; bt_enabled = bt_busy = 1; }
static void sloop_bt_off(void) { bt_offs++; bt_enabled = bt_busy = 0; bt_state = "SPEAKER"; }
static void sloop_bt_rescan(void) { bt_scans++; }
static int sloop_bt_is_remembered(uint32_t row) { return (bt_saved_mask >> row) & 1u; }
static int sloop_bt_can_forget(uint32_t row) { return row < bt_retained; }
static void sloop_bt_forget(uint32_t row) { bt_forgot = row + 1u; bt_forget_calls++; }
#define UI_PAGES_HARNESS_ONLY 1
#include "ui_pages_test.c"

static void cursor(int step)
{
    encs[panel.enc[EN_PRESET]] = step;
    frame();
}

int main(int argc, char **argv)
{
    uint32_t i;
    outdir = argc > 1 ? argv[1] : "build/host";
    panel = PANEL_DEFAULT;
    layers_init();
    bank_resolve();
    settings.palette = 4;
    palette_set(4);
    host_tracks_init();
    for (i = 0; i < NPART; i++) {
        set_engine_of(&trk[i], TRK_DEF[i][0]);
        apply_preset_to(&trk[i], TRK_DEF[i][1]);
        trk[i].engine = trk[i].eng_req;
    }
    TDRUM->p[P_E0] = DRUM_DEFAULT_KIT;
    go_home();
    ui.menu = 1;
    ui.menu_sel = MI_CPU1;
    ui.force = 1;
    encs[panel.enc[EN_SELECT]] = 1;
    frame();
    check(ui.menu_sel == MI_BT && mi_sec(MI_CPU1) == MS_SYSTEM, "BT appended to menu, no old system options moved");
    ppm("menu-bt-tab");
    tap(B_OCTUP);
    check(ui.menu == 3 && bt_opened == 1 && bt_menu_cursor == 1, "OCT+ enters Bluetooth menu with scan row selected");
    ppm("menu-bt-empty");
    tap(B_OCTUP);
    check(bt_scans == 1, "scan is user-actionable even with no saved devices");
    bt_n = 8;
    bt_retained = 2;
    bt_saved_mask = 3;
    bt_state = "SPEAKER / SEARCHING";
    bt_busy = 1;
    frame();
    ppm("menu-bt-scan");
    cursor(1);
    tap(B_OCTUP);
    check(bt_chose == 1, "the selected discovered device triggers only its own callback");
    bt_state = "HEADPHONES";
    frame();
    ppm("menu-bt-streaming");
    cursor(-1);
    tap(B_OCTUP);
    check(bt_scans == 1, "scanning while streaming cannot interrupt the stream");
    ppm("menu-bt-busy");
    cursor(1);
    tap(B_SAVE);
    check(bt_forgot == 0 && bt_menu_confirm, "forget requires explicit second SAVE");
    ppm("menu-bt-forget");
    fm1_ms += 5000;
    tap(B_SAVE);
    check(bt_forgot == 0, "forget confirmation times out");
    tap(B_SAVE);
    check(bt_forgot == 1 && bt_forget_calls == 1 && !bt_menu_confirm, "confirmed forget triggers one device only");
    tap(B_SAVE);
    names[0] = "New AirPods";
    frame();
    tap(B_SAVE);
    check(bt_menu_confirm != 0 && bt_forget_calls == 1, "device-list changes invalidate an armed confirmation");
    cursor(1);
    check(!bt_menu_confirm, "moving the selection cancels an armed confirmation");
    cursor(-1);
    cursor(-1);
    cursor(-1);
    tap(B_OCTUP);
    check(bt_offs == 1, "speaker action calls Bluetooth off");
    for (i = 0; i < 20; i++)
        cursor(1);
    check(bt_menu_cursor == bt_n + BT_MENU_ACTIONS - 1, "long device list scrolls and stops at the last row");
    ppm("menu-bt-scrolled");
    bt_n = 1;
    bt_retained = 1;
    bt_saved_mask = 1;
    frame();
    check(bt_menu_cursor == 2, "shrinking discovery list clamps cursor");
    tap(B_OCTDN);
    check(ui.menu == 1 && ui.menu_sel == MI_BT && bt_closed == 1, "OCT- returns to the menu without disconnecting audio");
    names[0] = "AirPods Pro";
    bt_chose = 0;
    tap(B_OCTUP);
    check(ui.menu == 3 && bt_menu_cursor == BT_MENU_ACTIONS && bt_opened == 2, "reopened Bluetooth defaults to saved AirPods");
    ppm("menu-bt-reconnect");
    tap(B_OCTUP);
    check(bt_chose == 1, "one OCT+ on reopening connects saved AirPods");
    tap(B_OCTDN);
    bt_n = 2;
    bt_retained = 2;
    bt_saved_mask = 2;   /* row 0 retained but unsuccessful; row 1 truly bonded */
    bt_chose = 0;
    tap(B_OCTUP);
    check(bt_menu_cursor == BT_MENU_ACTIONS + 1u, "default cursor skips the unbonded retained device");
    cursor(-1);
    tap(B_SAVE);
    tap(B_SAVE);
    check(bt_forgot == 1 && bt_forget_calls == 2, "an unbonded retained device remains forgettable");
    bt_saved_mask = 0;
    tap(B_OCTDN);
    tap(B_OCTUP);
    check(bt_menu_cursor == 1, "without a true bond, scan remains the default");
    menu_close();
    check(ui.menu == 0 && bt_closed == 4, "HOME menu-close path also closes Bluetooth UI");
    return fails != 0;
}
