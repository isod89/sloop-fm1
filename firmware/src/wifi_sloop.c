/* SPDX-License-Identifier: GPL-3.0-only
 * SLOOP Wi-Fi Open AP + Embedded Browser Controller for M-VAVE FM-1.
 * Uses the clean-room felucca-bsp 2.4 GHz RF + wl30/RT3070 Wi-Fi driver (zero vendor binary blobs). */
#if FELUCCA_WIFI

#define FM1_BLE_RF_ONLY 1
#define FM1_RF_WIFI_IQ  0
#define FM1_RF_WDT_FEED() fm1_wdt_feed()
#include "fm1_ble.h"
#include "fm1_wifi.h"
#include "fm1_wifi_wlc.h"
#include "wifi_net.c"
#include "wifi_web_gz.h"
#include "wifi_pat.h"

#define SLOOP_WIFI_SSID          "SLOOP-FM1"
#define SLOOP_WIFI_CH            6u
#define SLOOP_WIFI_IP            0xC0A80401u /* 192.168.4.1 */
#define SLOOP_WIFI_PLAIN         8u          /* unkeyed WCID for Open AP frames */
#define SLOOP_WIFI_RX_MAX        1560u
#define SLOOP_WIFI_TX_MAX        1560u
#include "wifi_boot.h"

/* Survives warm/WDT resets in .noinit.wifi so a radio init hang/crash suppresses auto-start instead of triggering USB RESCUE */
volatile sw_boot_guard_t sw_boot_guard __attribute__((section(".noinit.wifi")));

/* DMA buffers MUST live in RAM below FM1_WIFI_DMA_TOP (0x01C20000).
 * SLOOP's .bss sits in RAM (0x01C08000..0x01C20000); tools/build.py verifies their addresses. */
static uint32_t wifi_txb[(FM1_WIFI_TX_HDR + SLOOP_WIFI_TX_MAX) / 4u + 1u];
static uint32_t wifi_rxb[(SLOOP_WIFI_RX_MAX + 8u) / 4u + 1u];
static struct wn_net sloop_wn;
static uint8_t sloop_wifi_radio_up;
static uint8_t sloop_wifi_enabled = 1u;
static uint8_t sloop_wifi_boot_pending;
static uint32_t sloop_wifi_boot_ms;
/* a MIDI file being loaded from the page: its steps gather here (/api/patput, a few at a time) and become the track's
 * pattern only with the last request, at once: a dropped upload leaves the pattern as it was */
_Static_assert(sizeof(step_t) == WP_STEP_B, "the page moves 10-byte steps");
static uint8_t sw_pat[NSTEP * WP_STEP_B];
static uint8_t sw_pat_t = 0xFFu;          /* the track being loaded, 0xFF none */
static uint8_t sw_pat_next;               /* the step the next request must start at */

/* ---- Monotonic 64-bit microsecond clock from TIMER4 (no 64-bit divide) ---- */
static uint32_t sw_t_ref, sw_rem;
static uint64_t sw_us_acc = 1000000u;

UI_SMALL static uint64_t sw_now_us(void)
{
    uint32_t t = fm1_ticks();
    sw_rem += t - sw_t_ref;
    sw_t_ref = t;
    sw_us_acc += sw_rem / FM1_TICKS_PER_US;
    sw_rem %= FM1_TICKS_PER_US;
    return sw_us_acc;
}

/* ---- MAC address discovery (VM 102 or deterministic fallback) ---- */
UI_SMALL static uint16_t sw_crc16(const uint8_t *p, uint32_t n)
{
    uint32_t crc = 0, k;
    while (n--) {
        crc ^= (uint32_t)*p++ << 8;
        for (k = 0; k < 8u; k++)
            crc = (crc & 0x8000u) ? ((crc << 1) ^ 0x1021u) : (crc << 1);
        crc &= 0xFFFFu;
    }
    return (uint16_t)crc;
}

UI_SMALL static void sw_get_mac(uint8_t mac[6])
{
    uint8_t vm[10];
#if FELUCCA_FLASH
    if (flash_ok && st_read(0x0E9000u, vm, sizeof(vm)) == 0 &&
        vm[1] == 0x66u && (vm[2] & 0x0Fu) == 0u && (vm[2] >> 4) == 6u && vm[3] == 0u &&
        (sw_crc16(vm + 4, 6u) & 0xFFu) == vm[0]) {
        memcpy(mac, vm + 4, 6);
        mac[0] = (uint8_t)((mac[0] & 0xFEu) | 0x02u);
        return;
    }
#endif
    mac[0] = 0x02u; mac[1] = 0x53u; mac[2] = 0x4Cu;
    mac[3] = 0x4Fu; mac[4] = 0x4Fu; mac[5] = 0x50u; /* "SLOOP" */
}

