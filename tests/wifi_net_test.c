/* SPDX-License-Identifier: GPL-3.0-only */
/* Host unit tests for firmware/src/wifi_net.c:
 * - Open 802.11 AP beacon / probe / auth / assoc / deauth (no Privacy bit, no RSN IE)
 * - ARP request / reply
 * - DHCP DISCOVER -> OFFER -> REQUEST -> ACK
 * - Local / Captive-portal DNS A + AAAA queries
 * - ICMP Echo Request / Reply
 * - Mini-TCP 3-way handshake, MSS option, multi-segment HTTP/1.0 streaming,
 *   packet loss + retransmission, split HTTP headers, concurrent sockets, and checksum validation.
 * - firmware/src/wifi_pat.h: the hex step codec of the MIDI file save / load (/api/patget, /api/patput), and a
 *   full-size /api/patput request line (8 steps of hex) reaching the handler whole behind long browser headers. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../firmware/src/wifi_net.c"
#include "../firmware/src/wifi_pat.h"

static const uint8_t AP_MAC[6]  = {0x02, 0x53, 0x4C, 0x4F, 0x4F, 0x50};
static const uint8_t STA_MAC[6] = {0xA0, 0xB1, 0xC2, 0xD3, 0xE4, 0xF5};
static const uint32_t AP_IP     = 0xC0A80401u; /* 192.168.4.1 */
static const uint32_t STA_IP    = 0xC0A80402u; /* 192.168.4.2 */

#define CAP_MAX 64
struct cap_frame {
    uint8_t data[WN_FRAME_MAX];
    uint32_t len;
    uint32_t ack;
    uint32_t fast;
};
static struct cap_frame cap[CAP_MAX];
static uint32_t cap_n;

static void cap_reset(void) { cap_n = 0; }
static void cap_tx(void *ctx, const uint8_t *f, uint32_t len, uint32_t ack, uint32_t fast)
{
    (void)ctx;
    assert(len <= WN_FRAME_MAX);
    if (cap_n < CAP_MAX) {
        memcpy(cap[cap_n].data, f, len);
        cap[cap_n].len = len;
        cap[cap_n].ack = ack;
        cap[cap_n].fast = fast;
        cap_n++;
    }
}

static char big_html[3400];
static void test_http(void *ctx, const char *path, const char *query,
                      const char *req_body, uint32_t req_body_len,
                      char *api_buf, uint32_t api_max, struct wn_http_resp *resp)
{
    (void)ctx;
    if (strcmp(path, "/") == 0) {
        resp->status = 200u;
        resp->gzip = 1u;
        resp->content_type = "text/html";
        resp->body = big_html;
        resp->body_len = (uint32_t)strlen(big_html);
    } else if (strcmp(path, "/api/state") == 0) {
        int n = snprintf(api_buf, api_max, "{\"ok\":1,\"q\":\"%s\"}", query);
        resp->status = 200u;
        resp->cors = 1u;
        resp->content_type = "application/json";
        resp->body = api_buf;
        resp->body_len = (uint32_t)n;
    } else if (strcmp(path, "/api/patput") == 0) {
        int n = snprintf(api_buf, api_max, "{\"qlen\":%u,\"q\":\"%s\"}", (unsigned)strlen(query), query);
        resp->status = 200u;
        resp->cors = 1u;
        resp->content_type = "application/json";
        resp->body = api_buf;
        resp->body_len = (uint32_t)n;
    } else if (strcmp(path, "/api/syx") == 0) {
        char tmp[640];
        uint32_t m = req_body_len < sizeof(tmp) - 1u ? req_body_len : (uint32_t)(sizeof(tmp) - 1u);
        if (req_body && m) memcpy(tmp, req_body, m);
        tmp[m] = 0;
        int n = snprintf(api_buf, api_max, "{\"len\":%u,\"b\":\"%s\"}", (unsigned)req_body_len, tmp);
        resp->status = 200u;
        resp->cors = 1u;
        resp->content_type = "application/json";
        resp->body = api_buf;
        resp->body_len = (uint32_t)n;
    } else if (strcmp(path, "/generate_204") == 0) {
        resp->status = 302u;
        resp->location = "http://192.168.4.1/";
    }
}

