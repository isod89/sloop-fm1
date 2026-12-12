/* SPDX-License-Identifier: GPL-3.0-only OR MPL-2.0
 * SLOOP's part: GPL-3.0-only. Marked parts from fm1-base device/radio.c and device/plat_lock.c (Charles Vestal, Henri
 * David; MPL-2.0), commit 146c05c, adapted. */
/* Bluetooth (FELUCCA_BT): Bluetooth MIDI and Bluetooth audio out, on fm1-base's own stack (firmware/bt: Henri David's,
 * from Optimist; no JieLi library) and its glue (bt/bt_own.c, bt/bt_own_audio.c, fm1-base's, nearly as they were).
 *
 *   BT MIDI   the FM-1 a Bluetooth MIDI peripheral ("SLOOP XXXX"): a computer, a phone or a tablet connects to it and MIDI
 *             goes both ways, as USB MIDI's: what comes in joins the USB stream (seq.c, cable 0: channel messages and
 *             the clock / transport, so GLO > SYNC's USB follows a Bluetooth clock too), what goes out to USB goes to
 *             Bluetooth too (usb.c midi_out_event). SysEx (the editor, updates) stays on USB.
 *   BT AUDIO  an A2DP source to headphones and speakers (SBC, 44.1 kHz): the master output, as the speaker and the jack get
 *             it, encoded in the audio interrupt (audio.c bt_audio_out); while it streams, the FM-1's own output is
 *             muted (as fm1-base). Four devices are remembered with their keys.
 *
 * Both are off until switched on in MENU > BT (ui_menu.c); a SLOOP that never switches them on runs as before: no
 * radio, no power change, no time taken. What it keeps (on or off, the address, the remembered devices) is its own
 * record in the flash sector 0xFB000, which no SLOOP used (hal/fm1_flash.h FL_BT_LO): nothing else of SLOOP's saved
 * data changes, and an older SLOOP never reads it.
 *
 * The radio's start holds the render for a second (radio_quiet: the trim draws high current and flash reads meanwhile
 * may come back wrong; fm1-base's notes/06), so the sequencer pauses then. If the last Bluetooth run ended in a crash
 * or a watchdog reset, Bluetooth does not start at power-on (bt_boot: switch it on again in the menu).
 * Part of the unity build (felucca.c), after storage.c. */
#if FELUCCA_CDC
#error "FELUCCA_BT with FELUCCA_CDC: the stack's console stubs (bt/bt_own_audio.c con_*) collide with console.c's"
#endif
#include "bt/bt_plat.h"
#define BLE_NAME_SEP " "
#include "fm1_power.h"
#include "fm1_rf_regs.h"

/* ---- from fm1-base device/radio.c: the clock, the log, the radio's start ------------------------------------------ */
void shim_log(const char *s);
uint32_t shim_ms(void);
uint32_t shim_ms(void)                            /* ms from TIMER4, its wraps summed (radio.c) */
{
    static uint32_t last, acc, ms;
    uint32_t f = plat_lock(), now = fm1_ticks(), r;
    acc += now - last;
    last = now;
    if (acc >= 1000u * FM1_TICKS_PER_US) {
        ms += acc / (1000u * FM1_TICKS_PER_US);
        acc %= 1000u * FM1_TICKS_PER_US;
    }
    r = ms;
    plat_unlock(f);
    return r;
}

/* plat_lock / plat_unlock (fm1-base plat_lock.c): interrupts off, nesting; on again only at the outermost unlock and
 * only if they were on */
#define LOCK_IE 0x200u                            /* icfg bit 9: the global interrupt enable */
static uint32_t lock_depth;
uint32_t plat_lock(void)
{
    uint32_t was_on = (fm1_icfg() & LOCK_IE) != 0u;
    fm1_irq_off();
    lock_depth++;
    return was_on;
}
void plat_unlock(uint32_t f)
{
    if (lock_depth && --lock_depth == 0 && f)
        fm1_irq_on();
}

/* the radio's log: the last lines in RAM (MENU > BT shows the last one); what must survive a reset (a run was on, the
 * crash count seen) in .noinit (SLOOP's NOINIT region has little room: 16 bytes) */