/* ---- Radio TX callback ---- */
static void sw_tx_cb(void *ctx, const uint8_t *frame, uint32_t len, uint32_t ack, uint32_t fast)
{
    (void)ctx;
    if (!sloop_wifi_radio_up || len > SLOOP_WIFI_TX_MAX)
        return;
    memcpy((uint8_t *)wifi_txb + FM1_WIFI_TX_HDR, frame, len);
    fm1_wifi_tx_prepare_rate(wifi_txb, len, SLOOP_WIFI_PLAIN, ack,
                             fast ? FM1_WIFI_RATE_CCK2 : FM1_WIFI_RATE_CCK1);
    (void)fm1_wifi_tx(wifi_txb);
}

/* ---- Query string & JSON helpers ---- */
UI_SMALL static int sw_qstr(const char *q, const char *key, char *out, uint32_t max)
{
    uint32_t kl = str_len(key);
    while (q && *q) {
        const char *amp = q;
        while (*amp && *amp != '&') amp++;
        if ((uint32_t)(amp - q) > kl && q[kl] == '=' && memcmp(q, key, kl) == 0) {
            const char *v = q + kl + 1u;
            uint32_t i = 0;
            while (v < amp && i + 1u < max)
                out[i++] = *v++;
            out[i] = 0;
            return 1;
        }
        q = *amp ? amp + 1u : amp;
    }
    return 0;
}

UI_SMALL static int sw_qint(const char *q, const char *key, int32_t *out)
{
    char b[16];
    int32_t v = 0, neg = 0, i = 0;
    if (!sw_qstr(q, key, b, sizeof(b)) || !b[0])
        return 0;
    if (b[0] == '-') { neg = 1; i = 1; }
    else if (b[0] == '+') { i = 1; }
    if (b[i] < '0' || b[i] > '9')
        return 0;
    while (b[i] >= '0' && b[i] <= '9') {
        v = v * 10 + (b[i] - '0');
        i++;
    }
    *out = neg ? -v : v;
    return 1;
}

UI_SMALL static char *sw_js(char *p, char *end, const char *s)
{
    return wn_put_str(p, end, s);
}

UI_SMALL static char *sw_jstr(char *p, char *end, const char *s)
{
    if (p < end) *p++ = '"';
    while (s && *s && p + 2 < end) {
        char c = *s++;
        if (c == '"' || c == '\\') *p++ = '\\';
        if ((unsigned char)c >= 32u && (unsigned char)c < 127u)
            *p++ = c;
    }
    if (p < end) *p++ = '"';
    return p;
}

UI_SMALL static char *sw_ji(char *p, char *end, int32_t v)
{
    if (v < 0) {
        if (p < end) *p++ = '-';
        return wn_put_u32(p, end, (uint32_t)(-v));
    }
    return wn_put_u32(p, end, (uint32_t)v);
}

UI_SMALL static uint32_t sw_meter_7b(int32_t pk)
{
    int32_t lg = 0;
    uint32_t s;
    if (pk < 64)
        return 0u;
    while ((pk >> lg) > 1)
        lg++;
    s = (uint32_t)(lg * 8 + (((pk << 3) >> lg) & 7));
    return s > 127u ? 127u : s;
}

