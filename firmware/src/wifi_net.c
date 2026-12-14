/* SPDX-License-Identifier: GPL-3.0-only OR MPL-2.0
 * Clean-room Open Wi-Fi AP + ARP + DHCP + DNS + ICMP + Mini-TCP + HTTP/1.0 stack for SLOOP on FM-1.
 * 802.11 AP framing and DHCP server adapted from fm1-base / Optimist (Copyright (C) 2026 Henri David). */
#ifndef SLOOP_WIFI_NET_C
#define SLOOP_WIFI_NET_C

#include <stdint.h>
#ifndef __PI32V2__
#include <string.h>
#endif

#define WN_CLIENTS      4u
#define WN_DHCP_LEASES  4u
#define WN_ARP_ENTRIES  8u
#define WN_TCP_CONNS    4u
#define WN_TCP_MSS      1024u
#define WN_TCP_REQ_MAX  320u   /* the request line + as many header bytes as fit (the rest is skipped) */
#define WN_TCP_API_MAX  1280u
#define WN_QUERY_MAX    256u   /* a query string (/api/patput carries 8 steps: 160 hex chars + its fields) */
#define WN_TCP_HDR_MAX  256u
#define WN_FRAME_MAX    1560u
#define WN_BEACON_MS    102u
#define WN_STRAY_MS     1000u
#define WN_TCP_RTX_MS   220u
#define WN_TCP_MAX_RTX  7u
#define WN_TCP_IDLE_MS  4500u

enum { WN_CL_NONE = 0, WN_CL_AUTH = 1, WN_CL_ASSOC = 2 };
enum { WN_TCP_CLOSED = 0, WN_TCP_SYN_RCVD, WN_TCP_ESTAB, WN_TCP_FIN_WAIT };

struct wn_http_resp {
    uint16_t status;             /* 200, 302, 404 */
    uint8_t gzip;                /* 1 = Content-Encoding: gzip */
    uint8_t cors;                /* 1 = Access-Control-Allow-Origin: * */
    const char *content_type;    /* e.g. "text/html; charset=utf-8" or "application/json" */
    const char *location;        /* for 302 redirects (else 0) */
    const char *body;            /* pointer to static flash data or conn->api_buf */
    uint32_t body_len;
};

struct wn_client {
    uint8_t mac[6];
    uint8_t state;
    uint8_t aid;
    uint32_t last_ms;
};

struct wn_lease {
    uint8_t used;
    uint8_t mac[6];
    uint8_t pad;
};

struct wn_arp {
    uint32_t ip;
    uint8_t mac[6];
    uint8_t valid;
    uint8_t pad;
};

struct wn_tcp {
    uint8_t state;
    uint8_t rtx_cnt;
    uint8_t req_done;
    uint8_t fin_sent;
    uint8_t hdr_done;
    uint8_t is_post;
    uint8_t cl_pos;
    uint8_t cl_state;
    uint8_t cl_over;
    uint16_t post_len;
    uint16_t post_got;
    uint8_t peer_mac[6];
    uint16_t peer_port;
    uint32_t peer_ip;
    uint32_t rcv_nxt;
    uint32_t snd_una;
    uint32_t snd_nxt;
    uint16_t mss;
    uint16_t req_len;
    uint32_t crlf;               /* last 4 bytes seen, detects \r\n\r\n across segments */
    uint32_t t_rtx;
    uint32_t t_act;
    /* Response stream: resp_hdr[0..hdr_len) followed by body[0..body_len) */
    uint32_t resp_seq0;          /* TCP seq number of byte 0 of response */
    uint32_t resp_hdr_len;
    uint32_t resp_body_len;
    const char *resp_body;
    char resp_hdr[WN_TCP_HDR_MAX];
    char req_buf[WN_TCP_REQ_MAX];
    char api_buf[WN_TCP_API_MAX];
};

struct wn_net {
    uint8_t mac[6];
    uint8_t ch;
    uint8_t ssid_len;
    uint8_t ssid[32];
    uint32_t ip;                 /* host byte order, e.g. 0xC0A80401 (192.168.4.1) */
    uint16_t mgmt_seq;
    uint16_t data_seq;
    uint32_t iss_seed;
    uint32_t t_beacon;
    uint32_t t_stray;
    struct wn_client cl[WN_CLIENTS];
    struct wn_lease leases[WN_DHCP_LEASES];
    struct wn_arp arp[WN_ARP_ENTRIES];
    struct wn_tcp tcp[WN_TCP_CONNS];
    /* Frame scratch built before calling tx_fn */
    uint8_t tx_buf[WN_FRAME_MAX];
    /* Callbacks (NOTE: for POST requests, req_body aliases api_buf, so http_fn must consume req_body BEFORE writing api_buf) */
    void (*tx_fn)(void *ctx, const uint8_t *frame, uint32_t len, uint32_t ack, uint32_t fast);
    void (*http_fn)(void *ctx, const char *path, const char *query, const char *req_body, uint32_t req_body_len,
                    char *api_buf, uint32_t api_max, struct wn_http_resp *resp);
    void *ctx;
    /* Counters */
    uint32_t n_beacon, n_rx, n_tx, n_dhcp, n_dns, n_http;
};

/* ---- Endian & Checksum helpers ---- */

