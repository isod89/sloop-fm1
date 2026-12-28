/* SPDX-License-Identifier: GPL-3.0-only */
/* An FM-1 in the browser: the whole firmware (screen, buttons, knobs, keys, storage, sound) on this computer, behind a
 * small web server that only this computer can reach. tools/sim/run.sh builds and starts it; tools/sim/index.html is
 * the panel. The browser's audio clock drives it: every request renders the time the sound needs next.
 *   sim PORT FLASH_FILE INDEX_HTML [EXAMPLE]
 * FLASH_FILE holds what the FM-1 keeps in flash. An EXAMPLE (1..6) runs on an empty flash of its own, never saved.
 * What it does not show: the FM-1's processor limit (a voice faded out when it is nearly full), USB, MIDI, updates. */
#define HOST_KEYMAP { \
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, \
    {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, \
    {16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31}, \
    {32, 33, 34, 35, 36, 37, 38, 39, 40, -1, -1, -1, -1, -1, -1, -1}, \
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}}
#include "../../tests/editor_host.c"
#include "boot.h"                                      /* main.c's felucca_init, taken out by run.sh */
#include "examples.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/time.h>

#define TICK_BLOCKS 11u                                /* 352 samples, 8 ms: a pass of the buttons; the screen every 2nd */
#define TICK_FRAMES (TICK_BLOCKS * CTL)
#define TICKS_MAX 32u
static const char *flash_path;
static int example;
static uint32_t flash_seen;                            /* erases + programs already in the file */

static void flash_keep(void)                           /* into the file, whole or not at all */
{
    char t[1100];
    FILE *f;
    if (example || flash_seen == fl_erases + fl_progs)
        return;
    snprintf(t, sizeof t, "%s.new", flash_path);
    if (!(f = fopen(t, "wb")))
        return;
    if (fwrite(nor, 1, sizeof nor, f) == sizeof nor && !fclose(f) && !rename(t, flash_path))
        flash_seen = fl_erases + fl_progs;
}

/* ---- the panel: what the page sent, one change of a control a tick (a quick tap is seen) */
typedef struct { uint8_t type, id; int8_t v; } ev_t;   /* 0 button, 1 key, 2 knob, 3 MASTER */
static ev_t evq[2048];
static uint32_t ev_r, ev_w;
static void events_apply(void)
{
    uint32_t btn = 0, key = 0;
    while (ev_r != ev_w) {
        ev_t e = evq[ev_r % 2048u];
        if (e.type == 0 && e.id < NB) {
            uint32_t m = 1u << panel.btn[e.id];
            if (btn & m) return;
            btn |= m;
            if (e.v && !(fm1_in.buttons & m)) edges_btn |= m;
            fm1_in.buttons = e.v ? fm1_in.buttons | m : fm1_in.buttons & ~m;
        } else if (e.type == 1 && e.id < 27u) {
            uint32_t m = 1u << e.id;
            if (key & m) return;
            key |= m;
            fm1_in.notes = e.v ? fm1_in.notes | m : fm1_in.notes & ~m;
        } else if (e.type == 2 && e.id < NE) {
            encs[panel.enc[e.id]] += e.v;
        } else if (e.type == 3) {
            uint32_t k = (uint32_t)(uint8_t)e.v * 1023u / 255u;
            song.master_q12 = (k * k) >> 8;            /* as main.c reads the MASTER knob */
        }
        ev_r++;
    }
}
static int16_t pcm[TICKS_MAX * TICK_FRAMES * 2u];
static void tick(int16_t *out)
{
    static int32_t o[CTL * 2];
    static uint32_t n;
    uint32_t q, i;
    events_apply();
    for (q = 0; q < TICK_BLOCKS; q++) {
        mix_block(o, CTL);
        for (i = 0; i < 2u * CTL; i++)
            *out++ = (int16_t)(o[i] > 32767 ? 32767 : o[i] < -32768 ? -32768 : o[i]);
        for (i = 1; i < CTL; i += 2u) {
            scope_bufr[scope_w & (SCOPE_N - 1u)] = vis_tap[2u * i + 1u];
            scope_buf[scope_w++ & (SCOPE_N - 1u)] = vis_tap[2u * i];
        }
    }
    fm1_ms += 8;
    ed_service();
    ui_input();
    if (++n & 1u)
        return;
    ui_leds();
    ui_draw();
    autosave_tick();
    bounce_poll();
    sections_flush();
    if (n % 128u == 0u)
        flash_keep();
}