/* Format current SLOOP state into compact JSON */
UI_SMALL static uint32_t sw_build_state(char *buf, uint32_t max, uint32_t seq_lane)
{
    char *p = buf, *end = buf + max - 1u;
    uint32_t i, slen;
    uint8_t smask[8];
    const track_t *sel = &trk[song.sel % NTRK];

    seq_lane &= 15u;
    memset(smask, 0, sizeof(smask));
    slen = trk_len(sel);
    if (slen > NSTEP) slen = NSTEP;
    for (i = 0; i < slen; i++) {
        int on = is_drum(sel) ? dstep_has(&sel->dstep[i], seq_lane)
                              : (sel->step[i].n > 0u && sel->step[i].time == ST_NOTE);
        if (on)
            smask[i >> 3] |= (uint8_t)(1u << (i & 7u));
    }

    p = sw_js(p, end, "{\"playing\":"); p = sw_ji(p, end, song.playing ? 1 : 0);
    p = sw_js(p, end, ",\"rec\":");     p = sw_ji(p, end, song.rec ? 1 : 0);
    p = sw_js(p, end, ",\"bpm\":");     p = sw_ji(p, end, song.g[G_BPM]);
    p = sw_js(p, end, ",\"sel\":");     p = sw_ji(p, end, song.sel);
    p = sw_js(p, end, ",\"solo\":");    p = sw_ji(p, end, song.solo & 15u);
    p = sw_js(p, end, ",\"cpu\":");     p = sw_ji(p, end, clamp((int32_t)((song.cpu_q8 * 100u) >> 8), 0, 100));
    p = sw_js(p, end, ",\"master\":");  p = sw_ji(p, end, ed_master);
    p = sw_js(p, end, ",\"punch\":");   p = sw_ji(p, end, punch.req);
    p = sw_js(p, end, ",\"thr\":");     p = sw_ji(p, end, thr_ed | thr_req);
    p = sw_js(p, end, ",\"gfilt\":");   p = sw_ji(p, end, song.g[G_FILT]);
    p = sw_js(p, end, ",\"gduck\":");   p = sw_ji(p, end, song.g[G_DUCK]);
    p = sw_js(p, end, ",\"gdust\":");   p = sw_ji(p, end, song.g[G_DUST]);
    p = sw_js(p, end, ",\"s64\":\"");   p = wp_hex_enc(p, end - 2, smask, sizeof(smask));
    p = sw_js(p, end, "\",\"lane\":");  p = sw_ji(p, end, (int32_t)seq_lane);
    p = sw_js(p, end, ",\"t\":[");

    for (i = 0; i < NTRK; i++) {
        const track_t *t = &trk[i];
        const char *en, *pn;
        int32_t pk = (i == TRK_DRUM) ? drums.peak : t->peak;
        if (i)
            p = sw_js(p, end, ",");
        if (i == TRK_DRUM) {
            uint32_t k = drum_kit();
            en = "DRUMS";
            pn = DRUM_KIT_NAMES[k % DRUM_KITS];
        } else {
            const engine_t *e = ENGINES[t->eng_req % NENGINES];
            en = e->name;
            pn = (e->presets && e->npresets) ? e->presets[t->preset % e->npresets].name : "INIT";
        }
        p = sw_js(p, end, "{\"eng\":"); p = sw_ji(p, end, t->eng_req);
        p = sw_js(p, end, ",\"en\":");  p = sw_jstr(p, end, en);
        p = sw_js(p, end, ",\"pre\":"); p = sw_ji(p, end, i == TRK_DRUM ? (int32_t)drum_kit() : t->preset);
        p = sw_js(p, end, ",\"pn\":");  p = sw_jstr(p, end, pn);
        p = sw_js(p, end, ",\"m\":");   p = sw_ji(p, end, t->p[P_MUTE] ? 1 : 0);
        p = sw_js(p, end, ",\"lvl\":"); p = sw_ji(p, end, i == TRK_DRUM ? song.g[G_DRLVL] : t->p[P_LEVEL]);
        p = sw_js(p, end, ",\"flt\":"); p = sw_ji(p, end, t->p[P_TFLT]);
        p = sw_js(p, end, ",\"rev\":"); p = sw_ji(p, end, i == TRK_DRUM ? song.g[G_DRREV] : t->p[P_REV]);
        p = sw_js(p, end, ",\"dly\":"); p = sw_ji(p, end, i == TRK_DRUM ? song.g[G_DRDLY] : t->p[P_DLY]);
        p = sw_js(p, end, ",\"dst\":"); p = sw_ji(p, end, t->p[P_DIST]);
        p = sw_js(p, end, ",\"st\":");  p = sw_ji(p, end, t->seq_idx);
        p = sw_js(p, end, ",\"len\":"); p = sw_ji(p, end, (int32_t)trk_len(t));
        p = sw_js(p, end, ",\"pk\":");  p = sw_ji(p, end, (int32_t)sw_meter_7b(pk));
        p = sw_js(p, end, "}");
    }
    p = sw_js(p, end, "]}");
    *p = 0;
    return (uint32_t)(p - buf);
}

/* ---- MIDI file save / load: a track's raw steps to and from the page (wifi_pat.h) ---- */
/* /api/patget?t=T&o=O: the track's length, step division, tempo and up to WP_GET_MAX steps from O as hex */
UI_SMALL static uint32_t sw_patget(char *buf, uint32_t max, uint32_t t, uint32_t o)
{
    char *p = buf, *end = buf + max - 1u;
    const track_t *tr = &trk[t];
    uint32_t len = trk_len(tr), n;
    if (len > NSTEP) len = NSTEP;
    n = o < len ? len - o : 0u;
    if (n > WP_GET_MAX) n = WP_GET_MAX;
    p = sw_js(p, end, "{\"t\":");     p = sw_ji(p, end, (int32_t)t);
    p = sw_js(p, end, ",\"drum\":");  p = sw_ji(p, end, is_drum(tr) ? 1 : 0);
    p = sw_js(p, end, ",\"len\":");   p = sw_ji(p, end, (int32_t)len);
    p = sw_js(p, end, ",\"div\":");   p = sw_ji(p, end, (int32_t)((uint32_t)tr->p[P_SDIV] % NDIV_STEP));
    p = sw_js(p, end, ",\"bpm\":");   p = sw_ji(p, end, song.g[G_BPM]);
    p = sw_js(p, end, ",\"o\":");     p = sw_ji(p, end, (int32_t)o);
    p = sw_js(p, end, ",\"h\":\"");
    p = wp_hex_enc(p, end - 2, (const uint8_t *)&tr->step[0] + o * WP_STEP_B, n * WP_STEP_B);
    p = sw_js(p, end, "\"}");
    *p = 0;
    return (uint32_t)(p - buf);
}

/* /api/patput?t=T&o=O&c=C&h=HEX[&end=1&n=LEN[&bpm=B]]: C steps from O into the staging copy (O = 0 starts a new one,
 * the steps come in order); end=1: the staging copy becomes track T's pattern (one undo), LEN its length. 1 = taken */