#define BLE_LOG_N 8
static struct {
    uint32_t w, repeat;
    char line[BLE_LOG_N][32];
} blog;
#define BT_NOTE_MAGIC 0x42544E31u                 /* "BTN1" */
static struct {
    uint32_t magic, crash_seen, running, t0_up;
} bt_note __attribute__((section(".noinit.bt")));
void shim_log(const char *s)
{
    char *d = blog.line[blog.w % BLE_LOG_N];
    uint32_t i;
    if (blog.w) {                                 /* the same start as the last line: fold it */
        char *p = blog.line[(blog.w - 1u) % BLE_LOG_N];
        for (i = 0; i < 5u && s[i] && s[i] == p[i]; i++)
            ;
        if (i == 5u || (!s[i] && !p[i])) {
            blog.repeat++;
            return;
        }
    }
    blog.repeat = 0;
    for (i = 0; i < 31u && s[i]; i++)
        d[i] = s[i] >= 32 && s[i] < 127 ? s[i] : ' ';
    d[i] = 0;
    blog.w++;
}
static const char *bt_log_last(void) { return blog.w ? blog.line[(blog.w - 1u) % BLE_LOG_N] : ""; }
static void hex8(char *b, uint32_t v)
{
    int i;
    for (i = 0; i < 8; i++)
        b[i] = "0123456789ABCDEF"[(v >> (28 - 4 * i)) & 15u];
}
static char *put_dec(char *b, uint32_t v)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
    return b;
}
static void radio_cal_log(void)                   /* the radio's calibration as it stands, one line a pair (radio.c) */
{
    uint32_t v[FM1_RF_CAL_NREGS], i;
    char b[32];
    fm1_rf_cal_regs(v);
    for (i = 0; i + 1u < FM1_RF_CAL_NREGS; i += 2u) {
        b[0] = 'r'; b[1] = 'f'; b[2] = (char)('1' + i / 2u);
        b[3] = ' ';
        hex8(b + 4, v[i]);
        b[12] = ' ';
        hex8(b + 13, v[i + 1]);
        b[21] = 0;
        shim_log(b);
    }
}

/* at boot: did the last run reset while the radio was on, other than by an update or the update mode (radio_clean_exit):
 * a crash, the watchdog, a brownout, anything that kept the RAM. (After a power-off .noinit holds nothing: no note.) */
static uint8_t radio_last_bad;
static void radio_boot_note(void)
{
    int crashed = fm1_crash.magic == FM1_CRASH_MAGIC && fm1_crash.count != bt_note.crash_seen;
    if (bt_note.magic != BT_NOTE_MAGIC) {
        bt_note.magic = BT_NOTE_MAGIC;
        bt_note.running = 0;
        bt_note.crash_seen = fm1_crash.magic == FM1_CRASH_MAGIC ? fm1_crash.count : 0u;
        return;
    }
    radio_last_bad = (uint8_t)(bt_note.running != 0u);
    if (radio_last_bad)
        shim_log(crashed ? "last run: crashed" : (fm1_boot.p3_rst & 4u) ? "last run: watchdog" : "last run: reset");
    if (crashed)
        bt_note.crash_seen = fm1_crash.count;
    bt_note.running = 0;
}
static void radio_clean_exit(void) { bt_note.running = 0; }   /* an intentional restart: not a crash */

/* a radio's start: the render held for its first second (radio_quiet, audio.c bt_render_hold) */
static uint32_t radio_t0;
static uint8_t radio_starting;
static volatile uint8_t radio_quiet;
static void radio_begin(const char *what)
{
    if (bt_note.magic != BT_NOTE_MAGIC)
        bt_note.magic = BT_NOTE_MAGIC;
    bt_note.crash_seen = fm1_crash.magic == FM1_CRASH_MAGIC ? fm1_crash.count : 0u;
    bt_note.running = 1;
    bt_note.t0_up = fm1_uptime_ms();
    radio_t0 = shim_ms();
    radio_starting = 1;
    shim_log(what);
    radio_quiet = 1;
    fm1_delay_ms(12);                             /* (two audio halves: the render held before the power moves) */
    if (fm1_power_stock())                        /* M-VAVE's power set-up, the DC-DC on (hal/fm1_power.h) */
        shim_log("power: DC-DC on");
}
static void radio_settle(int ready)               /* the main loop: the render back a second into the start */
{
    if (ready)
        radio_starting = 0;
    else if (shim_ms() - radio_t0 <= 15000u)
        return;
    if (radio_quiet && shim_ms() - radio_t0 > 1000u) {
        radio_quiet = 0;
        shim_log(ready ? "sound back: ready" : "sound back: 15 s");
    }
}