/* ---- the web server: 127.0.0.1 only, one thread */
typedef struct { int fd; uint32_t n; char b[16384]; } conn_t;
static conn_t conn[24];
static struct pollfd pf[25];
static int listener;
static char *const *args;
static uint32_t owner;                                 /* the page that plays (the last one opened) */

static int put(int fd, const void *p, size_t n)
{
    const char *q = p;
    while (n) {
        ssize_t k = send(fd, q, n, 0);
        if (k <= 0) { if (k < 0 && errno == EINTR) continue; return -1; }
        q += k, n -= (size_t)k;
    }
    return 0;
}
static int reply(int fd, const char *status, const char *type, const void *p, size_t n)
{
    char h[256];
    int k = snprintf(h, sizeof h, "HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\n\r\n",
                     status, type, n);
    return put(fd, h, (size_t)k) || put(fd, p, n) ? -1 : 0;
}
static void restart(const char *mode)                  /* off and on again: a new process, only the flash is kept */
{
    char *const a[] = {args[0], args[1], args[2], args[3], (char *)mode, 0};
    flash_keep();
    execv(args[0], a);
    exit(1);
}
static int run_req(int fd, uint32_t n, const uint8_t *ev, uint32_t len)
{
    static uint16_t sent[240 * 240];
    static uint32_t sent_to;
    static uint8_t out[64 + sizeof pcm + sizeof screen];
    uint32_t i, at = 64, pic;
    for (i = 0; i + 3u <= len && ev_w - ev_r < 2048u; i += 3u)
        evq[ev_w++ % 2048u] = (ev_t){ev[i], ev[i + 1], (int8_t)ev[i + 2]};
    n = n > TICKS_MAX ? TICKS_MAX : n;
    for (i = 0; i < n; i++)
        tick(pcm + i * TICK_FRAMES * 2u);
    pic = sent_to != owner || memcmp(sent, screen, sizeof screen);
    memset(out, 0, 64);
    out[0] = (uint8_t)n, out[1] = (uint8_t)pic, out[2] = (uint8_t)(song.playing != 0), out[3] = lights_lvl;
    for (i = 0; i < 41u; i++) {
        uint32_t c = i & 15u, r = 1u + (i >> 4);
        out[8 + i] = (uint8_t)((fm1_led[c] >> r & 1u) | (fm1_led_dim[c] >> r & 1u) << 1 | (fm1_led_bg[c] >> r & 1u) << 2);
    }
    memcpy(out + at, pcm, n * TICK_FRAMES * 4u), at += n * TICK_FRAMES * 4u;
    if (pic)
        memcpy(out + at, screen, sizeof screen), at += sizeof screen, memcpy(sent, screen, sizeof screen), sent_to = owner;
    return reply(fd, "200 OK", "application/octet-stream", out, at);
}
static int page(int fd)
{
    static char b[262144];
    FILE *f = fopen(args[3], "rb");
    size_t n = f ? fread(b, 1, sizeof b, f) : 0;
    if (f) fclose(f);
    return reply(fd, n ? "200 OK" : "404 Not Found", "text/html; charset=utf-8", b, n);
}
/* one request in c->b (head bytes of header, len of body): 0 = keep the connection */
static int serve(conn_t *c, uint32_t head, uint32_t len)
{
    char m[8] = "", u[200] = "", t[96];
    unsigned n = 0, who = 0, x = 0;
    sscanf(c->b, "%7s %199s", m, u);
    if (!strcmp(m, "GET") && (!strcmp(u, "/") || !strncmp(u, "/?", 2)))
        return page(c->fd);
    if (strcmp(m, "POST"))
        return reply(c->fd, "404 Not Found", "text/plain", "", 0);
    if (!strcmp(u, "/hello")) {
        int k = snprintf(t, sizeof t, "{\"id\":%u,\"example\":%d,\"version\":\"%s\"}", ++owner, example, FELUCCA_VERSION);
        fm1_in.buttons = fm1_in.notes = 0;
        return reply(c->fd, "200 OK", "application/json", t, (size_t)k);
    }
    if (sscanf(u, "/run/%u/%u", &who, &n) == 2)
        return who != owner ? reply(c->fd, "409 Conflict", "text/plain", "", 0) : run_req(c->fd, n, (uint8_t *)c->b + head, len);
    if (sscanf(u, "/start/%u", &x) == 1 && x <= NEXAMPLE) {     /* 0: the FM-1 with its own flash */
        snprintf(t, sizeof t, "%u", x);
        reply(c->fd, "200 OK", "text/plain", "ok", 2);
        restart(t);
    }
    if (!strcmp(u, "/erase") && !example) {
        memset(nor, 0xFF, sizeof nor), fl_erases++;
        reply(c->fd, "200 OK", "text/plain", "ok", 2);
        restart("0");
    }
    return reply(c->fd, "404 Not Found", "text/plain", "", 0);
}
static void hang_up(conn_t *c) { close(c->fd), c->fd = -1, c->n = 0; }
static void on_data(conn_t *c)
{
    ssize_t k = recv(c->fd, c->b + c->n, sizeof c->b - 1 - c->n, 0);
    if (k <= 0) { hang_up(c); return; }
    c->n += (uint32_t)k;
    for (;;) {
        char *e, *l;
        uint32_t head, len = 0;
        c->b[c->n] = 0;
        if (!(e = strstr(c->b, "\r\n\r\n"))) break;
        head = (uint32_t)(e - c->b) + 4u;
        *e = 0;
        if ((l = strcasestr(c->b, "\r\nContent-Length:"))) len = (uint32_t)atoi(l + 17);
        /* only this page's own requests: a name that is not this computer's, or another site's page, is refused */
        l = strcasestr(c->b, "\r\nHost:");
        if (!l || (strncmp(l + 7 + strspn(l + 7, " "), "127.0.0.1:", 10) && strncmp(l + 7 + strspn(l + 7, " "), "localhost:", 10))) { hang_up(c); return; }
        if ((l = strcasestr(c->b, "\r\nOrigin:")) && strncmp(l + 9 + strspn(l + 9, " "), "http://127.0.0.1:", 17) &&
            strncmp(l + 9 + strspn(l + 9, " "), "http://localhost:", 17)) { hang_up(c); return; }
        *e = '\r';
        if (head + len > sizeof c->b - 1) { hang_up(c); return; }
        if (c->n < head + len) return;
        if (serve(c, head, len)) { hang_up(c); return; }
        memmove(c->b, c->b + head + len, c->n - head - len), c->n -= head + len;
    }
    if (c->n >= sizeof c->b - 1) hang_up(c);
}
static volatile sig_atomic_t quit;
static void on_signal(int s) { (void)s; quit = 1; }