UI_SMALL static int sw_patput(const char *query)
{
    char hx[WP_PUT_MAX * 2u * WP_STEP_B + 2u];    /* (a longer hex is cut to an odd length: refused) */
    uint8_t b[WP_PUT_MAX * WP_STEP_B];
    int32_t t = -1, o = -1, c = -1, fin = 0, len = 0, bpm = 0, patch = 0;
    uint32_t nb, k, drum, used = 0;
    track_t *tr;
    if (!sw_qint(query, "t", &t) || t < 0 || t >= NTRK || !sw_qint(query, "o", &o) || o < 0 || o > NSTEP ||
        !sw_qint(query, "c", &c) || c < 0 || c > (int32_t)WP_PUT_MAX || !sw_qstr(query, "h", hx, sizeof hx))
        return 0;
    nb = wp_hex_dec(hx, b, sizeof b);
    if (nb == WP_BAD || nb != (uint32_t)c * WP_STEP_B || (uint32_t)(o + c) > NSTEP)
        return 0;
    drum = (uint32_t)t == TRK_DRUM;
    if (sw_qint(query, "patch", &patch) && patch) {
        for (k = 0; k < (uint32_t)c; k++)
            wp_step_clean(b + k * WP_STEP_B, (int)drum);
        tr = &trk[t];
        fm1_irq_off();
        undo_mark(tr, (undo_sess += 4u) | 3u);
        memcpy((uint8_t *)&tr->step[0] + (uint32_t)o * WP_STEP_B, b, (uint32_t)c * WP_STEP_B);
        for (k = 0; k < trk_len(tr) && k < NSTEP; k++)
            used |= (uint32_t)wp_step_used((const uint8_t *)&tr->step[0] + k * WP_STEP_B, (int)drum);
        tr->seq_active = used ? 1u : 0u;
        fm1_irq_on();
        sync_reload = 1;
        ui.force = 1;
        return 1;
    }
    if (o == 0) {                                 /* a new file: an empty pattern to fill */
        for (k = 0; k < NSTEP; k++)
            wp_step_empty(sw_pat + k * WP_STEP_B, (int)drum);
        sw_pat_t = (uint8_t)t;
        sw_pat_next = 0;
    }
    if (sw_pat_t != (uint8_t)t || (uint32_t)o > sw_pat_next)
        return 0;                                 /* (not the file being loaded, or a request missed) */
    for (k = 0; k < (uint32_t)c; k++) {
        wp_step_clean(b + k * WP_STEP_B, (int)drum);
        memcpy(sw_pat + ((uint32_t)o + k) * WP_STEP_B, b + k * WP_STEP_B, WP_STEP_B);
    }
    if ((uint32_t)(o + c) > sw_pat_next)
        sw_pat_next = (uint8_t)(o + c);
    if (!sw_qint(query, "end", &fin) || !fin)
        return 1;
    if (!sw_qint(query, "n", &len) || len < 1 || len > NSTEP || (uint32_t)len > sw_pat_next)
        return 0;
    for (k = 0; k < (uint32_t)len; k++)
        used |= (uint32_t)wp_step_used(sw_pat + k * WP_STEP_B, (int)drum);
    tr = &trk[t];
    fm1_irq_off();
    undo_mark(tr, (undo_sess += 4u) | 3u);        /* (UNDO brings the old pattern back) */
    track_defaults_steps(tr);
    memcpy(tr->step, sw_pat, sizeof tr->step);
    memset(tr->micro, 0, sizeof tr->micro);       /* (on the grid) */
    tr->p[P_SLEN] = (int16_t)len;
    if (used)
        tr->seq_active = 1;
    fm1_irq_on();
    if (sw_qint(query, "bpm", &bpm) && bpm >= 30 && bpm <= 300)
        song.g[G_BPM] = (int16_t)bpm;
    sw_pat_t = 0xFFu;
    sync_reload = 1;
    ui.force = 1;
    ui_message("MIDI FILE LOADED");
    return 1;
}

/* /api/syx (POST body or ?d=HEX): relay a SLOOP editor SysEx (F0 7D 46 4C ... F7) or plain MIDI message.
 * Note: consumes req_body BEFORE writing JSON into api_buf (both alias conn->api_buf in POST). */