/* ---- Bluetooth MIDI's rings (radio.c, as it is): in, the transport by the sender's time, out per link ---------------- */
static volatile uint8_t ble_state;
extern int ble_midi_send_many(int link, const uint32_t *pkts, const uint16_t *ms, int n);
extern int ble_midi_connected(int link);
static uint32_t ble_rx_count, ble_tx_count;
#define BLINKS (1 + FM1B_BLE_CENTRAL)
static const uint32_t BLE_TO[2] = {TO_BLE_HOST, TO_BLE_DEV};
static uint8_t ble_conn;                          /* bit l: ble_midi_connected(l), as of the last poll */
#define BQ 64u
static uint32_t ble_in_q[BQ];
static uint32_t bi_w, bi_r;
#define BTQ 32u
#define BJ_MAX 120u                               /* (a DAW's clock comes up to ~100 ms early: radio.c) */
static struct { uint32_t pkt, due; } ble_tq[BTQ];
static volatile uint32_t bt_w, bt_r;
static uint32_t bj_base, bj_late, bj_t, bj_creep, bj_decay;
static uint8_t bj_have;
static void ble_transport(uint32_t pkt, uint32_t ts)
{
    uint32_t now = shim_ms(), diff = (now - ts) & 8191u, rel;
    if (!bj_have || now - bj_t > 2000u) {
        bj_base = diff;
        bj_late = 0;
        bj_creep = bj_decay = now;
        bj_have = 1;
    }
    bj_t = now;
    if (now - bj_creep >= 1000u) {
        bj_base = (bj_base + 1u) & 8191u;
        bj_creep = now;
    }
    rel = (diff - bj_base) & 8191u;
    if (rel >= 4096u) {
        bj_base = diff;
        rel = 0;
    }
    if (rel > BJ_MAX)
        rel = BJ_MAX;
    if (rel > bj_late)
        bj_late = rel;
    else if (now - bj_decay >= 1000u && bj_late) {
        bj_late--;
        bj_decay = now;
    }
    if (bt_w - bt_r < BTQ) {
        ble_tq[bt_w % BTQ].pkt = pkt & ~0xE0u;
        ble_tq[bt_w % BTQ].due = now + (bj_late - rel);
        __asm__ volatile("" ::: "memory");
        bt_w++;
        ble_rx_count++;
    }
}
void ble_midi_receive(uint32_t pkt, uint32_t ts)  /* from the stack (in ble_poll) */
{
    uint32_t st = pkt >> 8 & 0xFFu;
    if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu) {
        ble_transport(pkt, ts);
        return;
    }
    if (bi_w - bi_r < BQ) {
        ble_in_q[bi_w % BQ] = pkt & ~0xE0u;
        bi_w++;
        ble_rx_count++;
    }
}
static int ble_midi_in(uint32_t *pkt)             /* the next message in, the transport when it is due */
{
    uint32_t p;
    if (bt_r != bt_w && (int32_t)(shim_ms() - ble_tq[bt_r % BTQ].due) >= 0) {
        p = ble_tq[bt_r % BTQ].pkt;
        bt_r++;
    } else if (bi_r == bi_w)
        return 0;
    else
        p = ble_in_q[bi_r++ % BQ];
    *pkt = p & ~0xF0u;                            /* (cable 0: the computer's, as USB's) */
    return 1;
}
#define BCQ 4u
static struct ble_out {
    uint32_t q[BQ];
    uint16_t ms[BQ];
    uint32_t w, r;
    uint16_t clk_ms[BCQ];
    volatile uint32_t cw, cr;
} ble_out[BLINKS];
static void ble_midi_tap(uint32_t pkt, uint32_t to)   /* the audio interrupt (usb.c midi_out_event): one producer */
{
    uint16_t ms = (uint16_t)(fm1_ms & 0x1FFFu);
    int l;
    if (ble_state != BLE_READY)
        return;
    for (l = 0; l < BLINKS; l++) {
        struct ble_out *o = &ble_out[l];
        if (!(to & BLE_TO[l]) || !(ble_conn >> l & 1u))
            continue;
        if (((pkt >> 8) & 0xFFu) == 0xF8u) {
            if (o->cw - o->cr < BCQ) {
                o->clk_ms[o->cw % BCQ] = ms;
                RING_PUBLISH();
                o->cw++;
            }
        } else if (o->w - o->r < BQ) {
            o->q[o->w % BQ] = pkt;
            o->ms[o->w % BQ] = ms;
            RING_PUBLISH();
            o->w++;
        }
    }
}
static int ms_before(uint16_t a, uint16_t b) { return ((uint32_t)(b - a) & 0x1FFFu) < 4096u && a != b; }
static void ble_midi_drain(int l)                 /* main loop: what waits for link l, as the stack takes it */
{
    struct ble_out *o = &ble_out[l];
    int round;
    for (round = 0; round < 4; round++) {
        uint32_t pkts[16], n = 0, ni, ci, nw, cw, sent, k;
        uint16_t ms[16];
        uint8_t is_clk[16];
        uint32_t f = plat_lock();                 /* a snapshot: the audio interrupt may add meanwhile */
        nw = o->w;
        cw = o->cw;
        plat_unlock(f);
        ci = o->cr;
        ni = o->r;
        while (n < 16u && (ni != nw || ci != cw)) {
            int take_clk = ci != cw && (ni == nw || ms_before(o->clk_ms[ci % BCQ], o->ms[ni % BQ]));
            if (take_clk) {
                pkts[n] = 0xFu | 0xF8u << 8;
                ms[n] = o->clk_ms[ci % BCQ];
                is_clk[n++] = 1;
                ci++;
            } else {
                pkts[n] = o->q[ni % BQ];
                ms[n] = o->ms[ni % BQ];
                is_clk[n++] = 0;
                ni++;
            }
        }
        if (!n)
            return;
        sent = (uint32_t)ble_midi_send_many(l, pkts, ms, (int)n);
        if (!sent)
            return;
        for (k = 0; k < sent; k++) {
            if (is_clk[k])
                o->cr++;
            else
                o->r++;
        }
        RING_PUBLISH();
        ble_tx_count += sent;
    }
}
static uint32_t bt_rx_ms;                         /* when MIDI last came in over Bluetooth */
static uint32_t plat_midi_count(int port, int link) { (void)link; return port == PORT_BLE ? ble_rx_count : 0u; }
static uint32_t plat_midi_ago(int port, int link) { (void)port, (void)link; return fm1_ms - bt_rx_ms; }