static inline void wn_le16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static inline void wn_le64(uint8_t *p, uint64_t v)
{
    uint32_t i;
    for (i = 0; i < 8u; i++) p[i] = (uint8_t)(v >> (8u * i));
}
static inline void wn_be16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static inline void wn_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);  p[3] = (uint8_t)v;
}
static inline uint16_t wn_r16be(const uint8_t *p) { return (uint16_t)((uint16_t)p[0] << 8 | p[1]); }
static inline uint32_t wn_r32be(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static uint32_t wn_csum_add(uint32_t sum, const uint8_t *p, uint32_t len)
{
    while (len > 1u) {
        sum += (uint32_t)p[0] << 8 | p[1];
        p += 2;
        len -= 2u;
    }
    if (len)
        sum += (uint32_t)p[0] << 8;
    return sum;
}

static uint16_t wn_csum_fin(uint32_t sum)
{
    while (sum >> 16)
        sum = (sum & 0xFFFFu) + (sum >> 16);
    return (uint16_t)~sum;
}

static uint16_t wn_ip_csum(const uint8_t *p, uint32_t len)
{
    return wn_csum_fin(wn_csum_add(0, p, len));
}

static uint16_t wn_tcp_csum(uint32_t src_ip, uint32_t dst_ip, const uint8_t *tcp, uint32_t tcp_len)
{
    uint32_t sum = 0;
    sum += (src_ip >> 16) & 0xFFFFu;
    sum += src_ip & 0xFFFFu;
    sum += (dst_ip >> 16) & 0xFFFFu;
    sum += dst_ip & 0xFFFFu;
    sum += 6u; /* IPPROTO_TCP */
    sum += tcp_len;
    sum = wn_csum_add(sum, tcp, tcp_len);
    return wn_csum_fin(sum);
}

/* ---- 802.11 Open AP Framing ---- */

static const uint8_t wn_bcast[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
static const uint8_t wn_rates[10] = {0x01, 0x08, 0x82, 0x84, 0x8B, 0x96, 0x0C, 0x12, 0x18, 0x24};
static const uint8_t wn_ext_rates[6] = {0x32, 0x04, 0x30, 0x48, 0x60, 0x6C};

/* Open AP capability: ESS (0x0001) | Short Preamble (0x0020) | Short Slot (0x0400). NO Privacy bit! */
#define WN_CAP_OPEN 0x0421u

static void wn_send_raw(struct wn_net *w, uint32_t len, uint32_t ack, uint32_t fast)
{
    if (w->tx_fn && len > 0 && len <= WN_FRAME_MAX) {
        w->n_tx++;
        w->tx_fn(w->ctx, w->tx_buf, len, ack, fast);
    }
}

static void wn_mgmt_hdr(struct wn_net *w, uint8_t fc0, const uint8_t ra[6])
{
    uint16_t seq = w->mgmt_seq++;
    uint8_t *b = w->tx_buf;
    memset(b, 0, 24);
    b[0] = fc0;
    memcpy(b + 4, ra, 6);
    memcpy(b + 10, w->mac, 6);
    memcpy(b + 16, w->mac, 6);
    b[22] = (uint8_t)(seq << 4);
    b[23] = (uint8_t)(seq >> 4);
}

static uint32_t wn_data_hdr(struct wn_net *w, const uint8_t da[6], uint16_t etype)
{
    uint16_t seq = w->data_seq++;
    uint8_t *b = w->tx_buf;
    memset(b, 0, 32);
    b[0] = 0x08u;                /* Data */
    b[1] = 0x02u;                /* FromDS = 1, Protected = 0 (Open AP) */
    memcpy(b + 4, da, 6);        /* RA = DA */
    memcpy(b + 10, w->mac, 6);   /* TA = BSSID = AP */
    memcpy(b + 16, w->mac, 6);   /* SA = AP */
    b[22] = (uint8_t)(seq << 4);
    b[23] = (uint8_t)(seq >> 4);
    b[24] = 0xAAu; b[25] = 0xAAu; b[26] = 0x03u;
    b[27] = 0x00u; b[28] = 0x00u; b[29] = 0x00u;
    wn_be16(b + 30, etype);
    return 32u;
}

static uint32_t wn_build_info(struct wn_net *w, uint8_t fc0, const uint8_t ra[6], uint64_t tsf, int beacon)
{
    uint8_t *b = w->tx_buf;
    uint32_t off;
    wn_mgmt_hdr(w, fc0, ra);
    wn_le64(b + 24, tsf);
    wn_le16(b + 32, WN_BEACON_MS);
    wn_le16(b + 34, WN_CAP_OPEN);
    off = 36u;
    b[off++] = 0x00u;            /* Tag 0: SSID */
    b[off++] = w->ssid_len;
    memcpy(b + off, w->ssid, w->ssid_len);
    off += w->ssid_len;
    memcpy(b + off, wn_rates, sizeof(wn_rates));
    off += sizeof(wn_rates);
    b[off++] = 0x03u;            /* Tag 3: DS Channel */
    b[off++] = 0x01u;
    b[off++] = w->ch;
    if (beacon) {
        b[off++] = 0x05u;        /* Tag 5: TIM */
        b[off++] = 0x04u;
        b[off++] = 0x00u;
        b[off++] = 0x01u;
        b[off++] = 0x00u;
        b[off++] = 0x00u;
    }
    memcpy(b + off, wn_ext_rates, sizeof(wn_ext_rates));
    off += sizeof(wn_ext_rates);
    return off;
}

static void wn_send_deauth(struct wn_net *w, const uint8_t da[6], uint16_t reason)
{
    wn_mgmt_hdr(w, 0xC0u, da);
    wn_le16(w->tx_buf + 24, reason);
    wn_send_raw(w, 26u, 1u, 0u);
}

/* Match SSID tag: 0 = exact match, 1 = wildcard (probe), -1 = mismatch/missing */
static int wn_ssid_match(const struct wn_net *w, const uint8_t *ies, uint32_t len)
{
    uint32_t i = 0;
    while (i + 2u <= len) {
        uint8_t id = ies[i], tl = ies[i + 1u];
        if (i + 2u + tl > len)
            return -1;
        if (id == 0x00u) {
            if (tl == 0u)
                return 1;
            if (tl == w->ssid_len && memcmp(ies + i + 2u, w->ssid, tl) == 0)
                return 0;
            return -1;
        }
        i += 2u + tl;
    }
    return -1;
}

static struct wn_client *wn_find_client(struct wn_net *w, const uint8_t mac[6])
{
    uint32_t i;
    for (i = 0; i < WN_CLIENTS; i++)
        if (w->cl[i].state != WN_CL_NONE && memcmp(w->cl[i].mac, mac, 6) == 0)
            return &w->cl[i];
    return 0;
}

static struct wn_client *wn_add_client(struct wn_net *w, const uint8_t mac[6], uint32_t now_ms)
{
    struct wn_client *c = wn_find_client(w, mac);
    uint32_t i, oldest = 0;
    if (c) {
        c->last_ms = now_ms;
        return c;
    }
    for (i = 0; i < WN_CLIENTS; i++) {
        if (w->cl[i].state == WN_CL_NONE) {
            c = &w->cl[i];
            memcpy(c->mac, mac, 6);
            c->aid = (uint8_t)(i + 1u);
            c->last_ms = now_ms;
            return c;
        }
        if ((int32_t)(w->cl[i].last_ms - w->cl[oldest].last_ms) < 0)
            oldest = i;
    }
    /* Evict oldest client slot so a returning phone never gets locked out */
    c = &w->cl[oldest];
    memcpy(c->mac, mac, 6);
    c->aid = (uint8_t)(oldest + 1u);
    c->last_ms = now_ms;
    return c;
}

/* ---- ARP cache ---- */

static void wn_arp_learn(struct wn_net *w, uint32_t ip, const uint8_t mac[6])
{
    uint32_t i;
    if (!ip || (mac[0] & 1u))
        return;
    for (i = 0; i < WN_ARP_ENTRIES; i++) {
        if (w->arp[i].valid && w->arp[i].ip == ip) {
            memcpy(w->arp[i].mac, mac, 6);
            return;
        }
    }
    for (i = 0; i < WN_ARP_ENTRIES; i++) {
        if (!w->arp[i].valid) {
            w->arp[i].ip = ip;
            memcpy(w->arp[i].mac, mac, 6);
            w->arp[i].valid = 1;
            return;
        }
    }
    w->arp[0].ip = ip;
    memcpy(w->arp[0].mac, mac, 6);
    w->arp[0].valid = 1;
}

/* ---- IPv4 + UDP builder ---- */

static void wn_send_udp(struct wn_net *w, const uint8_t dst_mac[6], uint32_t dst_ip,
                        uint16_t src_port, uint16_t dst_port, const uint8_t *payload, uint32_t plen)
{
    uint32_t off;
    uint8_t *ip, *udp;
    if (32u + 20u + 8u + plen > WN_FRAME_MAX)
        return;
    off = wn_data_hdr(w, dst_mac, 0x0800u);
    ip = w->tx_buf + off;
    memset(ip, 0, 20);
    ip[0] = 0x45u;
    wn_be16(ip + 2, (uint16_t)(20u + 8u + plen));
    wn_be16(ip + 4, w->data_seq);
    wn_be16(ip + 6, 0x4000u);
    ip[8] = 64u;
    ip[9] = 17u;
    wn_be32(ip + 12, w->ip);
    wn_be32(ip + 16, dst_ip);
    wn_be16(ip + 10, wn_ip_csum(ip, 20u));
    udp = ip + 20;
    wn_be16(udp + 0, src_port);
    wn_be16(udp + 2, dst_port);
    wn_be16(udp + 4, (uint16_t)(8u + plen));
    wn_be16(udp + 6, 0u);
    if (plen)
        memcpy(udp + 8, payload, plen);
    wn_send_raw(w, off + 28u + plen, (dst_mac[0] & 1u) ? 0u : 1u, (dst_mac[0] & 1u) ? 0u : 1u);
}

/* ---- DHCP Server (UDP 67 -> 68) ---- */

static const uint8_t wn_dhcp_cookie[4] = {0x63, 0x82, 0x53, 0x63};

static int wn_dhcp_find(const struct wn_net *w, const uint8_t mac[6])
{
    uint32_t i;
    for (i = 0; i < WN_DHCP_LEASES; i++)
        if (w->leases[i].used && memcmp(w->leases[i].mac, mac, 6) == 0)
            return (int)i;
    return -1;
}

static int wn_dhcp_alloc(struct wn_net *w, const uint8_t mac[6], int pref)
{
    int li = wn_dhcp_find(w, mac);
    uint32_t i;
    if (li >= 0)
        return li;
    if (pref >= 0 && pref < (int)WN_DHCP_LEASES && !w->leases[pref].used) {
        w->leases[pref].used = 1;
        memcpy(w->leases[pref].mac, mac, 6);
        return pref;
    }
    for (i = 0; i < WN_DHCP_LEASES; i++) {
        if (!w->leases[i].used) {
            w->leases[i].used = 1;
            memcpy(w->leases[i].mac, mac, 6);
            return (int)i;
        }
    }
    /* Recycle slot 0 if full */
    w->leases[0].used = 1;
    memcpy(w->leases[0].mac, mac, 6);
    return 0;
}

static void wn_rx_dhcp(struct wn_net *w, const uint8_t *src_mac, const uint8_t *msg, uint32_t len)
{
    uint8_t rep[300], srv[4], mask[4] = {255, 255, 255, 0}, req_ip[4], yi[4];
    uint32_t i = 240u, o, yi32;
    uint8_t mtype = 0, rtype = 0;
    int have_req = 0, li = -1, pref = -1;
    const uint8_t *dst_mac;
    if (len < 240u || msg[0] != 1u || msg[1] != 1u || msg[2] != 6u)
        return;
    if (memcmp(msg + 236, wn_dhcp_cookie, 4) != 0)
        return;
    wn_be32(srv, w->ip);
    while (i < len) {
        uint8_t tag = msg[i];
        if (tag == 255u) break;
        if (tag == 0u) { i++; continue; }
        if (i + 1u >= len || i + 2u + msg[i + 1u] > len) break;
        if (tag == 53u && msg[i + 1u] == 1u) mtype = msg[i + 2u];
        if (tag == 50u && msg[i + 1u] == 4u) { memcpy(req_ip, msg + i + 2u, 4); have_req = 1; }
        i += 2u + msg[i + 1u];
    }
    if (!have_req)
        memcpy(req_ip, msg + 12, 4);
    if (req_ip[0] == srv[0] && req_ip[1] == srv[1] && req_ip[2] == srv[2] &&
        req_ip[3] >= 2u && req_ip[3] < 2u + WN_DHCP_LEASES)
        pref = (int)(req_ip[3] - 2u);

    if (mtype == 1u) {           /* DISCOVER -> OFFER */
        li = wn_dhcp_alloc(w, msg + 28, pref);
        rtype = 2u;
    } else if (mtype == 3u) {    /* REQUEST -> ACK or NAK */
        li = wn_dhcp_find(w, msg + 28);
        if (li < 0 && pref >= 0 && !w->leases[pref].used)
            li = wn_dhcp_alloc(w, msg + 28, pref);
        if (li >= 0) {
            memcpy(yi, srv, 4);
            yi[3] = (uint8_t)(li + 2u);
            if (!have_req && (req_ip[0] == 0 && req_ip[1] == 0 && req_ip[2] == 0 && req_ip[3] == 0))
                rtype = 5u;
            else if (memcmp(req_ip, yi, 4) == 0)
                rtype = 5u;
            else {
                li = -1;
                rtype = 6u;      /* NAK so client asks for our subnet */
            }
        } else {
            rtype = 6u;
        }
    } else if (mtype == 7u) {    /* RELEASE */
        li = wn_dhcp_find(w, msg + 28);
        if (li >= 0)
            w->leases[li].used = 0;
        return;
    } else {
        return;
    }

    memset(rep, 0, sizeof(rep));
    rep[0] = 2u; rep[1] = 1u; rep[2] = 6u;
    memcpy(rep + 4, msg + 4, 4);
    memcpy(rep + 10, msg + 10, 2);
    if (li >= 0) {
        memcpy(yi, srv, 4);
        yi[3] = (uint8_t)(li + 2u);
        memcpy(rep + 16, yi, 4);
        yi32 = wn_r32be(yi);
        wn_arp_learn(w, yi32, msg + 28);
    }
    memcpy(rep + 20, srv, 4);
    memcpy(rep + 28, msg + 28, 16);
    memcpy(rep + 236, wn_dhcp_cookie, 4);
    o = 240u;
    rep[o++] = 53u; rep[o++] = 1u; rep[o++] = rtype;
    rep[o++] = 54u; rep[o++] = 4u; memcpy(rep + o, srv, 4); o += 4u;
    if (rtype != 6u) {
        rep[o++] = 51u; rep[o++] = 4u; rep[o++] = 0; rep[o++] = 0; rep[o++] = 0x0Eu; rep[o++] = 0x10u; /* 3600s */
        rep[o++] = 1u;  rep[o++] = 4u; memcpy(rep + o, mask, 4); o += 4u;
        rep[o++] = 3u;  rep[o++] = 4u; memcpy(rep + o, srv, 4);  o += 4u;
        rep[o++] = 6u;  rep[o++] = 4u; memcpy(rep + o, srv, 4);  o += 4u;
    }
    rep[o++] = 255u;
    w->n_dhcp++;
    /* Unicast to client's MAC unless broadcast flag set (more reliable over 802.11 due to ACK) */
    dst_mac = (msg[10] & 0x80u) ? wn_bcast : src_mac;
    wn_send_udp(w, dst_mac, 0xFFFFFFFFu, 67u, 68u, rep, 300u);
}

/* ---- Minimal Local / Captive-Portal DNS Responder (UDP 53) ---- */

static void wn_rx_dns(struct wn_net *w, const uint8_t *src_mac, uint32_t src_ip, uint16_t src_port,
                      const uint8_t *dns, uint32_t len)
{
    uint8_t rep[320];
    uint32_t pos = 12u, qend, o;
    uint16_t qtype, qclass;
    if (len < 17u || len > 256u)
        return;
    if (dns[2] & 0x80u)          /* ignore responses */
        return;
    if (wn_r16be(dns + 4) < 1u)  /* QDCOUNT must be >= 1 */
        return;
    /* Walk QNAME labels safely */
    while (pos < len) {
        uint8_t l = dns[pos++];
        if (l == 0u) break;
        if ((l & 0xC0u) || pos + l > len)
            return;
        pos += l;
    }
    if (pos + 4u > len)
        return;
    qtype = wn_r16be(dns + pos);
    qclass = wn_r16be(dns + pos + 2u);
    qend = pos + 4u;
    if (qend + 16u > sizeof(rep))
        return;

    memcpy(rep, dns, qend);
    rep[2] = 0x84u;              /* QR=1, AA=1 */
    rep[3] = 0x00u;              /* NOERROR */
    wn_be16(rep + 4, 1u);        /* QDCOUNT = 1 */
    wn_be16(rep + 8, 0u);        /* NSCOUNT = 0 */
    wn_be16(rep + 10, 0u);       /* ARCOUNT = 0 */
    o = qend;
    if ((qtype == 1u || qtype == 255u) && qclass == 1u) {
        wn_be16(rep + 6, 1u);    /* ANCOUNT = 1 */
        rep[o++] = 0xC0u; rep[o++] = 0x0Cu; /* name pointer to QNAME */
        wn_be16(rep + o, 1u);  o += 2u;     /* TYPE A */
        wn_be16(rep + o, 1u);  o += 2u;     /* CLASS IN */
        wn_be32(rep + o, 30u); o += 4u;     /* TTL 30s */
        wn_be16(rep + o, 4u);  o += 2u;     /* RDLENGTH 4 */
        wn_be32(rep + o, w->ip); o += 4u;   /* 192.168.4.1 */
    } else {
        wn_be16(rep + 6, 0u);    /* ANCOUNT = 0 (fast negative answer for AAAA etc.) */
    }
    w->n_dns++;
    wn_send_udp(w, src_mac, src_ip, 53u, src_port, rep, o);
}

/* ---- Mini-TCP + HTTP/1.0 Server (Port 80) ---- */

static char *wn_put_str(char *d, char *end, const char *s)
{
    while (*s && d < end)
        *d++ = *s++;
    return d;
}

static char *wn_put_u32(char *d, char *end, uint32_t v)
{
    char t[12];
    uint32_t n = 0;
    do { t[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n && d < end)
        *d++ = t[--n];
    return d;
}

static void wn_tcp_send_seg(struct wn_net *w, const uint8_t dst_mac[6], uint32_t dst_ip,
                            uint16_t dst_port, uint32_t seq, uint32_t ack, uint8_t flags,
                            const uint8_t *opt, uint32_t opt_len,
                            const uint8_t *data, uint32_t data_len)
{
    uint32_t off, tcp_hdr_len = 20u + opt_len, tcp_len = tcp_hdr_len + data_len;
    uint8_t *ip, *tcp;
    if (32u + 20u + tcp_len > WN_FRAME_MAX)
        return;
    off = wn_data_hdr(w, dst_mac, 0x0800u);
    ip = w->tx_buf + off;
    memset(ip, 0, 20);
    ip[0] = 0x45u;
    wn_be16(ip + 2, (uint16_t)(20u + tcp_len));
    wn_be16(ip + 4, w->data_seq);
    wn_be16(ip + 6, 0x4000u);
    ip[8] = 64u;
    ip[9] = 6u;                  /* TCP */
    wn_be32(ip + 12, w->ip);
    wn_be32(ip + 16, dst_ip);
    wn_be16(ip + 10, wn_ip_csum(ip, 20u));

    tcp = ip + 20;
    memset(tcp, 0, tcp_hdr_len);
    wn_be16(tcp + 0, 80u);
    wn_be16(tcp + 2, dst_port);
    wn_be32(tcp + 4, seq);
    wn_be32(tcp + 8, ack);
    tcp[12] = (uint8_t)((tcp_hdr_len / 4u) << 4);
    tcp[13] = flags;
    wn_be16(tcp + 14, 4096u);    /* Receive window */
    if (opt_len)
        memcpy(tcp + 20, opt, opt_len);
    if (data_len)
        memcpy(tcp + tcp_hdr_len, data, data_len);
    wn_be16(tcp + 16, wn_tcp_csum(w->ip, dst_ip, tcp, tcp_len));
    wn_send_raw(w, off + 20u + tcp_len, 1u, 1u);
}

static uint32_t wn_tcp_copy_resp(const struct wn_tcp *c, uint32_t offset, uint8_t *dst, uint32_t max)
{
    uint32_t total = c->resp_hdr_len + c->resp_body_len, n = 0;
    if (offset >= total)
        return 0;
    if (offset < c->resp_hdr_len) {
        uint32_t k = c->resp_hdr_len - offset;
        if (k > max) k = max;
        memcpy(dst, c->resp_hdr + offset, k);
        dst += k;
        n += k;
        offset += k;
    }
    if (n < max && offset >= c->resp_hdr_len && c->resp_body) {
        uint32_t boff = offset - c->resp_hdr_len;
        uint32_t k = c->resp_body_len > boff ? c->resp_body_len - boff : 0u;
        if (k > max - n) k = max - n;
        if (k) {
            memcpy(dst, c->resp_body + boff, k);
            n += k;
        }
    }
    return n;
}

static void wn_tcp_pump(struct wn_net *w, struct wn_tcp *c, uint32_t now_ms)
{
    uint8_t seg[WN_TCP_MSS];
    uint32_t total, sent, chunk;
    uint8_t flags = 0x10u; /* ACK */
    if (!c->req_done)
        return;
    if (c->snd_nxt != c->snd_una)
        return;                  /* stop-and-wait: wait for current segment ACK */
    total = c->resp_hdr_len + c->resp_body_len;
    sent = c->snd_una - c->resp_seq0;
    if (sent >= total) {
        if (!c->fin_sent) {
            c->fin_sent = 1;
            c->snd_nxt = c->snd_una + 1u;
            c->state = WN_TCP_FIN_WAIT;
            c->t_rtx = now_ms;
            c->rtx_cnt = 0;
            wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                            c->snd_una, c->rcv_nxt, 0x11u /* FIN|ACK */, 0, 0, 0, 0);
        }
        return;
    }
    chunk = total - sent;
    if (chunk > c->mss)
        chunk = c->mss;
    if (chunk > WN_TCP_MSS)
        chunk = WN_TCP_MSS;
    chunk = wn_tcp_copy_resp(c, sent, seg, chunk);
    if (sent + chunk >= total) {
        flags |= 0x08u | 0x01u;  /* PSH | FIN | ACK on last segment! */
        c->fin_sent = 1;
        c->snd_nxt = c->snd_una + chunk + 1u;
        c->state = WN_TCP_FIN_WAIT;
    } else {
        flags |= 0x08u;          /* PSH | ACK */
        c->snd_nxt = c->snd_una + chunk;
    }
    c->t_rtx = now_ms;
    c->rtx_cnt = 0;
    wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                    c->snd_una, c->rcv_nxt, flags, 0, 0, seg, chunk);
}

static void wn_tcp_retransmit(struct wn_net *w, struct wn_tcp *c, uint32_t now_ms)
{
    c->t_rtx = now_ms;
    if (++c->rtx_cnt > WN_TCP_MAX_RTX) {
        wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                        c->snd_nxt, c->rcv_nxt, 0x14u /* RST|ACK */, 0, 0, 0, 0);
        c->state = WN_TCP_CLOSED;
        return;
    }
    if (c->state == WN_TCP_SYN_RCVD) {
        static const uint8_t mss_opt[4] = {0x02, 0x04, (uint8_t)(WN_TCP_MSS >> 8), (uint8_t)(WN_TCP_MSS & 0xFFu)};
        wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                        c->snd_una, c->rcv_nxt, 0x12u /* SYN|ACK */, mss_opt, 4u, 0, 0);
        return;
    }
    if (c->req_done) {
        uint8_t seg[WN_TCP_MSS];
        uint32_t total = c->resp_hdr_len + c->resp_body_len;
        uint32_t sent = c->snd_una - c->resp_seq0;
        if (sent >= total) {
            wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                            c->snd_una, c->rcv_nxt, 0x11u /* FIN|ACK */, 0, 0, 0, 0);
        } else {
            uint32_t len = c->snd_nxt - c->snd_una;
            uint8_t flags = 0x18u; /* PSH|ACK */
            if (c->fin_sent && sent + len > total) {
                len = total - sent;
                flags |= 0x01u;
            }
            if (len > WN_TCP_MSS)
                len = WN_TCP_MSS;
            len = wn_tcp_copy_resp(c, sent, seg, len);
            wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                            c->snd_una, c->rcv_nxt, flags, 0, 0, seg, len);
        }
    }
}