UI_SMALL static uint32_t sw_syx(const char *query, const char *req_body, uint32_t req_len,
                                char *api_buf, uint32_t api_max)
{
    char qhex[WN_QUERY_MAX];
    const char *src = req_len ? req_body : 0;
    uint32_t nb = 0, i = 0;
    char *p = api_buf, *end = api_buf + api_max - 1u;

    if (!src && sw_qstr(query, "d", qhex, sizeof qhex))
        src = qhex;
    sw_pat_t = 0xFFu;                             /* reusing sw_pat[640] as temporary decode buffer */
    if (src) {
        while (src[i]) {
            int hi, lo;
            char ch = src[i++];
            if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n')
                continue;
            hi = wp_hexval(ch);
            while (src[i] == ' ' || src[i] == '\t' || src[i] == '\r' || src[i] == '\n')
                i++;
            lo = src[i] ? wp_hexval(src[i++]) : -1;
            if (hi < 0 || lo < 0 || nb >= sizeof sw_pat) {
                nb = 0;
                break;
            }
            sw_pat[nb++] = (uint8_t)((hi << 4) | lo);
        }
    }

#if FELUCCA_OTA
    ed_wifi_sent = 0u;
#endif
    if (nb >= 2u && sw_pat[0] >= 0x80u && sw_pat[0] <= 0xEFu) {
        /* Plain MIDI channel message (Note On/Off, CC, Program Change) -> USB MIDI input ring */
        uint32_t cin = sw_pat[0] >> 4;
        uint32_t pkt = cin | ((uint32_t)sw_pat[0] << 8) | ((uint32_t)(sw_pat[1] & 0x7Fu) << 16) |
                       (nb >= 3u ? ((uint32_t)(sw_pat[2] & 0x7Fu) << 24) : 0u);
        fm1_irq_off();
        if (mi_w - mi_r < MQ) {
            midi_in_q[mi_w % MQ] = pkt;
            RING_PUBLISH();
            mi_w++;
        }
        fm1_irq_on();
    }
#if FELUCCA_OTA
    else if (nb >= 4u) {
        const uint8_t *f = sw_pat;
        uint32_t fn = nb;
        if (f[0] == 0xF0u) { f++; fn--; }
        if (fn > 0u && f[fn - 1u] == 0xF7u) fn--;
        if (fn >= 4u && f[0] == ED_HDR0 && f[1] == ED_HDR1 && f[2] == ED_HDR2) {
            if (f[3] == ED_WATCH) {
                /* Reply synchronously without arming USB push polling (avoids 200 ms USB stalls when unplugged) */
                ed_begin(ED_WATCH);
                ed_b(fn >= 5u ? (f[4] & 3u) : 0u);
                ed_out[ed_n++] = 0xF7u;
                ed_wifi_sent = 1u;
            } else {
                ed_wifi_cap = 1u;
                ed_handle(f, fn);
                ed_wifi_cap = 0u;
            }
        }
    }
#endif

    p = sw_js(p, end, "{\"d\":\"");
#if FELUCCA_OTA
    if (ed_wifi_sent)
        p = wp_hex_enc(p, end - 2, ed_out, ed_n);
#endif
    p = sw_js(p, end, "\"}");
    *p = 0;
    return (uint32_t)(p - api_buf);
}