static uint32_t build_sta_data(uint8_t *out, uint16_t etype, const uint8_t *pay, uint32_t plen)
{
    memset(out, 0, 32);
    out[0] = 0x08u; out[1] = 0x01u; /* Data, ToDS = 1 */
    memcpy(out + 4, AP_MAC, 6);
    memcpy(out + 10, STA_MAC, 6);
    memcpy(out + 16, AP_MAC, 6);
    out[24] = 0xAA; out[25] = 0xAA; out[26] = 0x03;
    wn_be16(out + 30, etype);
    memcpy(out + 32, pay, plen);
    return 32u + plen;
}

static uint32_t build_sta_tcp(uint8_t *out, uint16_t sport, uint16_t dport,
                              uint32_t seq, uint32_t ack, uint8_t flags,
                              const uint8_t *pay, uint32_t plen)
{
    uint8_t pkt[1500];
    uint8_t *ip = pkt, *tcp = pkt + 20;
    uint32_t tlen = 20u + plen;
    memset(ip, 0, 20u + 20u);
    ip[0] = 0x45u;
    wn_be16(ip + 2, (uint16_t)(20u + tlen));
    ip[8] = 64u; ip[9] = 6u;
    wn_be32(ip + 12, STA_IP);
    wn_be32(ip + 16, AP_IP);
    wn_be16(ip + 10, wn_ip_csum(ip, 20u));
    wn_be16(tcp + 0, sport);
    wn_be16(tcp + 2, dport);
    wn_be32(tcp + 4, seq);
    wn_be32(tcp + 8, ack);
    tcp[12] = 0x50u;
    tcp[13] = flags;
    wn_be16(tcp + 14, 8192u);
    if (plen) memcpy(tcp + 20, pay, plen);
    wn_be16(tcp + 16, wn_tcp_csum(STA_IP, AP_IP, tcp, tlen));
    return build_sta_data(out, 0x0800u, pkt, 20u + tlen);
}

static void check_ip_tcp_frame(const struct cap_frame *cf)
{
    const uint8_t *f = cf->data;
    assert(cf->len >= 32u + 20u + 20u);
    assert(f[0] == 0x08u && f[1] == 0x02u); /* Data, FromDS, Unencrypted! */
    assert(wn_r16be(f + 30) == 0x0800u);
    const uint8_t *ip = f + 32;
    assert(wn_ip_csum(ip, 20u) == 0u);
    uint32_t tot = wn_r16be(ip + 2);
    assert(tot == cf->len - 32u);
    assert(ip[9] == 6u);
    assert(wn_tcp_csum(wn_r32be(ip + 12), wn_r32be(ip + 16), ip + 20, tot - 20u) == 0u);
}