static void wn_http_dispatch(struct wn_net *w, struct wn_tcp *c, uint32_t now_ms)
{
    char path[96], query[WN_QUERY_MAX];
    uint32_t i = 0, pi = 0, qi = 0;
    struct wn_http_resp r;
    char *p, *end;

    p = c->resp_hdr;
    end = c->resp_hdr + WN_TCP_HDR_MAX - 1u;

    if (c->req_len >= 8u && memcmp(c->req_buf, "OPTIONS ", 8) == 0) {
        p = wn_put_str(p, end,
                       "HTTP/1.0 204 No Content\r\n"
                       "Access-Control-Allow-Origin: *\r\n"
                       "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n"
                       "Access-Control-Allow-Headers: Content-Type\r\n"
                       "Content-Length: 0\r\nConnection: close\r\n\r\n");
        w->n_http++;
        c->resp_hdr_len = (uint32_t)(p - c->resp_hdr);
        c->resp_body = 0;
        c->resp_body_len = 0;
        c->resp_seq0 = c->snd_nxt;
        c->req_done = 1;
        wn_tcp_pump(w, c, now_ms);
        return;
    }

    if (c->cl_over) {
        p = wn_put_str(p, end,
                       "HTTP/1.0 413 Payload Too Large\r\n"
                       "Access-Control-Allow-Origin: *\r\n"
                       "Content-Type: text/plain\r\nContent-Length: 9\r\nConnection: close\r\n\r\n");
        w->n_http++;
        c->resp_hdr_len = (uint32_t)(p - c->resp_hdr);
        c->resp_body = "Too Large";
        c->resp_body_len = 9u;
        c->resp_seq0 = c->snd_nxt;
        c->req_done = 1;
        wn_tcp_pump(w, c, now_ms);
        return;
    }

    /* Parse "METHOD /path?query HTTP/1.x" */
    while (i < c->req_len && c->req_buf[i] != ' ' && c->req_buf[i] != '\r' && c->req_buf[i] != '\n')
        i++;
    while (i < c->req_len && c->req_buf[i] == ' ')
        i++;
    while (i < c->req_len && c->req_buf[i] != ' ' && c->req_buf[i] != '?' &&
           c->req_buf[i] != '\r' && c->req_buf[i] != '\n') {
        if (pi + 1u < sizeof(path))
            path[pi++] = c->req_buf[i];
        i++;
    }
    path[pi] = 0;
    if (i < c->req_len && c->req_buf[i] == '?') {
        i++;
        while (i < c->req_len && c->req_buf[i] != ' ' && c->req_buf[i] != '\r' && c->req_buf[i] != '\n') {
            if (qi + 1u < sizeof(query))
                query[qi++] = c->req_buf[i];
            i++;
        }
    }
    query[qi] = 0;
    if (!path[0]) {
        path[0] = '/';
        path[1] = 0;
    }

    memset(&r, 0, sizeof(r));
    r.status = 404u;
    r.content_type = "text/plain";
    r.body = "Not Found";
    r.body_len = 9u;
    if (w->http_fn)
        w->http_fn(w->ctx, path, query, c->post_got ? c->api_buf : 0, c->post_got,
                   c->api_buf, WN_TCP_API_MAX, &r);
    w->n_http++;

    if (r.status == 302u) {
        p = wn_put_str(p, end, "HTTP/1.0 302 Found\r\nLocation: ");
        p = wn_put_str(p, end, r.location ? r.location : "http://192.168.4.1/");
        p = wn_put_str(p, end, "\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
        r.body = 0;
        r.body_len = 0;
    } else {
        p = wn_put_str(p, end, r.status == 200u ? "HTTP/1.0 200 OK\r\nContent-Type: "
                                                : "HTTP/1.0 404 Not Found\r\nContent-Type: ");
        p = wn_put_str(p, end, r.content_type ? r.content_type : "text/plain");
        p = wn_put_str(p, end, "\r\nContent-Length: ");
        p = wn_put_u32(p, end, r.body_len);
        if (r.gzip)
            p = wn_put_str(p, end, "\r\nContent-Encoding: gzip");
        if (r.cors)
            p = wn_put_str(p, end, "\r\nAccess-Control-Allow-Origin: *");
        p = wn_put_str(p, end, "\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n");
    }
    c->resp_hdr_len = (uint32_t)(p - c->resp_hdr);
    c->resp_body = r.body;
    c->resp_body_len = r.body_len;
    c->resp_seq0 = c->snd_nxt;
    c->req_done = 1;
    wn_tcp_pump(w, c, now_ms);
}

static struct wn_tcp *wn_tcp_find(struct wn_net *w, uint32_t ip, uint16_t port)
{
    uint32_t i;
    for (i = 0; i < WN_TCP_CONNS; i++)
        if (w->tcp[i].state != WN_TCP_CLOSED && w->tcp[i].peer_ip == ip && w->tcp[i].peer_port == port)
            return &w->tcp[i];
    return 0;
}

static struct wn_tcp *wn_tcp_alloc(struct wn_net *w)
{
    uint32_t i, best = 0;
    for (i = 0; i < WN_TCP_CONNS; i++)
        if (w->tcp[i].state == WN_TCP_CLOSED)
            return &w->tcp[i];
    for (i = 0; i < WN_TCP_CONNS; i++)
        if (w->tcp[i].state == WN_TCP_FIN_WAIT)
            return &w->tcp[i];
    for (i = 1; i < WN_TCP_CONNS; i++)
        if ((int32_t)(w->tcp[i].t_act - w->tcp[best].t_act) < 0)
            best = i;
    return &w->tcp[best];
}

static uint16_t wn_tcp_parse_mss(const uint8_t *tcp, uint32_t hdr_len)
{
    uint32_t i = 20u;
    while (i < hdr_len) {
        uint8_t k = tcp[i];
        if (k == 0u) break;
        if (k == 1u) { i++; continue; }
        if (i + 1u >= hdr_len || tcp[i + 1u] < 2u || i + tcp[i + 1u] > hdr_len)
            break;
        if (k == 2u && tcp[i + 1u] == 4u) {
            uint16_t m = wn_r16be(tcp + i + 2u);
            if (m >= 256u && m < WN_TCP_MSS)
                return m;
            return WN_TCP_MSS;
        }
        i += tcp[i + 1u];
    }
    return WN_TCP_MSS;
}

static void wn_rx_tcp(struct wn_net *w, const uint8_t *src_mac, uint32_t src_ip,
                      const uint8_t *tcp, uint32_t len, uint32_t now_ms)
{
    uint16_t sport, dport;
    uint32_t seq, ack, hdr_len, plen;
    uint8_t flags;
    struct wn_tcp *c;

    if (len < 20u)
        return;
    hdr_len = (uint32_t)(tcp[12] >> 4) * 4u;
    if (hdr_len < 20u || hdr_len > len)
        return;
    if (wn_tcp_csum(src_ip, w->ip, tcp, len) != 0u)
        return;

    sport = wn_r16be(tcp + 0);
    dport = wn_r16be(tcp + 2);
    seq = wn_r32be(tcp + 4);
    ack = wn_r32be(tcp + 8);
    flags = tcp[13];
    plen = len - hdr_len;

    if (dport != 80u) {
        if (!(flags & 0x04u))
            wn_tcp_send_seg(w, src_mac, src_ip, sport, (flags & 0x10u) ? ack : 0u,
                            seq + plen + ((flags & 0x03u) ? 1u : 0u),
                            (flags & 0x10u) ? 0x04u : 0x14u, 0, 0, 0, 0);
        return;
    }

    c = wn_tcp_find(w, src_ip, sport);
    if ((flags & 0x02u) && !(flags & 0x10u)) { /* SYN */
        static const uint8_t mss_opt[4] = {0x02, 0x04, (uint8_t)(WN_TCP_MSS >> 8), (uint8_t)(WN_TCP_MSS & 0xFFu)};
        if (c && c->state == WN_TCP_SYN_RCVD) {
            c->t_act = c->t_rtx = now_ms;
            wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                            c->snd_una, c->rcv_nxt, 0x12u, mss_opt, 4u, 0, 0);
            return;
        }
        if (!c)
            c = wn_tcp_alloc(w);
        memset(c, 0, sizeof(*c));
        c->state = WN_TCP_SYN_RCVD;
        memcpy(c->peer_mac, src_mac, 6);
        c->peer_ip = src_ip;
        c->peer_port = sport;
        c->rcv_nxt = seq + 1u;
        w->iss_seed += 0x01010101u ^ (now_ms * 2654435761u);
        c->snd_una = w->iss_seed;
        c->snd_nxt = c->snd_una + 1u;
        c->mss = wn_tcp_parse_mss(tcp, hdr_len);
        c->t_act = c->t_rtx = now_ms;
        wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                        c->snd_una, c->rcv_nxt, 0x12u, mss_opt, 4u, 0, 0);
        return;
    }

    if (!c) {
        if (!(flags & 0x04u))
            wn_tcp_send_seg(w, src_mac, src_ip, sport, (flags & 0x10u) ? ack : 0u,
                            seq + plen + ((flags & 0x01u) ? 1u : 0u), 0x14u, 0, 0, 0, 0);
        return;
    }

    c->t_act = now_ms;
    memcpy(c->peer_mac, src_mac, 6);
    if (flags & 0x04u) {         /* RST */
        c->state = WN_TCP_CLOSED;
        return;
    }

    if (c->state == WN_TCP_SYN_RCVD) {
        if (!(flags & 0x10u) || ack != c->snd_nxt)
            return;
        c->snd_una = ack;
        c->rtx_cnt = 0;
        c->state = WN_TCP_ESTAB;
    }

    if (flags & 0x10u) {         /* Process ACK */
        int32_t adv = (int32_t)(ack - c->snd_una);
        int32_t flight = (int32_t)(c->snd_nxt - c->snd_una);
        if (adv > 0 && adv <= flight) {
            c->snd_una = ack;
            c->rtx_cnt = 0;
            if (c->state == WN_TCP_FIN_WAIT && c->snd_una == c->snd_nxt) {
                if (flags & 0x01u) {
                    if (seq + plen == c->rcv_nxt)
                        c->rcv_nxt++;
                    wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                                    c->snd_nxt, c->rcv_nxt, 0x10u, 0, 0, 0, 0);
                }
                c->state = WN_TCP_CLOSED;
                return;
            }
        }
    }

    if (plen > 0u) {
        if (seq == c->rcv_nxt) {
            const uint8_t *p = tcp + hdr_len;
            uint32_t k;
            c->rcv_nxt += plen;
            if (!c->req_done) {
                static const char CL_HDR[] = "content-length:";
                for (k = 0; k < plen && !c->req_done; k++) {
                    uint8_t ch = p[k];
                    if (!c->hdr_done) {
                        if (c->req_len + 1u < WN_TCP_REQ_MAX)
                            c->req_buf[c->req_len++] = (char)ch;
                        if (c->cl_state == 0u) {
                            char lc = (ch >= 'A' && ch <= 'Z') ? (char)(ch + 32) : (char)ch;
                            if (ch == '\r' || ch == '\n') {
                                if (ch == '\n') c->cl_pos = 0u;
                            } else if (lc == CL_HDR[c->cl_pos]) {
                                c->cl_pos++;
                                if (c->cl_pos == 15u) {
                                    c->cl_state = 1u;
                                    c->post_len = 0u;
                                    c->cl_over = 0u;
                                }
                            } else {
                                c->cl_state = 2u;
                            }
                        } else if (c->cl_state == 1u) {
                            if (ch == '\n') {
                                c->cl_state = 0u;
                                c->cl_pos = 0u;
                            } else if (ch >= '0' && ch <= '9') {
                                uint32_t nv = (uint32_t)c->post_len * 10u + (uint32_t)(ch - '0');
                                if (nv >= WN_TCP_API_MAX) {
                                    c->cl_over = 1u;
                                    c->post_len = (uint16_t)(WN_TCP_API_MAX - 1u);
                                } else {
                                    c->post_len = (uint16_t)nv;
                                }
                            } else if (ch != ' ' && ch != '\t' && ch != '\r') {
                                c->cl_state = 2u;
                            }
                        } else if (ch == '\n') {
                            c->cl_state = 0u;
                            c->cl_pos = 0u;
                        }
                        c->crlf = (c->crlf << 8) | ch;
                        if (c->crlf == 0x0D0A0D0Au) {
                            c->hdr_done = 1u;
                            c->req_buf[c->req_len] = 0;
                            c->is_post = (c->req_len >= 5u && memcmp(c->req_buf, "POST ", 5) == 0) ? 1u : 0u;
                            if (!c->is_post || c->post_len == 0u || c->cl_over) {
                                wn_http_dispatch(w, c, now_ms);
                                break;
                            }
                        }
                    } else {
                        if (c->post_got < c->post_len && c->post_got + 1u < WN_TCP_API_MAX)
                            c->api_buf[c->post_got++] = (char)ch;
                        if (c->post_got >= c->post_len) {
                            c->api_buf[c->post_got] = 0;
                            wn_http_dispatch(w, c, now_ms);
                            break;
                        }
                    }
                }
                if (!c->req_done) {
                    /* Need more header or body bytes: ACK what we got */
                    wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                                    c->snd_nxt, c->rcv_nxt, 0x10u, 0, 0, 0, 0);
                }
            }
        } else {
            /* Out-of-order / retransmit: send ACK with expected rcv_nxt */
            wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                            c->snd_nxt, c->rcv_nxt, 0x10u, 0, 0, 0, 0);
            return;
        }
    }

    if ((flags & 0x01u) && seq + plen == c->rcv_nxt) { /* Peer FIN */
        c->rcv_nxt++;
        if (c->state == WN_TCP_FIN_WAIT && c->snd_una == c->snd_nxt) {
            wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                            c->snd_nxt, c->rcv_nxt, 0x10u, 0, 0, 0, 0);
            c->state = WN_TCP_CLOSED;
            return;
        }
        wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                        c->snd_nxt, c->rcv_nxt, 0x10u, 0, 0, 0, 0);
        if (!c->req_done) {
            /* Peer closed before finishing headers */
            wn_tcp_send_seg(w, c->peer_mac, c->peer_ip, c->peer_port,
                            c->snd_nxt, c->rcv_nxt, 0x11u, 0, 0, 0, 0);
            c->state = WN_TCP_CLOSED;
            return;
        }
    }

    if (c->state == WN_TCP_ESTAB && c->req_done)
        wn_tcp_pump(w, c, now_ms);
}

