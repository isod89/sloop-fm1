/* SPDX-License-Identifier: GPL-3.0-only */
/* Menu and reconnect policy. The transport lives in sloop_bt_stack.c. */
#define BT_RETRY_MS 1200u
#define BT_REST_MS 30000u
#define BT_TRIES 3u
#define BT_DEADLINE_MS 30000u                     /* page (~5s) plus the stack's 20s setup limit */
static volatile uint8_t bt_auto;                  /* also read by the audio ISR */
static uint8_t bt_linked, bt_attempts, bt_pending;
static const char *bt_notice;
static uint32_t bt_due;
static void sloop_bt_load(const struct sloop_pairing *p)
{
    if (p->version != 1 || p->enabled > 1 || p->own_set > 1 || p->count > SLOOP_BT_BONDS ||
        p->crc != st_crc32(&p->version, sizeof *p - sizeof p->crc))
        return;
    for (unsigned i = 0; i < p->count; i++)
        if (p->devices[i].bonded != 1 || p->devices[i].name[sizeof p->devices[i].name - 1] != 0)
            return;
    bta.own_set = p->own_set;
    memcpy(bta.own, p->own, sizeof bta.own);
    bta.nmem = p->count;
    memcpy(bta.mem, p->devices, sizeof p->devices);
    bt_auto = p->enabled && p->count;
    bt_due = fm1_ms + 1500;
}
static void sloop_bt_store(struct sloop_pairing *p)
{
    memset(p, 0, sizeof *p);
    p->version = 1; p->own_set = bta.own_set;
    memcpy(p->own, bta.own, sizeof bta.own);
    /* A device that merely answered a scan (or refused to pair) isn't a bond. */
    for (unsigned i = 0; i < bta.nmem && p->count < SLOOP_BT_BONDS; i++)
        if (bta.mem[i].bonded) p->devices[p->count++] = bta.mem[i];
    /* A refused new candidate must not silently enable another listener
     * after reboot merely because it was the next valid stored bond. */
    p->enabled = bt_auto && bta.nmem && bta.mem[0].bonded;
    p->crc = st_crc32(&p->version, sizeof *p - sizeof p->crc);
}
static int sloop_bt_enabled(void) { return bt_auto; }
static int sloop_bt_can_scan(void) { return !bti_busy(); }
static uint32_t sloop_bt_rows(void) { return bta_rows(); }
static int sloop_bt_can_forget(uint32_t i) { return i < bta.nmem; }
static int sloop_bt_is_remembered(uint32_t i) { return i < bta.nmem && bta.mem[i].bonded; }
static const char *sloop_bt_row_name(uint32_t i)
{
    int r = bta_row(i);
    return r >= 0 ? bta.mem[r].name : bta_dev_name((uint32_t)(-1 - r));
}
static const char *sloop_bt_state_text(void)
{
    if (bta.mode && bti_st.phase == BTI_NO_TRIMS) return "RF CALIBRATION MISSING";
    uint32_t state = bta_state();
    if (!bt_auto && state != BTA_S_SCANNING) return "SPEAKER";
    if (sloop_bt_stopping()) return bt_notice ? bt_notice : "SPEAKER / SWITCHING";
    switch (state) {
    case BTA_S_STREAMING: return "HEADPHONES";
    case BTA_S_LINKED: case BTA_S_SETUP: return bta.mem[0].bonded ? "SPEAKER / CONNECTING" : "SPEAKER / PAIRING";
    case BTA_S_PAGING: return "SPEAKER / CONNECTING";
    case BTA_S_SCANNING: return "SPEAKER / SEARCHING";
    case BTA_S_REFUSED: return bta_gave_up() ? "TIMED OUT" : "HEADSET REFUSED";
    default: return bt_notice ? bt_notice : "SPEAKER";
    }
}
static void sloop_bt_link_diag(uint8_t out[5])
{
    out[0] = (uint8_t)bta_state();
    out[1] = (uint8_t)bt_auto;
    out[2] = bt_attempts;
    out[3] = bt_pending;
    out[4] = 0;
    for (unsigned i = 0; i < bta.nmem; i++) out[4] += bta.mem[i].bonded != 0;
}
static void sloop_bt_rescan(void)
{
    /* An inquiry takes the radio. Never interrupt a stream to refresh a menu. */
    if (sloop_bt_can_scan()) {
        if (bta.mode == BTA_OFF) bta_start(BTA_MAN);
        bta_scan(1);
    }
}
static void sloop_bt_open(void)
{
    /* Show the remembered devices immediately, not a new inquiry which
     * delays direct reconnect. An empty list needs discovery. */
    if (!bta_rows()) sloop_bt_rescan();
}
static void sloop_bt_close(void)
{
    bta_scan(0);
    if (!bt_auto) bta_stop();
}
static void sloop_bt_off(void)
{
    bt_auto = bt_linked = bt_attempts = bt_pending = 0;
    bt_notice = 0;
    bta_stop();
    bta.key_new = 1;
}
static void bt_page(uint32_t now)
{
    /* This is the direct Classic page path. It reuses the remembered
     * address/bond; there is no discovery or re-pairing requirement. */
    bta_start(BTA_AUTO);
    bta_page(bta.mem[0].addr);
    bt_attempts++;
    bt_pending = 1;
    bt_notice = 0;
    bt_due = now + BT_DEADLINE_MS;
}
/* A third RAM entry protects both established bonds until the replacement
 * actually bonds. Remove a stale unbonded candidate before selecting another. */