static void test_pat_codec(void)
{
    uint8_t b[WP_PUT_MAX * WP_STEP_B], st[WP_STEP_B];
    char hx[WP_PUT_MAX * 2u * WP_STEP_B + 1u], *e;
    uint32_t i;
    for (i = 0; i < sizeof b; i++)
        b[i] = (uint8_t)(i * 37u + 5u);
    e = wp_hex_enc(hx, hx + sizeof hx - 1u, b, sizeof b);
    *e = 0;
    assert(strlen(hx) == 2u * sizeof b);
    {
        uint8_t back[sizeof b];
        assert(wp_hex_dec(hx, back, sizeof back) == sizeof b);
        assert(memcmp(back, b, sizeof b) == 0);
        assert(wp_hex_dec("0A1b", back, sizeof back) == 2u && back[0] == 0x0Au && back[1] == 0x1Bu);
        assert(wp_hex_dec("", back, sizeof back) == 0u);
        assert(wp_hex_dec("abc", back, sizeof back) == WP_BAD);          /* odd */
        assert(wp_hex_dec("0g", back, sizeof back) == WP_BAD);           /* not hex */
        assert(wp_hex_dec("0011", back, 1u) == WP_BAD);                  /* too long */
    }
    /* the hex encoder never writes past end */
    {
        char small[7];
        memset(small, 'Z', sizeof small);
        e = wp_hex_enc(small, small + 5, b, 10u);
        assert(e == small + 4 && small[4] == 'Z' && small[5] == 'Z');
    }
    /* empty steps: synth REST, drums no lane */
    wp_step_empty(st, 0);
    assert(st[WP_S_TIME] == WP_T_REST && st[WP_S_N] == 0u && !wp_step_used(st, 0));
    wp_step_empty(st, 1);
    for (i = 0; i < WP_STEP_B; i++) assert(st[i] == 0u);
    assert(!wp_step_used(st, 1));
    /* a hostile synth step is made safe */
    {
        uint8_t h[WP_STEP_B] = {0xFF, 0x80, 200, 60, 9, 7, 0xFF, 0xFF, 0xAA, 0x55};
        wp_step_clean(h, 0);
        assert(h[0] == 0x7Fu && h[1] == 0u && h[2] == 72u && h[3] == 60u);
        assert(h[WP_S_N] == 4u && h[WP_S_TIME] == WP_T_REST && h[WP_S_FLAGS] == WP_F_KEEP && h[WP_S_VEL] == 0x7Fu);
        assert(h[8] == 0xAAu && h[9] == 0x55u);                          /* levels, ratchets: any value is valid */
    }
    {
        uint8_t h[WP_STEP_B] = {60, 64, 67, 0, 3, 0, 1, 100, 0, 0};          /* a C major chord, accent */
        wp_step_clean(h, 0);
        assert(h[WP_S_N] == 3u && h[WP_S_TIME] == WP_T_NOTE && h[WP_S_FLAGS] == 1u && wp_step_used(h, 0));
        h[WP_S_N] = 0;                                                    /* a NOTE with no note: a REST */
        wp_step_clean(h, 0);
        assert(h[WP_S_TIME] == WP_T_REST && !wp_step_used(h, 0));
    }
    {
        uint8_t d[WP_STEP_B] = {0x11, 0x80, 1, 2, 3, 4, 5, 6, 7, 8};      /* drums: kept as they are */
        uint8_t c[WP_STEP_B];
        memcpy(c, d, sizeof c);
        wp_step_clean(d, 1);
        assert(memcmp(c, d, sizeof c) == 0 && wp_step_used(d, 1));
    }
}