/* ---- HTTP Route Handler (executes safely in SLOOP's main loop) ---- */
UI_SMALL static void sw_http_cb(void *ctx, const char *path, const char *query,
                                const char *req_body, uint32_t req_body_len,
                                char *api_buf, uint32_t api_max, struct wn_http_resp *resp)
{
    char op[24], id[16];
    int32_t v = 0, t = 0, n = 0, on = 0, vel = 100, s = 0, l = 0;
    (void)ctx;

    if (str_eq(path, "/") || str_eq(path, "/index.html")) {
        resp->status = 200u;
        resp->gzip = 1u;
        resp->content_type = "text/html; charset=utf-8";
        resp->body = (const char *)SLOOP_WEB_HTML_GZ;
        resp->body_len = SLOOP_WEB_HTML_GZ_LEN;
        return;
    }

    /* Captive portal helper probes -> redirect to controller */
    if (str_eq(path, "/hotspot-detect.html") || str_eq(path, "/generate_204") ||
        str_eq(path, "/gen_204") || str_eq(path, "/connecttest.txt") ||
        str_eq(path, "/ncsi.txt") || str_eq(path, "/redirect")) {
        resp->status = 302u;
        resp->location = "http://192.168.4.1/";
        return;
    }

    resp->cors = 1u;
    (void)sw_qint(query, "l", &l);
    if (l < 0 || l >= DRUM_LANES) l = 0;

    if (str_eq(path, "/api/syx")) {
        resp->status = 200u;
        resp->content_type = "application/json";
        resp->body = api_buf;
        resp->body_len = sw_syx(query, req_body, req_body_len, api_buf, api_max);
        return;
    } else if (str_eq(path, "/api/state")) {
        /* state only */
    } else if (str_eq(path, "/api/transport")) {
        if (sw_qstr(query, "op", op, sizeof(op))) {
            if (str_eq(op, "toggle")) {
                if (song.playing || transport_req) transport_req = 2;
                else transport_req = 1;
            } else if (str_eq(op, "play")) {
                if (!song.playing && !transport_req) transport_req = 1;
            } else if (str_eq(op, "stop")) {
                if (song.playing || transport_req) transport_req = 2;
            } else if (str_eq(op, "rec")) {
                rec_toggle();
                ui.force = 1;
            } else if (str_eq(op, "undo")) {
                ui_message(undo_swap(0) ? "UNDO" : "NOTHING TO UNDO");
            } else if (str_eq(op, "panic")) {
                panic_req = (1u << NTRK) - 1u;
                thr_ed = 0;
                fm1_irq_off();
                midi_fx(53u, 0);
                fm1_irq_on();
                ui_message("ALL NOTES OFF");
            }
        }
    } else if (str_eq(path, "/api/bpm")) {
        if (sw_qint(query, "v", &v)) {
            song.g[G_BPM] = (int16_t)clamp(v, 30, 300);
            ui.force = 1;
        }
    } else if (str_eq(path, "/api/master")) {
        if (sw_qint(query, "v", &v)) {
            ed_master_k = 0xFFFFu;
            ed_master = (uint8_t)(v >= 127 ? 0u : clamp(v, 0, 126) + 1);
        }
    } else if (str_eq(path, "/api/global")) {
        if (sw_qstr(query, "id", id, sizeof(id)) && sw_qint(query, "v", &v)) {
            if (str_eq(id, "filt")) song.g[G_FILT] = (int16_t)clamp(v, -64, 63);
            else if (str_eq(id, "duck")) song.g[G_DUCK] = (int16_t)clamp(v, 0, 127);
            else if (str_eq(id, "dust")) song.g[G_DUST] = (int16_t)clamp(v, 0, 127);
            else if (str_eq(id, "dmix")) song.g[G_DMIX] = (int16_t)clamp(v, 0, 127);
            else if (str_eq(id, "rsize")) song.g[G_RSIZE] = (int16_t)clamp(v, 0, 127);
            ui.force = 1;
        }
    } else if (str_eq(path, "/api/sel")) {
        if (sw_qint(query, "t", &t) && t >= 0 && t < NTRK) {
            song.sel = (uint8_t)t;
            ui.force = 1;
        }
    } else if (str_eq(path, "/api/trk")) {
        if (sw_qint(query, "t", &t) && t >= 0 && t < NTRK &&
            sw_qstr(query, "p", id, sizeof(id)) && sw_qint(query, "v", &v)) {
            track_t *tr = &trk[t];
            if (str_eq(id, "mute")) {
                tr->p[P_MUTE] = v ? 1 : 0;
            } else if (str_eq(id, "solo")) {
                if (v) song.solo |= (uint8_t)(1u << t);
                else   song.solo &= (uint8_t)~(1u << t);
            } else if (str_eq(id, "lvl")) {
                if (t == TRK_DRUM) song.g[G_DRLVL] = (int16_t)clamp(v, 0, 127);
                else               tr->p[P_LEVEL] = (int16_t)clamp(v, 0, 127);
            } else if (str_eq(id, "flt")) {
                tr->p[P_TFLT] = (int16_t)clamp(v, -64, 63);
            } else if (str_eq(id, "rev")) {
                if (t == TRK_DRUM) song.g[G_DRREV] = (int16_t)clamp(v, 0, 127);
                else               tr->p[P_REV] = (int16_t)clamp(v, 0, 127);
            } else if (str_eq(id, "dly")) {
                if (t == TRK_DRUM) song.g[G_DRDLY] = (int16_t)clamp(v, 0, 127);
                else               tr->p[P_DLY] = (int16_t)clamp(v, 0, 127);
            } else if (str_eq(id, "dist")) {
                tr->p[P_DIST] = (int16_t)clamp(v, 0, 127);
            } else if (str_eq(id, "eng") && t < NPART) {
                uint32_t ne = (uint32_t)((tr->eng_req + NENGINES + (v >= 0 ? 1 : -1)) % NENGINES);
                set_engine_of(tr, ne);
                sync_reload = 1;
            } else if (str_eq(id, "pre")) {
                if (t == TRK_DRUM) {
                    int32_t nk = (int32_t)drum_kit() + (v >= 0 ? 1 : -1);
                    if (nk < 0) nk = (int32_t)DRUM_KITS - 1;
                    if (nk >= (int32_t)DRUM_KITS) nk = 0;
                    TDRUM->p[P_E0] = (int16_t)nk;
                } else {
                    const engine_t *e = ENGINES[tr->eng_req % NENGINES];
                    if (e->npresets) {
                        uint32_t np = (uint32_t)((tr->preset + e->npresets + (v >= 0 ? 1 : -1)) % e->npresets);
                        fm1_irq_off();
                        apply_preset_to(tr, np);
                        fm1_irq_on();
                    }
                }
                sync_reload = 1;
            } else if (str_eq(id, "len")) {
                tr->p[P_SLEN] = (int16_t)clamp(v, 1, NSTEP);
                sync_reload = 1;
            }
            ui.force = 1;
        }
    } else if (str_eq(path, "/api/note")) {
        if (sw_qint(query, "t", &t) && t >= 0 && t < NTRK &&
            sw_qint(query, "n", &n) && sw_qint(query, "on", &on)) {
            (void)sw_qint(query, "vel", &vel);
            vel = clamp(vel, 1, 127);
            fm1_irq_off();
            if (t == TRK_DRUM) {
                if (on && n >= 0 && n < DRUM_LANES)
                    drum_on(LANE_NOTE[n], (uint32_t)vel);
            } else if (n >= 0 && n <= 127) {
                if (on) trk_note_on(&trk[t], (uint32_t)n, (uint32_t)vel);
                else    trk_note_off(&trk[t], (uint32_t)n);
            }
            fm1_irq_on();
        }
        resp->status = 200u;
        resp->content_type = "application/json";
        resp->body = "{\"ok\":1}";
        resp->body_len = 8u;
        return;
    } else if (str_eq(path, "/api/punch")) {
        if (sw_qint(query, "fx", &n) && sw_qint(query, "on", &on) && n >= 0 && n < (int32_t)PUNCH_NFX) {
            fm1_irq_off();
            midi_fx(53u + punch_key_of_fx((uint32_t)n), on ? 1 : 0);
            fm1_irq_on();
        }
    } else if (str_eq(path, "/api/throw")) {
        if (sw_qint(query, "m", &v))
            thr_ed = (uint8_t)(v & 3u);
    } else if (str_eq(path, "/api/step")) {
        if (sw_qint(query, "t", &t) && t >= 0 && t < NTRK &&
            sw_qint(query, "s", &s) && s >= 0 && s < NSTEP) {
            track_t *tr = &trk[t];
            fm1_irq_off();
            if (t == TRK_DRUM) {
                dstep_t *ds = &tr->dstep[s];
                if (dstep_has(ds, (uint32_t)l))
                    dstep_clr(ds, (uint32_t)l);
                else {
                    dstep_set(ds, (uint32_t)l, LV_NORM, 0u);
                    tr->seq_active = 1;
                }
            } else {
                step_t *st = &tr->step[s];
                (void)sw_qint(query, "n", &n);
                n = clamp(n ? n : 60, 24, 108);
                if (st->n > 0u && st->time == ST_NOTE) {
                    st->n = 0;
                    st->time = ST_REST;
                } else {
                    st->note[0] = (uint8_t)n;
                    st->n = 1;
                    st->time = ST_NOTE;
                    st->flags = 0;
                    st->vel = 100;
                    st->lvl = 0;
                    st->rat = 0;
                    tr->seq_active = 1;
                }
            }
            fm1_irq_on();
            ui.force = 1;
        }
    } else if (str_eq(path, "/api/pat")) {
        if (sw_qint(query, "t", &t) && t >= 0 && t < NTRK && sw_qstr(query, "op", op, sizeof(op))) {
            track_t *tr = &trk[t];
            if (str_eq(op, "rotl")) pattern_rotate(tr, -1);
            else if (str_eq(op, "rotr")) pattern_rotate(tr, 1);
            else if (str_eq(op, "trdn") && t < NPART) pattern_transpose(tr, -1);
            else if (str_eq(op, "trup") && t < NPART) pattern_transpose(tr, 1);
            else if (str_eq(op, "clr")) {
                fm1_irq_off();
                undo_mark(tr, (undo_sess += 4u) | 3u);
                track_defaults_steps(tr);
                tr->seq_active = 0;
                fm1_irq_on();
            }
            sync_reload = 1;
            ui.force = 1;
        }
    } else if (str_eq(path, "/api/patget")) {
        int32_t o = 0;
        if (!sw_qint(query, "t", &t) || t < 0 || t >= NTRK)
            t = song.sel % NTRK;
        if (!sw_qint(query, "o", &o) || o < 0 || o > NSTEP)
            o = 0;
        resp->status = 200u;
        resp->content_type = "application/json";
        resp->body = api_buf;
        resp->body_len = sw_patget(api_buf, api_max, (uint32_t)t, (uint32_t)o);
        return;
    } else if (str_eq(path, "/api/patput")) {
        resp->status = 200u;
        resp->content_type = "application/json";
        if (sw_patput(query)) {
            resp->body = "{\"ok\":1}";
            resp->body_len = 8u;
        } else {
            resp->body = "{\"ok\":0}";
            resp->body_len = 8u;
        }
        return;
    } else {
        resp->status = 404u;
        resp->content_type = "text/plain";
        resp->body = "Not Found";
        resp->body_len = 9u;
        return;
    }

    resp->status = 200u;
    resp->content_type = "application/json";
    resp->body = api_buf;
    resp->body_len = sw_build_state(api_buf, api_max, (uint32_t)l);
}