/* ---- ARP & IPv4 Dispatch ---- */

static void wn_rx_arp(struct wn_net *w, const uint8_t *arp, uint32_t len)
{
    uint32_t sip, tip, off;
    uint8_t *r;
    if (len < 28u || wn_r16be(arp + 0) != 1u || wn_r16be(arp + 2) != 0x0800u)
        return;
    sip = wn_r32be(arp + 14);
    tip = wn_r32be(arp + 24);
    wn_arp_learn(w, sip, arp + 8);
    if (wn_r16be(arp + 6) != 1u || tip != w->ip)
        return;
    off = wn_data_hdr(w, arp + 8, 0x0806u);
    r = w->tx_buf + off;
    wn_be16(r + 0, 1u);
    wn_be16(r + 2, 0x0800u);
    r[4] = 6u; r[5] = 4u;
    wn_be16(r + 6, 2u);          /* Reply */
    memcpy(r + 8, w->mac, 6);
    wn_be32(r + 14, w->ip);
    memcpy(r + 18, arp + 8, 6);
    wn_be32(r + 24, sip);
    wn_send_raw(w, off + 28u, 1u, 1u);
}

static void wn_rx_icmp(struct wn_net *w, const uint8_t *src_mac, uint32_t src_ip,
                       const uint8_t *icmp, uint32_t len)
{
    uint32_t off;
    uint8_t *ip, *r;
    if (len < 8u || icmp[0] != 8u || 32u + 20u + len > WN_FRAME_MAX)
        return;
    off = wn_data_hdr(w, src_mac, 0x0800u);
    ip = w->tx_buf + off;
    memset(ip, 0, 20);
    ip[0] = 0x45u;
    wn_be16(ip + 2, (uint16_t)(20u + len));
    wn_be16(ip + 4, w->data_seq);
    ip[8] = 64u;
    ip[9] = 1u;                  /* ICMP */
    wn_be32(ip + 12, w->ip);
    wn_be32(ip + 16, src_ip);
    wn_be16(ip + 10, wn_ip_csum(ip, 20u));
    r = ip + 20;
    memcpy(r, icmp, len);
    r[0] = 0u;                   /* Echo Reply */
    r[2] = 0u; r[3] = 0u;
    wn_be16(r + 2, wn_ip_csum(r, len));
    wn_send_raw(w, off + 20u + len, 1u, 1u);
}