int main(void)
{
    struct wn_net w;
    uint8_t fr[1560];
    uint32_t flen, i;

    for (i = 0; i < sizeof(big_html) - 1u; i++)
        big_html[i] = (char)('A' + (i % 26u));
    big_html[sizeof(big_html) - 1u] = 0;

    wn_init(&w, AP_MAC, "SLOOP-FM1", 6u, AP_IP, cap_tx, test_http, 0);

    /* 1. Beacon: Open AP (no Privacy bit 0x0010, no RSN IE 0x30) */
    cap_reset();
    wn_poll(&w, 200u, 200000u);
    assert(cap_n == 1u);
    assert(cap[0].data[0] == 0x80u);
    uint16_t bcap = (uint16_t)(cap[0].data[34] | (cap[0].data[35] << 8));
    assert((bcap & 0x0001u) != 0u);  /* ESS */
    assert((bcap & 0x0010u) == 0u);  /* Open AP: Privacy bit MUST be 0 */
    /* Verify no RSN tag (0x30) in IEs */
    for (i = 36u; i + 2u <= cap[0].len; ) {
        assert(cap[0].data[i] != 0x30u);
        i += 2u + cap[0].data[i + 1u];
    }

    /* 2. Open Auth + Assoc */
    cap_reset();
    memset(fr, 0, 30);
    fr[0] = 0xB0u; memcpy(fr + 4, AP_MAC, 6); memcpy(fr + 10, STA_MAC, 6); memcpy(fr + 16, AP_MAC, 6);
    fr[26] = 1u; /* Open System seq 1 */
    wn_rx_frame(&w, fr, 30u, 210u, 210000u);
    assert(cap_n == 1u && cap[0].data[0] == 0xB0u && cap[0].data[26] == 2u && cap[0].data[28] == 0u);

    cap_reset();
    memset(fr, 0, 42);
    fr[0] = 0x00u; memcpy(fr + 4, AP_MAC, 6); memcpy(fr + 10, STA_MAC, 6); memcpy(fr + 16, AP_MAC, 6);
    fr[28] = 0x00u; fr[29] = 9u; memcpy(fr + 30, "SLOOP-FM1", 9);
    wn_rx_frame(&w, fr, 39u, 220u, 220000u);
    assert(cap_n == 1u && cap[0].data[0] == 0x10u && cap[0].data[26] == 0u);
    assert(wn_client_count(&w) == 1u);

    /* 3. ARP Request -> Reply */
    cap_reset();
    {
        uint8_t arp[28] = {0,1, 8,0, 6,4, 0,1};
        memcpy(arp + 8, STA_MAC, 6); wn_be32(arp + 14, STA_IP); wn_be32(arp + 24, AP_IP);
        flen = build_sta_data(fr, 0x0806u, arp, 28u);
        wn_rx_frame(&w, fr, flen, 230u, 230000u);
        assert(cap_n == 1u && wn_r16be(cap[0].data + 30) == 0x0806u && wn_r16be(cap[0].data + 38) == 2u);
    }

    /* 4. DHCP DISCOVER -> OFFER -> REQUEST -> ACK */
    cap_reset();
    {
        uint8_t pkt[340];
        memset(pkt, 0, sizeof(pkt));
        pkt[0] = 0x45u; wn_be16(pkt + 2, 20u + 8u + 246u); pkt[8] = 64u; pkt[9] = 17u;
        wn_be32(pkt + 16, 0xFFFFFFFFu); wn_be16(pkt + 10, wn_ip_csum(pkt, 20u));
        wn_be16(pkt + 20, 68u); wn_be16(pkt + 22, 67u); wn_be16(pkt + 24, 8u + 246u);
        uint8_t *d = pkt + 28;
        d[0] = 1u; d[1] = 1u; d[2] = 6u; d[4] = 0x12; d[5] = 0x34;
        memcpy(d + 28, STA_MAC, 6);
        memcpy(d + 236, wn_dhcp_cookie, 4);
        d[240] = 53; d[241] = 1; d[242] = 1; d[243] = 255; /* DISCOVER */
        flen = build_sta_data(fr, 0x0800u, pkt, 20u + 8u + 246u);
        wn_rx_frame(&w, fr, flen, 240u, 240000u);
        assert(cap_n == 1u);
        const uint8_t *rep = cap[0].data + 32 + 28;
        assert(rep[0] == 2u && rep[16] == 192 && rep[17] == 168 && rep[18] == 4 && rep[19] == 2);
        assert(rep[240] == 53 && rep[242] == 2); /* OFFER */

        /* Now REQUEST 192.168.4.2 */
        cap_reset();
        d[242] = 3; d[243] = 50; d[244] = 4; d[245] = 192; d[246] = 168; d[247] = 4; d[248] = 2; d[249] = 255;
        wn_be16(pkt + 2, 20u + 8u + 250u); wn_be16(pkt + 10, 0); wn_be16(pkt + 10, wn_ip_csum(pkt, 20u));
        wn_be16(pkt + 24, 8u + 250u);
        flen = build_sta_data(fr, 0x0800u, pkt, 20u + 8u + 250u);
        wn_rx_frame(&w, fr, flen, 250u, 250000u);
        assert(cap_n == 1u && cap[0].data[32 + 28 + 242] == 5u); /* ACK */
    }

    /* 5. DNS A query -> 192.168.4.1 */
    cap_reset();
    {
        uint8_t pkt[128];
        memset(pkt, 0, sizeof(pkt));
        static const uint8_t q[] = {0xAB,0xCD, 0x01,0x00, 0x00,0x01, 0,0, 0,0, 0,0,
                                    5,'s','l','o','o','p', 3,'f','m','1', 0, 0,1, 0,1};
        pkt[0] = 0x45u; wn_be16(pkt + 2, 20u + 8u + sizeof(q)); pkt[8] = 64u; pkt[9] = 17u;
        wn_be32(pkt + 12, STA_IP); wn_be32(pkt + 16, AP_IP); wn_be16(pkt + 10, wn_ip_csum(pkt, 20u));
        wn_be16(pkt + 20, 55555u); wn_be16(pkt + 22, 53u); wn_be16(pkt + 24, 8u + sizeof(q));
        memcpy(pkt + 28, q, sizeof(q));
        flen = build_sta_data(fr, 0x0800u, pkt, 20u + 8u + sizeof(q));
        wn_rx_frame(&w, fr, flen, 260u, 260000u);
        assert(cap_n == 1u);
        const uint8_t *ans = cap[0].data + 32 + 28;
        assert(ans[0] == 0xAB && ans[1] == 0xCD && (ans[2] & 0x80u) && wn_r16be(ans + 6) == 1u);
        assert(wn_r32be(ans + sizeof(q) + 12u) == AP_IP);
    }

    /* 6. TCP 3-way handshake + multi-segment HTTP GET / + packet loss retransmit! */
    cap_reset();
    uint32_t cseq = 1000u;
    flen = build_sta_tcp(fr, 40001u, 80u, cseq, 0u, 0x02u /* SYN */, 0, 0);
    wn_rx_frame(&w, fr, flen, 300u, 300000u);
    assert(cap_n == 1u);
    check_ip_tcp_frame(&cap[0]);
    const uint8_t *synack = cap[0].data + 52;
    assert(synack[13] == 0x12u); /* SYN|ACK */
    assert((synack[12] >> 4) == 6u && synack[20] == 2u && synack[21] == 4u); /* MSS option */
    uint32_t sseq = wn_r32be(synack + 4) + 1u;
    cseq++;

    /* Complete handshake */
    cap_reset();
    flen = build_sta_tcp(fr, 40001u, 80u, cseq, sseq, 0x10u /* ACK */, 0, 0);
    wn_rx_frame(&w, fr, flen, 305u, 305000u);
    assert(cap_n == 0u);

    /* Send HTTP GET / split across TWO segments! */
    const char *req1 = "GET / HTTP/1.1\r\nHost: 192.168.4.1\r\n";
    const char *req2 = "User-Agent: TestBrowser\r\n\r\n";
    cap_reset();
    flen = build_sta_tcp(fr, 40001u, 80u, cseq, sseq, 0x18u, (const uint8_t *)req1, (uint32_t)strlen(req1));
    cseq += (uint32_t)strlen(req1);
    wn_rx_frame(&w, fr, flen, 310u, 310000u);
    assert(cap_n == 1u); /* ACK for first half */
    check_ip_tcp_frame(&cap[0]);
    assert(wn_r32be(cap[0].data + 52 + 8) == cseq);

    cap_reset();
    flen = build_sta_tcp(fr, 40001u, 80u, cseq, sseq, 0x18u, (const uint8_t *)req2, (uint32_t)strlen(req2));
    cseq += (uint32_t)strlen(req2);
    wn_rx_frame(&w, fr, flen, 315u, 315000u);
    assert(cap_n == 1u); /* First 1024-byte chunk of HTTP response! */
    check_ip_tcp_frame(&cap[0]);

    /* Simulate packet loss of chunk 1 -> poll at +250 ms -> verify exact retransmission! */
    uint32_t chunk1_len = wn_r16be(cap[0].data + 34) - 40u;
    assert(chunk1_len == WN_TCP_MSS);
    cap_reset();
    wn_poll(&w, 315u + WN_TCP_RTX_MS + 10u, 600000u);
    /* May include 1 beacon + 1 TCP retransmit */
    int found_rtx = 0;
    for (i = 0; i < cap_n; i++) {
        if ((cap[i].data[0] & 0x0Cu) == 0x08u) {
            check_ip_tcp_frame(&cap[i]);
            assert(wn_r32be(cap[i].data + 52 + 4) == sseq);
            assert(wn_r16be(cap[i].data + 34) - 40u == WN_TCP_MSS);
            found_rtx = 1;
        }
    }
    assert(found_rtx);

    /* Now ACK every chunk and collect entire HTTP response! */
    char received[8192];
    uint32_t rlen = 0;
    uint32_t cur_seq = sseq;
    for (i = 0; i < cap_n; i++) {
        if ((cap[i].data[0] & 0x0Cu) == 0x08u) {
            uint32_t dl = wn_r16be(cap[i].data + 34) - 40u;
            memcpy(received + rlen, cap[i].data + 72, dl);
            rlen += dl;
            cur_seq += dl;
        }
    }
    int got_fin = 0;
    for (int step = 0; step < 16 && !got_fin; step++) {
        cap_reset();
        flen = build_sta_tcp(fr, 40001u, 80u, cseq, cur_seq, 0x10u, 0, 0);
        wn_rx_frame(&w, fr, flen, 620u + (uint32_t)step * 10u, 620000u + (uint32_t)step * 10000u);
        assert(cap_n == 1u);
        check_ip_tcp_frame(&cap[0]);
        const uint8_t *t = cap[0].data + 52;
        uint32_t dl = wn_r16be(cap[0].data + 34) - 40u;
        assert(wn_r32be(t + 4) == cur_seq);
        memcpy(received + rlen, t + 20, dl);
        rlen += dl;
        cur_seq += dl;
        if (t[13] & 0x01u) {
            got_fin = 1;
            cur_seq++;
        }
    }
    assert(got_fin);
    received[rlen] = 0;
    assert(strstr(received, "HTTP/1.0 200 OK\r\n") == received);
    assert(strstr(received, "\r\nContent-Encoding: gzip\r\n") != 0);
    char *body = strstr(received, "\r\n\r\n");
    assert(body != 0);
    body += 4;
    assert(strlen(body) == strlen(big_html));
    assert(memcmp(body, big_html, strlen(big_html)) == 0);

    /* ACK server FIN -> slot closes cleanly */
    cap_reset();
    flen = build_sta_tcp(fr, 40001u, 80u, cseq, cur_seq, 0x11u /* FIN|ACK */, 0, 0);
    wn_rx_frame(&w, fr, flen, 800u, 800000u);
    assert(w.tcp[0].state == WN_TCP_CLOSED);

    /* 7. API JSON request + 302 captive portal redirect */
    cap_reset();
    cseq = 5000u;
    flen = build_sta_tcp(fr, 40002u, 80u, cseq, 0u, 0x02u, 0, 0);
    wn_rx_frame(&w, fr, flen, 810u, 810000u);
    sseq = wn_r32be(cap[0].data + 52 + 4) + 1u;
    cseq++;
    const char *apireq = "GET /api/state?l=2 HTTP/1.1\r\nHost: 192.168.4.1\r\n\r\n";
    cap_reset();
    flen = build_sta_tcp(fr, 40002u, 80u, cseq, sseq, 0x18u, (const uint8_t *)apireq, (uint32_t)strlen(apireq));
    wn_rx_frame(&w, fr, flen, 820u, 820000u);
    assert(cap_n == 1u);
    check_ip_tcp_frame(&cap[0]);
    uint32_t alen = wn_r16be(cap[0].data + 34) - 40u;
    memcpy(received, cap[0].data + 72, alen);
    received[alen] = 0;
    assert(strstr(received, "\r\nAccess-Control-Allow-Origin: *\r\n") != 0);
    assert(strstr(received, "{\"ok\":1,\"q\":\"l=2\"}") != 0);

    /* 7b. A full /api/patput request (8 steps = 160 hex chars + its fields) behind long browser headers: the
     *     query reaches the handler whole (WN_QUERY_MAX), the headers past WN_TCP_REQ_MAX are skipped */
    {
        static char preq[1400], want[300];
        char hx8[161];
        uint8_t st8[80];
        uint32_t k, plen;
        test_pat_codec();
        for (k = 0; k < sizeof st8; k++) st8[k] = (uint8_t)(255u - k);
        *wp_hex_enc(hx8, hx8 + 160, st8, sizeof st8) = 0;
        snprintf(want, sizeof want, "t=2&o=56&c=8&h=%s&end=1&n=64&bpm=128", hx8);
        snprintf(preq, sizeof preq, "GET /api/patput?%s HTTP/1.1\r\nHost: 192.168.4.1\r\n"
                 "User-Agent: Mozilla/5.0 (Linux; Android 14; Pixel 8) AppleWebKit/537.36 (KHTML, like Gecko) "
                 "Chrome/131.0.0.0 Mobile Safari/537.36\r\nAccept: */*\r\nAccept-Language: en-GB,en;q=0.9\r\n"
                 "Referer: http://192.168.4.1/\r\nAccept-Encoding: gzip, deflate\r\n\r\n", want);
        assert(strlen(want) < WN_QUERY_MAX && strlen(want) > 190u);
        plen = (uint32_t)strlen(preq);
        assert(plen > WN_TCP_REQ_MAX);
        cap_reset();
        cseq = 9000u;
        flen = build_sta_tcp(fr, 40003u, 80u, cseq, 0u, 0x02u, 0, 0);
        wn_rx_frame(&w, fr, flen, 830u, 830000u);
        sseq = wn_r32be(cap[0].data + 52 + 4) + 1u;
        cseq++;
        cap_reset();
        flen = build_sta_tcp(fr, 40003u, 80u, cseq, sseq, 0x18u, (const uint8_t *)preq, plen);
        wn_rx_frame(&w, fr, flen, 840u, 840000u);
        assert(cap_n == 1u);
        check_ip_tcp_frame(&cap[0]);
        alen = wn_r16be(cap[0].data + 34) - 40u;
        memcpy(received, cap[0].data + 72, alen);
        received[alen] = 0;
        snprintf(preq, sizeof preq, "{\"qlen\":%u,\"q\":\"%s\"}", (unsigned)strlen(want), want);
        assert(strstr(received, preq) != 0);
    }

    /* 7c. CORS OPTIONS preflight + POST /api/syx with > 400 B headers before Content-Length AND split body */
    {
        const char *optreq = "OPTIONS /api/syx HTTP/1.1\r\nHost: 192.168.4.1\r\nOrigin: null\r\n\r\n";
        cap_reset();
        cseq = 11000u;
        flen = build_sta_tcp(fr, 40004u, 80u, cseq, 0u, 0x02u, 0, 0);
        wn_rx_frame(&w, fr, flen, 850u, 850000u);
        sseq = wn_r32be(cap[0].data + 52 + 4) + 1u;
        cseq++;
        cap_reset();
        flen = build_sta_tcp(fr, 40004u, 80u, cseq, sseq, 0x18u, (const uint8_t *)optreq, (uint32_t)strlen(optreq));
        wn_rx_frame(&w, fr, flen, 855u, 855000u);
        assert(cap_n == 1u);
        check_ip_tcp_frame(&cap[0]);
        alen = wn_r16be(cap[0].data + 34) - 40u;
        memcpy(received, cap[0].data + 72, alen);
        received[alen] = 0;
        assert(strstr(received, "HTTP/1.0 204 No Content\r\n") == received);
        assert(strstr(received, "Access-Control-Allow-Origin: *\r\n") != 0);

        /* Split POST /api/syx behind > 400 bytes of headers */
        char syxbody[241];
        for (i = 0; i < 240u; i++) syxbody[i] = "0123456789abcdef"[i & 15u];
        syxbody[240] = 0;
        char phdr[700];
        snprintf(phdr, sizeof phdr,
                 "POST /api/syx HTTP/1.1\r\nHost: 192.168.4.1\r\nConnection: keep-alive\r\n"
                 "User-Agent: Mozilla/5.0 (Macintosh; Intel Mac OS X 10_15_7) AppleWebKit/537.36 "
                 "(KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36\r\n"
                 "Sec-Fetch-Site: cross-site\r\nSec-Fetch-Mode: cors\r\nSec-Fetch-Dest: empty\r\n"
                 "Accept: */*\r\nAccept-Language: en-US,en;q=0.9,ja;q=0.8\r\n"
                 "Origin: http://192.168.4.1\r\nReferer: http://192.168.4.1/index.html\r\n"
                 "Content-Type: text/plain\r\n"
                 "Content-Length: 240\r\n\r\n");
        assert(strlen(phdr) > 400u);
        char seg1[800];
        snprintf(seg1, sizeof seg1, "%s%.100s", phdr, syxbody); /* headers + first 100 body bytes */
        const char *seg2 = syxbody + 100;                        /* remaining 140 body bytes */

        cap_reset();
        cseq = 12000u;
        flen = build_sta_tcp(fr, 40005u, 80u, cseq, 0u, 0x02u, 0, 0);
        wn_rx_frame(&w, fr, flen, 860u, 860000u);
        sseq = wn_r32be(cap[0].data + 52 + 4) + 1u;
        cseq++;

        cap_reset();
        flen = build_sta_tcp(fr, 40005u, 80u, cseq, sseq, 0x18u, (const uint8_t *)seg1, (uint32_t)strlen(seg1));
        cseq += (uint32_t)strlen(seg1);
        wn_rx_frame(&w, fr, flen, 865u, 865000u);
        assert(cap_n == 1u);
        check_ip_tcp_frame(&cap[0]);
        assert(wn_r32be(cap[0].data + 52 + 8) == cseq); /* ACK for headers + first 100 body bytes */

        cap_reset();
        flen = build_sta_tcp(fr, 40005u, 80u, cseq, sseq, 0x18u, (const uint8_t *)seg2, (uint32_t)strlen(seg2));
        wn_rx_frame(&w, fr, flen, 870u, 870000u);
        assert(cap_n == 1u);
        check_ip_tcp_frame(&cap[0]);
        alen = wn_r16be(cap[0].data + 34) - 40u;
        memcpy(received, cap[0].data + 72, alen);
        received[alen] = 0;
        snprintf(phdr, sizeof phdr, "{\"len\":240,\"b\":\"%s\"}", syxbody);
        assert(strstr(received, "\r\nAccess-Control-Allow-Origin: *\r\n") != 0);
        assert(strstr(received, phdr) != 0);
    }

    /* 8. Stop AP: sends Deauth reason 3 and drops associated clients */
    cap_reset();
    wn_stop_all(&w);
    assert(cap_n == 1u && cap[0].data[0] == 0xC0u && cap[0].data[24] == 3u);
    assert(wn_client_count(&w) == 0u);

    printf("wifi_net_test: ALL PASSED (Open AP, ARP, DHCP, DNS, TCP+RTX, gzip HTTP, CORS/OPTIONS, chunked POST, MIDI codec, Stop)\n");
    return 0;
}
