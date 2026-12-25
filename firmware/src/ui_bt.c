/* SPDX-License-Identifier: GPL-3.0-only */
/* SLOOP's Bluetooth audio page. No radio or persistence logic here. */
#define BT_MENU_VISIBLE 5u
#define BT_MENU_ACTIONS 2u
static uint32_t bt_menu_cursor, bt_menu_confirm, bt_menu_confirm_ms;

UI_SMALL static void bt_menu_open(void)
{
    uint32_t i, n;
    bt_menu_cursor = 1;
    bt_menu_confirm = 0;
    sloop_bt_open();
    n = sloop_bt_rows();
    for (i = 0; i < n; i++)
        if (sloop_bt_is_remembered(i)) {
            bt_menu_cursor = i + BT_MENU_ACTIONS;
            break;
        }
}

/* Follow the actual device list, not a cached connection state. A redraw is
 * necessary only when a name, selection, remembered tag or state changes. */
UI_SMALL static uint32_t bt_menu_hash(uint32_t hash, const char *s)
{
    while (*s)
        hash = (hash ^ (uint8_t)*s++) * 16777619u;
    return hash;
}

UI_SMALL static uint32_t bt_menu_rows(void)
{
    const uint32_t n = sloop_bt_rows() + BT_MENU_ACTIONS;
    if (bt_menu_cursor >= n)
        bt_menu_cursor = n - 1u;
    return n;
}
UI_SMALL static uint32_t bt_menu_devhash(void)
{
    uint32_t i, n = sloop_bt_rows(), h = n + 2166136261u;
    for (i = 0; i < n; i++)
        h = bt_menu_hash((h ^ ((uint32_t)sloop_bt_is_remembered(i) | ((uint32_t)sloop_bt_can_forget(i) << 1))) * 16777619u, sloop_bt_row_name(i));
    return h ? h : 1u;
}