static void wn_rx_ipv4(struct wn_net *w, const uint8_t *src_mac, const uint8_t *ip, uint32_t len, uint32_t now_ms)
{
    uint32_t ihl, tot, sip, dip;
    uint8_t proto;
    if (len < 20u || (ip[0] >> 4) != 4u)
        return;
    ihl = (uint32_t)(ip[0] & 0x0Fu) * 4u;
    tot = wn_r16be(ip + 2);
    if (ihl < 20u || tot < ihl || tot > len)
        return;
    sip = wn_r32be(ip + 12);
    dip = wn_r32be(ip + 16);
    proto = ip[9];
    if (sip)
        wn_arp_learn(w, sip, src_mac);

    if (proto == 1u && dip == w->ip) {
        wn_rx_icmp(w, src_mac, sip, ip + ihl, tot - ihl);
    } else if (proto == 17u && tot >= ihl + 8u) {
        const uint8_t *udp = ip + ihl;
        uint16_t sport = wn_r16be(udp + 0);
        uint16_t dport = wn_r16be(udp + 2);
        uint32_t ulen = wn_r16be(udp + 4);
        if (ulen < 8u || ihl + ulen > tot)
            return;
        if (dport == 67u)
            wn_rx_dhcp(w, src_mac, udp + 8, ulen - 8u);
        else if (dport == 53u && (dip == w->ip || dip == 0xFFFFFFFFu))
            wn_rx_dns(w, src_mac, sip, sport, udp + 8, ulen - 8u);
    } else if (proto == 6u && dip == w->ip) {
        wn_rx_tcp(w, src_mac, sip, ip + ihl, tot - ihl, now_ms);
    }
}