/* ---- Hardware Bring-up & Main-loop Polling ---- */

/* SDK board constants for VM 106 / 107 / 108 / 187 (187 is measured live via fm1_rf_cal_on = 1) */
static const uint8_t SW_X106[2]  = {0x0B, 0x0B};
static const uint8_t SW_X107[7]  = {1, 7, 4, 7, 11, 1, 7};
static const uint8_t SW_X108[28] = {0};
static const uint8_t SW_X187[68] = {0};

UI_SMALL static void sw_mac_key_clear(uint32_t w)
{
    fm1_wifi_mac_wr(FM1_WIFI_WCID_ATTR(w), 0);
    fm1_wifi_mac_wr(FM1_WIFI_IVEIV(w), 0);
    fm1_wifi_mac_wr(FM1_WIFI_IVEIV(w) + 4u, 0);
    fm1_wifi_key_wr(FM1_WIFI_PKEY(w), 0);
    fm1_wifi_mac_wr(FM1_WIFI_WCID_ADDR(w), 0);
    fm1_wifi_mac_wr(FM1_WIFI_WCID_ADDR(w) + 4u, 0);
}

UI_SMALL static void sloop_wifi_init(void)
{
    uint8_t mac[6];
    uint32_t i;
    if (sloop_wifi_radio_up)
        return;
    fm1_wdt_feed();
    sw_boot_init_enter(&sw_boot_guard);
    RING_PUBLISH();
    fm1_rf_cal_on = 1u;
    fm1_ble_rf_init(SW_X106, SW_X107, SW_X108, SW_X187);
    fm1_wdt_feed();
    fm1_wifi_up(fm1_wlc_hi, fm1_wlc_c, FM1_WLC_N);
    fm1_wifi_fallback_sdk();
    sw_get_mac(mac);
    fm1_wifi_addr_wr(FM1_WIFI_ADDR_OWN, mac, 0x00FF0000u);
    fm1_wifi_addr_wr(FM1_WIFI_ADDR_BSSID, mac, 0u);
    fm1_wifi_set_channel(SLOOP_WIFI_CH);
    fm1_wifi_mac_wr(FM1_WIFI_RX_FILTER, FM1_WIFI_RX_FILTER_ALL);
    for (i = 0; i <= SLOOP_WIFI_PLAIN; i++)
        sw_mac_key_clear(i);
    fm1_wifi_mac_wr(FM1_WIFI_SKEY_MODE, 0u);
    sw_t_ref = fm1_ticks();
    wn_init(&sloop_wn, mac, SLOOP_WIFI_SSID, SLOOP_WIFI_CH, SLOOP_WIFI_IP, sw_tx_cb, sw_http_cb, 0);
    sloop_wifi_radio_up = 1u;
    sw_boot_init_ok(&sw_boot_guard);
    RING_PUBLISH();
    fm1_wdt_feed();
}