UI_SMALL static void draw_bt_menu(void)
{
    const char *state = sloop_bt_state_text();
    const uint32_t n = bt_menu_rows(), devhash = bt_menu_devhash();
    const int enabled = sloop_bt_enabled(), can_scan = sloop_bt_can_scan();
    uint32_t i, pass, first = bt_menu_cursor >= BT_MENU_VISIBLE ? bt_menu_cursor - BT_MENU_VISIBLE + 1u : 0u, sig;
    if (bt_menu_confirm && (bt_menu_confirm != devhash || fm1_ms - bt_menu_confirm_ms > 4000u))
        bt_menu_confirm = 0;
    sig = bt_menu_hash(devhash + bt_menu_cursor * 1009u + bt_menu_confirm * 131u + (unsigned)enabled * 7u + (unsigned)can_scan * 29u, state);
    if (!ui.force && ui.menu_sig == sig)
        return;
    ui.menu_sig = sig;
    cv_begin(240, H_HEAD, C_BLACK);
    cv_text(4, 1, &FONT_S, "BT AUDIO", C_HI);
    cv_blit(0, Y_HEAD);
    lcd_fill(0, H_HEAD, 240, 1, C_LINE);
    for (pass = 0; pass < 2u; pass++) {
        cv_begin(240, pass ? 95u : 124u, C_BLACK);
        cv_oy = pass ? -124 : 0;
        cv_text(4, 4, &FONT_S, state, C_WHITE);
        cv_text(4, 22, &FONT_S, enabled ? "AUTO RECONNECT ON" :
                (bt_menu_cursor >= BT_MENU_ACTIONS && sloop_bt_is_remembered(bt_menu_cursor - BT_MENU_ACTIONS)) ?
                "CONNECT SAVED HEADPHONES" : "PUT HEADPHONES IN PAIR MODE", C_GRAY);
        for (i = first; i < n && i < first + BT_MENU_VISIBLE; i++) {
            uint32_t cur = i == bt_menu_cursor;
            int32_t y = 43 + (int32_t)(i - first) * 25;
            const char *name = i == 0 ? "USE SPEAKER" : i == 1 ?
                               (can_scan ? "SCAN AGAIN" : enabled ? "SCAN BUSY" : "SCANNING...") : sloop_bt_row_name(i - BT_MENU_ACTIONS);
            cv_rect(4, y, 4, 18, cur ? C_WHITE : C_LINE);
            if (cur)
                cv_rect(12, y - 2, 216, 22, C_LINE);
            cv_text(15, y, &FONT_S, name, i == 1 && !can_scan ? C_GRAY : cur ? C_WHITE : C_HI);
            if (i >= BT_MENU_ACTIONS && sloop_bt_is_remembered(i - BT_MENU_ACTIONS))
                cv_text(181, y, &FONT_S, "SAVED", C_GRAY);
        }
        if (first)
            cv_rect(233, 42, 3, 9, C_HI);
        if (first + BT_MENU_VISIBLE < n)
            cv_rect(233, 147, 3, 9, C_HI);
        cv_text(4, 177, &FONT_S, "PRESETS MOVE    OCT- BACK", C_DIM);
        if (bt_menu_confirm)
            cv_text(4, 197, &FONT_S, "SAVE AGAIN TO FORGET", C_AMB);
        else if (bt_menu_cursor == 1 && !can_scan)
            cv_text(4, 197, &FONT_S, enabled ? "WAIT OR USE SPEAKER" : "WAIT FOR DEVICES", C_AMB);
        else if (bt_menu_cursor >= BT_MENU_ACTIONS)
            cv_text(4, 197, &FONT_S, sloop_bt_can_forget(bt_menu_cursor - BT_MENU_ACTIONS) ?
                    "OCT+ CONNECT   SAVE FORGET" : "OCT+ CONNECT", C_DIM);
        else
            cv_text(4, 197, &FONT_S, "OCT+ SELECT", C_DIM);
        cv_oy = 0;
        cv_blit(0, H_HEAD + 1 + pass * 124u);
    }
    lcd_fill(0, H_HEAD + 1 + 124 + 95, 240, 240 - (H_HEAD + 1 + 124 + 95), C_BLACK);
}

UI_SMALL static void bt_menu_input(uint32_t pressed)
{
    const uint32_t n = bt_menu_rows(), devhash = bt_menu_devhash();
    uint32_t row;
    int32_t s;
    if ((pressed >> panel.btn[B_OCTDN]) & 1u) {
        sloop_bt_close();
        ui.menu = 1;
        ui.force = 1;
        return;
    }
    if (bt_menu_confirm && (bt_menu_confirm != devhash || fm1_ms - bt_menu_confirm_ms > 4000u))
        bt_menu_confirm = 0;
    s = panel_enc(EN_PRESET);
    if (s) {
        bt_menu_cursor = (uint32_t)clamp((int32_t)bt_menu_cursor + (s > 0 ? 1 : -1), 0, (int32_t)n - 1);
        bt_menu_confirm = 0;
    }
    if ((pressed >> panel.btn[B_OCTUP]) & 1u) {
        if (bt_menu_cursor == 0)
            sloop_bt_off();
        else if (bt_menu_cursor == 1) {
            if (sloop_bt_can_scan())
                sloop_bt_rescan();
        }
        else
            sloop_bt_choose(bt_menu_cursor - BT_MENU_ACTIONS);
        bt_menu_confirm = 0;
    } else if ((pressed >> panel.btn[B_SAVE]) & 1u && bt_menu_cursor >= BT_MENU_ACTIONS) {
        row = bt_menu_cursor - BT_MENU_ACTIONS;
        if (sloop_bt_can_forget(row)) {
            if (bt_menu_confirm == devhash && devhash) {
                sloop_bt_forget(row);
                bt_menu_confirm = 0;
            } else {
                bt_menu_confirm = devhash;
                bt_menu_confirm_ms = fm1_ms;
            }
        }
    }
}