/* ---- Public Entry Points ---- */

static void wn_init(struct wn_net *w, const uint8_t mac[6], const char *ssid, uint8_t ch, uint32_t ip,
                    void (*tx_fn)(void *, const uint8_t *, uint32_t, uint32_t, uint32_t),
                    void (*http_fn)(void *, const char *, const char *, const char *, uint32_t, char *, uint32_t, struct wn_http_resp *),
                    void *ctx)
{
    uint32_t sl = 0;
    memset(w, 0, sizeof(*w));
    memcpy(w->mac, mac, 6);
    while (ssid[sl] && sl < sizeof(w->ssid)) {
        w->ssid[sl] = (uint8_t)ssid[sl];
        sl++;
    }
    w->ssid_len = (uint8_t)sl;
    w->ch = ch;
    w->ip = ip;
    w->iss_seed = 0x13572468u;
    w->tx_fn = tx_fn;
    w->http_fn = http_fn;
    w->ctx = ctx;
}

static uint32_t wn_client_count(const struct wn_net *w)
{
    uint32_t i, n = 0;
    for (i = 0; i < WN_CLIENTS; i++)
        if (w->cl[i].state == WN_CL_ASSOC)
            n++;
    return n;
}

static void wn_stop_all(struct wn_net *w)
{
    uint32_t i;
    for (i = 0; i < WN_CLIENTS; i++) {
        if (w->cl[i].state != WN_CL_NONE) {
            wn_send_deauth(w, w->cl[i].mac, 3u);
            w->cl[i].state = WN_CL_NONE;
        }
    }
    for (i = 0; i < WN_TCP_CONNS; i++)
        w->tcp[i].state = WN_TCP_CLOSED;
}