/* ---- the stack and fm1-base's glue ---------------------------------------------------------------------------------- */
#include "bt/bt_own.c"

#include "bt_store.c"                             /* SLOOP's record (sector 0xFB000): the switches, the address, the devices */

/* ---- SLOOP's side ---------------------------------------------------------------------------------------------------- */
static uint8_t bt_started;                        /* the radio was started this power-on */

static void bt_apply(void)                        /* the two switches, as they stand */
{
    if (bt_rec.midi_on || bt_rec.audio_on) {
        plat_ble_enable(bt_rec.midi_on);          /* (audio only: the radio up, not advertising) */
        if (!bt_rec.midi_on && ble_state == BLE_OFF)
            ble_start();
        bt_started = 1;
    } else if (ble_state != BLE_OFF)
        plat_ble_enable(0);                       /* (the radio stays up until the next power-on, quiet) */
    if (bt_rec.audio_on) {
        plat_bta_on(1);
        if (bta.nmem && plat_bta_state() != PLAT_BTA_STREAMING)
            (void)plat_bta_reconnect(0);          /* the last device, again */
    } else
        plat_bta_on(0);
}

/* at power-on, after the interrupts are on (main.c). Bluetooth stays off this time (switched on again in MENU > BT)
 * when the last run reset with the radio on, or SLOOP's last boot never reached its 30 healthy seconds (bootguard);
 * REC held through the logo switches it off for good (the way out of a start that fails every time) */
static void bt_boot(void)
{
    int rec = (fm1_in.buttons >> panel.btn[B_REC]) & 1u;
    radio_boot_note();
    bt_store_load();
    if (!(bt_rec.midi_on || bt_rec.audio_on))
        return;
    if (rec) {
        bt_rec.midi_on = bt_rec.audio_on = 0;
        bt_save_due = 1;                          /* (written by bt_poll: not while playing) */
        ui_message("BLUETOOTH SWITCHED OFF");
        return;
    }
    if (radio_last_bad || bootguard.failed) {
        ui_message("BT NOT STARTED: LAST RUN FAILED");
        return;
    }
    bt_apply();
}

/* MENU > BT: switched on or off by the player */
static void bt_set(int midi, int audio)
{
    bt_rec.midi_on = (uint8_t)(midi != 0);
    bt_rec.audio_on = (uint8_t)(audio != 0);
    bt_save_due = 1;
    bt_apply();
}