static void bt_trim_devices(void)
{
    if (bta.nmem > SLOOP_BT_BONDS && bta.mem[0].bonded)
        bta_forget(bta.mem[1].bonded ? 2u : 1u);
}
static void sloop_bt_choose(uint32_t i)
{
    if (i >= bta_rows()) return;
    uint32_t state = bta_state();
    int r = bta_row(i);
    if (state == BTA_S_STREAMING && r == (int)bta.page_i) return;
    if (r >= 0) bta_front((uint32_t)r);
    else {
        for (unsigned j = bta.nmem; j; j--)
            if (!bta.mem[j - 1u].bonded) bta_forget(j - 1u);
        bta_remember(bta.d[-1-r].addr, bta.d[-1-r].name);
    }
    bt_trim_devices();
    bt_auto = 1;
    bt_linked = bt_attempts = bt_pending = 0;
    bt_notice = 0;
    if ((bti_busy() && sloop_bt_stopping()) || state == BTA_S_STREAMING || state == BTA_S_LINKED ||
        state == BTA_S_SETUP || state == BTA_S_REFUSED) {
        /* A real link needs its ordinary graceful detach before paging a
         * different headset. An inquiry or an unanswered page can end now. */
        bta_hangup();
        bt_due = fm1_ms + 500;
    } else bt_page(fm1_ms);
}
static void sloop_bt_forget(uint32_t i)
{
    if (i >= bta.nmem) return;
    if (i) { bta_forget(i); return; }
    bta_stop();
    bta_forget(i);
    bt_linked = bt_attempts = bt_pending = 0;
    bt_notice = 0;
    bt_due = fm1_ms + 1500;
    bt_auto = 0;                                  /* removal is not consent to route to a different headset */
}
static void sloop_bt_poll(uint32_t now)
{
    /* A pending detach must finish before reconnecting. The donor keeps its
     * stopping flag set even AFTER the radio goes idle, until bp_start()
     * resets it. Never wait forever on that stale flag. */
    if (bta.mode != BTA_OFF || bti_busy()) bti_poll();
    bt_trim_devices();
    if (bta.key_new) settings_later = 1;
    if (!bt_auto || !bta.nmem || (bti_busy() && sloop_bt_stopping()) ||
        bti_st.phase == BTI_NO_TRIMS) return;
    if (bta_rejoin()) {                         /* donor intentionally reconnects after a successful first bond */
        bt_pending = 1;
        bt_notice = 0;
        bt_due = now + BT_DEADLINE_MS;
        return;
    }
    switch (bta_state()) {
    case BTA_S_STREAMING:
        if (!bt_linked) bta_settle(1);
        bt_linked = 1;
        bt_attempts = bt_pending = 0;
        bt_notice = 0;
        return;
    case BTA_S_SCANNING: return;                 /* USER asked to scan; let it finish, then reconnect */
    case BTA_S_LINKED: case BTA_S_SETUP: case BTA_S_PAGING:
        if ((int32_t)(now - bt_due) < 0) return;
        bt_notice = "TIMED OUT";
        bta_hangup();
        return;
    case BTA_S_REFUSED:
        bt_notice = bta_gave_up() ? "TIMED OUT" : "HEADSET REFUSED";
        bta_hangup();
        return;
    }
    if (bt_pending || bt_linked) {
        const char *lost = bta_lost();
        if (!bt_notice) bt_notice = lost ? lost : bt_linked ? "LINK LOST" : "NO ANSWER";
        bt_linked = bt_pending = 0;
        if (bt_attempts >= BT_TRIES) {
            bt_attempts = 0;
            bt_due = now + BT_REST_MS;
        } else bt_due = now + BT_RETRY_MS;
        return;
    }
    /* Reconnect the last explicitly selected/used headset only. Falling
     * back to a different saved headset without asking can send audio to
     * the wrong listener. Speakers stay available throughout. */
    if ((int32_t)(now - bt_due) >= 0) bt_page(now);
}