int main(int argc, char **argv)
{
    struct sockaddr_in a = {.sin_family = AF_INET};
    int one = 1, port;
    uint32_t i;
    FILE *f;
    if (argc < 4) { fprintf(stderr, "sim PORT FLASH_FILE INDEX_HTML [EXAMPLE]\n"); return 2; }
    args = argv, port = atoi(argv[1]), flash_path = argv[2], example = argc > 4 ? atoi(argv[4]) : 0;
    signal(SIGPIPE, SIG_IGN), signal(SIGINT, on_signal), signal(SIGTERM, on_signal);

    memset(nor, 0xFF, sizeof nor);
    if (!example && (f = fopen(flash_path, "rb"))) {
        if (fread(nor, 1, sizeof nor, f) != sizeof nor) memset(nor, 0xFF, sizeof nor);
        fclose(f);
    }
    persist_boot();                                    /* main.c fm1_main, without the hardware */
    settings_init();
    panel_init();
    felucca_init();
    usb.config = 1;
    song.master_q12 = 4096;
    if (example)
        EXAMPLES[(uint32_t)(example - 1) % NEXAMPLE]();

    listener = socket(AF_INET, SOCK_STREAM, 0);
    fcntl(listener, F_SETFD, FD_CLOEXEC);
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    a.sin_port = htons((uint16_t)port), a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(listener, (struct sockaddr *)&a, sizeof a) || listen(listener, 16)) { perror("sim: port"); return 1; }
    printf("%s on http://127.0.0.1:%d%s\n", FELUCCA_VERSION, port, example ? " (example)" : ""), fflush(stdout);
    for (i = 0; i < 24u; i++) conn[i].fd = -1;
    while (!quit) {
        pf[24] = (struct pollfd){listener, POLLIN, 0};
        for (i = 0; i < 24u; i++) pf[i] = (struct pollfd){conn[i].fd, POLLIN, 0};
        if (poll(pf, 25, 1000) <= 0) { flash_keep(); continue; }
        for (i = 0; i < 24u; i++) if (conn[i].fd >= 0 && pf[i].revents) on_data(&conn[i]);
        if (pf[24].revents & POLLIN) {
            struct timeval tv = {2, 0};
            int fd = accept(listener, 0, 0);
            for (i = 0; i < 24u && conn[i].fd >= 0; i++) ;
            if (fd < 0) continue;
            if (i == 24u) { close(fd); continue; }
            fcntl(fd, F_SETFD, FD_CLOEXEC);
            setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
            setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
            conn[i].fd = fd, conn[i].n = 0;
        }
    }
    flash_keep();
    return 0;
}