UI_SMALL static void sloop_wifi_boot(uint32_t now_ms)
{
    uint8_t en = 0u, pend = 0u;
    fm1_ble_crumb_boot();
    if (sw_boot_begin(&sw_boot_guard, &bootguard, &en, &pend))
        sloop_wifi_boot_ms = now_ms;
    sloop_wifi_boot_pending = pend;
    sloop_wifi_enabled = en;
}

UI_SMALL static void sloop_wifi_boot_healthy(void)
{
    sw_boot_healthy(&sw_boot_guard);
}

UI_SMALL static void sloop_wifi_stop(void)
{
    sloop_wifi_boot_pending = 0u;
    if (sloop_wifi_radio_up && sloop_wifi_enabled)
        wn_stop_all(&sloop_wn);
    sloop_wifi_enabled = 0u;
}

UI_SMALL static int sloop_wifi_on(void) { return sloop_wifi_radio_up && sloop_wifi_enabled; }
UI_SMALL static int sloop_wifi_starting(void) { return sloop_wifi_boot_pending && !sloop_wifi_radio_up; }
UI_SMALL static uint32_t sloop_wifi_clients(void) { return sloop_wifi_on() ? wn_client_count(&sloop_wn) : 0u; }

UI_SMALL static void sloop_wifi_set(int on)
{
    if (!on) {
        sloop_wifi_boot_pending = 0u;
        if (sloop_wifi_radio_up && sloop_wifi_enabled)
            wn_stop_all(&sloop_wn);
        sloop_wifi_enabled = 0u;
        return;
    }
    sloop_wifi_boot_pending = 0u;
    sw_boot_clear_bad(&sw_boot_guard);
    if (!sloop_wifi_radio_up)
        sloop_wifi_init();
    if (sloop_wifi_radio_up) {
        sloop_wifi_enabled = 1u;
        sloop_wn.t_beacon = fm1_ms - WN_BEACON_MS;
    }
}

static void sloop_wifi_poll(void)
{
    uint32_t i, now_ms;
    uint64_t now_us;
    if (sloop_wifi_boot_pending && !sloop_wifi_radio_up) {
        if ((uint32_t)(fm1_ms - sloop_wifi_boot_ms) >= SLOOP_WIFI_BOOT_DELAY_MS) {
            sloop_wifi_boot_pending = 0u;
            sloop_wifi_init();
            ui.force = 1;
        }
        return;
    }
    if (!sloop_wifi_radio_up || !sloop_wifi_enabled)
        return;
    now_ms = fm1_ms;
    now_us = sw_now_us();
    for (i = 0; i < 6u; i++) {
        int32_t n = fm1_wifi_rx(wifi_rxb, SLOOP_WIFI_RX_MAX);
        const uint8_t *fr;
        uint32_t mpdu;
        if (n <= 0)
            break;
        fr = (const uint8_t *)wifi_rxb + 4u;
        mpdu = fm1_wifi_rx_mpdu_len(fr);
        if (mpdu + FM1_WIFI_RXWI <= (uint32_t)n)
            wn_rx_frame(&sloop_wn, fr + FM1_WIFI_RXWI, mpdu, now_ms, now_us);
    }
    wn_poll(&sloop_wn, now_ms, now_us);
}

#endif /* FELUCCA_WIFI */