/* the main loop, every pass (and in its 15 ms wait) */
static void bt_poll(void)
{
    uint32_t pkt;
    if (bt_save_due && !song.playing && !transport_req && fm1_ms - bt_rx_ms > 2000u) {
        bt_save_due = 0;                          /* (a flash write holds the audio a moment: never while playing) */
        if (bt_store_write())
            shim_log("store: not saved");
    }
    if (!bt_started)
        return;
    ble_poll();
    {   /* the computer's link gone: the notes it held end (seq.c, as a lost note-off) */
        static uint8_t was_conn;
        uint8_t c = (uint8_t)plat_ble_connected();
        if (was_conn && !c) {
            uint32_t f = plat_lock();
            midi_in_lost = 1;
            plat_unlock(f);
        }
        was_conn = c;
    }
    while (ble_midi_in(&pkt)) {                   /* Bluetooth MIDI in: into the USB MIDI ring (seq.c drains it) */
        uint32_t cin = pkt & 15u, st = (pkt >> 8) & 0xFFu, f;
        int ok = (cin == 0xFu && (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)) ||
                 (cin >= 8u && cin <= 0xEu && (st >> 4) == cin && !((pkt >> 16) & 0x80u) && !(pkt & 0x80000000u));
        bt_rx_ms = fm1_ms;
        if (!ok)
            continue;                             /* (SysEx and the rest: not from Bluetooth) */
        f = plat_lock();                          /* (USB and the jack add to the ring in TIMER5) */
        if (mi_w - mi_r < MQ) {
            midi_in_q[mi_w % MQ] = pkt;
            RING_PUBLISH();
            mi_w++;
        } else if (cin == 8u || cin == 9u)
            midi_in_lost = 1;
        plat_unlock(f);
    }
}

/* usb.c midi_out_event (the audio interrupt): what goes out to USB goes to Bluetooth too */
static void bt_midi_out(uint32_t pkt) { ble_midi_tap(pkt & ~0xF0u, TO_BLE); }

/* audio.c: the render held while the radio starts */
static int bt_render_hold(void) { return radio_quiet; }

/* audio.c: a rendered half (24-bit stereo) to the headphones; muted here while it streams */
static void bt_audio_out(int32_t *o, uint32_t n)
{
    uint32_t i;
    if (bta.mode == BTA_OFF)
        return;
    if (own_bta_feed(o, n))                       /* (it streams: the FM-1's own output muted, as fm1-base) */
        for (i = 0; i < 2u * n; i++)
            o[i] = 0;
}

/* ---- what MENU > BT shows and does (ui_menu.c) ---------------------------------------------------------------------- */
static int bt_midi_on(void) { return bt_rec.midi_on; }
static int bt_audio_on(void) { return bt_rec.audio_on; }
static uint32_t bt_known_count(void) { return bta.nmem; }
static void bt_search(void) { plat_bta_scan(1); }   /* (the remembered devices stay listed) */
static void bt_forget(uint32_t i) { plat_bta_forget((int)i); }   /* (its key goes; bt_poll saves) */
static int bt_searching(void) { return bt_rec.audio_on && plat_bta_state() == PLAT_BTA_SCANNING; }
static uint32_t bt_sig(void)                      /* what the menu shows changed: draw it again */
{
    return (uint32_t)ble_state * 3u + (uint32_t)plat_ble_connected() * 5u + (uint32_t)plat_ble_linked() * 7u +
           (uint32_t)plat_bta_state() * 11u + bta.n * 13u + bta.nmem * 17u + bt_rec.midi_on * 19u +
           bt_rec.audio_on * 23u + blog.w * 29u;
}
static const char *bt_midi_status(void)
{
    if (!bt_rec.midi_on)
        return "OFF";
    if (ble_state == BLE_STARTING)
        return "STARTING";
    if (plat_ble_connected())
        return "CONNECTED";
    if (plat_ble_linked())
        return "LINKED";
    return "WAITING";
}
static const char *bt_audio_status(void)
{
    static const char *const ST[] = {"OFF", "SEARCHING", "FOUND", "NONE FOUND", "CONNECTING", "LINKED", "SETTING UP",
                                     "PLAYING", "REFUSED", "NO DEVICE", "FAILED", "READY"};
    int st;
    if (!bt_rec.audio_on)
        return "OFF";
    st = plat_bta_state();
    return st >= 0 && st <= PLAT_BTA_READY ? ST[st] : "?";
}
/* the devices to pick from: the remembered ones first (0 the last one), then those found by a search */
static uint32_t bt_dev_count(void) { return bta.nmem + bta.n; }
static int bt_dev_name(uint32_t i, char *name)    /* name: 17 bytes; 1: a remembered one */
{
    if (i < bta.nmem) {
        (void)plat_bta_known((int)i, name);
        return 1;
    }
    if (!plat_bta_found((int)(i - bta.nmem), name))
        name[0] = 0;
    return 0;
}
static void bt_dev_use(uint32_t i)                /* connect device i of the list */
{
    if (i < bta.nmem)
        (void)plat_bta_reconnect((int)i);
    else
        plat_bta_pick((int)(i - bta.nmem));
}