static void wn_rx_frame(struct wn_net *w, const uint8_t *f, uint32_t len, uint32_t now_ms, uint64_t now_us)
{
    uint8_t ftype, sub;
    struct wn_client *c;
    w->n_rx++;
    if (len < 24u)
        return;
    ftype = f[0] & 0x0Cu;
    sub = f[0] & 0xFCu;

    /* ---- Management frames ---- */
    if (ftype == 0x00u) {
        const uint8_t *sa = f + 10;
        if (sub == 0x40u) {      /* Probe Request */
            if (len < 26u || (memcmp(f + 4, wn_bcast, 6) != 0 && memcmp(f + 4, w->mac, 6) != 0))
                return;
            if (wn_ssid_match(w, f + 24, len - 24u) < 0)
                return;
            wn_send_raw(w, wn_build_info(w, 0x50u, sa, now_us, 0), 1u, 0u);
        } else if (sub == 0xB0u) { /* Authentication (Open System) */
            if (len < 30u || memcmp(f + 4, w->mac, 6) != 0)
                return;
            if (f[24] != 0 || f[25] != 0 || f[26] != 1 || f[27] != 0)
                return;
            c = wn_add_client(w, sa, now_ms);
            c->state = WN_CL_AUTH;
            wn_mgmt_hdr(w, 0xB0u, sa);
            wn_le16(w->tx_buf + 24, 0u); /* Open System */
            wn_le16(w->tx_buf + 26, 2u); /* Seq 2 */
            wn_le16(w->tx_buf + 28, 0u); /* Success */
            wn_send_raw(w, 30u, 1u, 0u);
        } else if (sub == 0x00u || sub == 0x20u) { /* Assoc / Reassoc Request */
            uint32_t ie_off = (sub == 0x20u) ? 34u : 28u;
            uint32_t off;
            if (len < ie_off || memcmp(f + 4, w->mac, 6) != 0)
                return;
            if (wn_ssid_match(w, f + ie_off, len - ie_off) < 0)
                return;
            c = wn_add_client(w, sa, now_ms);
            c->state = WN_CL_ASSOC;
            wn_mgmt_hdr(w, sub == 0x20u ? 0x30u : 0x10u, sa);
            wn_le16(w->tx_buf + 24, WN_CAP_OPEN);
            wn_le16(w->tx_buf + 26, 0u); /* Status 0 */
            wn_le16(w->tx_buf + 28, (uint16_t)(0xC000u | c->aid));
            off = 30u;
            memcpy(w->tx_buf + off, wn_rates, sizeof(wn_rates));
            off += sizeof(wn_rates);
            memcpy(w->tx_buf + off, wn_ext_rates, sizeof(wn_ext_rates));
            off += sizeof(wn_ext_rates);
            wn_send_raw(w, off, 1u, 0u);
        } else if (sub == 0xA0u || sub == 0xC0u) { /* Disassoc / Deauth */
            uint32_t i;
            if (len < 26u || memcmp(f + 4, w->mac, 6) != 0)
                return;
            c = wn_find_client(w, sa);
            if (c)
                c->state = WN_CL_NONE;
            for (i = 0; i < WN_TCP_CONNS; i++)
                if (w->tcp[i].state != WN_TCP_CLOSED && memcmp(w->tcp[i].peer_mac, sa, 6) == 0)
                    w->tcp[i].state = WN_TCP_CLOSED;
        }
        return;
    }

    /* ---- Data frames (ToDS = 1, FromDS = 0, RA = our AP MAC) ---- */
    if (ftype != 0x08u || (f[1] & 0x03u) != 0x01u || memcmp(f + 4, w->mac, 6) != 0)
        return;
    /* Ignore Null Data / QoS Null Data keepalives */
    if (f[0] & 0x40u)
        return;
    /* Ignore encrypted frames on an Open AP */
    if (f[1] & 0x40u)
        return;

    c = wn_find_client(w, f + 10);
    if (!c || c->state != WN_CL_ASSOC) {
        if ((uint32_t)(now_ms - w->t_stray) >= WN_STRAY_MS && !(f[10] & 1u)) {
            w->t_stray = now_ms;
            wn_send_deauth(w, f + 10, 7u);
        }
        return;
    }
    c->last_ms = now_ms;

    {
        uint32_t hl = (f[0] & 0x80u) ? 26u : 24u;
        const uint8_t *llc;
        uint16_t etype;
        if (len < hl + 8u)
            return;
        llc = f + hl;
        if (llc[0] != 0xAAu || llc[1] != 0xAAu || llc[2] != 0x03u ||
            llc[3] != 0x00u || llc[4] != 0x00u || llc[5] != 0x00u)
            return;
        etype = wn_r16be(llc + 6);
        if (etype == 0x0806u)
            wn_rx_arp(w, llc + 8, len - hl - 8u);
        else if (etype == 0x0800u)
            wn_rx_ipv4(w, f + 10, llc + 8, len - hl - 8u, now_ms);
    }
}

static void wn_poll(struct wn_net *w, uint32_t now_ms, uint64_t now_us)
{
    uint32_t i;
    if ((uint32_t)(now_ms - w->t_beacon) >= WN_BEACON_MS) {
        w->t_beacon = now_ms;
        w->n_beacon++;
        wn_send_raw(w, wn_build_info(w, 0x80u, wn_bcast, now_us, 1), 0u, 0u);
    }
    for (i = 0; i < WN_TCP_CONNS; i++) {
        struct wn_tcp *c = &w->tcp[i];
        if (c->state == WN_TCP_CLOSED)
            continue;
        if ((uint32_t)(now_ms - c->t_act) >= WN_TCP_IDLE_MS) {
            c->state = WN_TCP_CLOSED;
            continue;
        }
        if (c->snd_una != c->snd_nxt && (uint32_t)(now_ms - c->t_rtx) >= WN_TCP_RTX_MS)
            wn_tcp_retransmit(w, c, now_ms);
    }
}

#endif /* SLOOP_WIFI_NET_C */
