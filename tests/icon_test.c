/* SPDX-License-Identifier: GPL-3.0-only */
/* Every icon in the original 86-icon atlas, rendered through the actual
 * firmware at different colors, backgrounds, positions and clipping. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static void lcd_sync(void) {}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    (void)x; (void)y; (void)w; (void)h; (void)p;
}
#define __attribute__(x)
#include "../firmware/src/gfx.c"

/* icons.c's parameter lookup isn't part of this raster test. */
typedef struct { const char *label; const char *const *names; int32_t fmt, min, max; } param_desc_t;
enum { F_ENUM, P_LWAVE, P_ARATE, P_SLRATE };
static param_desc_t TP[4];
static const char *N_TRIO_MODE[1];
static int str_eq(const char *a, const char *b) { return !strcmp(a, b); }
#include "../firmware/src/icons.c"

int main(void)
{
#if FELUCCA_ICONS_N == 86
    static const uint16_t COL[4] = {0xFFFFu, 0x07E0u, 0xF81Fu, 0x39E7u};
    static const int32_t XY[6][3] = {{0, 0, 0}, {5, 3, 0}, {-3, 0, 0}, {50, -5, 0}, {52, 30, 0}, {10, 4, -9}};
    uint32_t hash = 0x811C9DC5u, pixels = 0;
    for (uint32_t id = 0; id < FELUCCA_ICONS_N; id++)
        for (uint32_t k = 0; k < 4u; k++)
            for (uint32_t i = 0; i < 6u; i++) {
                cv_begin(64, 40, k ? COL[k - 1u] : 0);
                cv_oy = XY[i][2];
                cv_icon(XY[i][0], XY[i][1], id, COL[k]);
                cv_oy = 0;
                for (uint32_t j = 0; j < cv_w * cv_h; j++) {
                    hash = (hash ^ cv_px[j]) * 16777619u;
                    pixels++;
                }
            }
    /* Reference: the original SLOOP 2.8.5 2-bit atlas renderer. */
    int bad = hash != 0x743B24F8u || pixels != 5283840u;
    printf("icons: %u, %u canvas pixels, hash %08x%s\n", FELUCCA_ICONS_N, pixels, hash,
           bad ? " FAIL" : " (identical)");
    return !!bad;
#else
    puts("icons: skipped (not the original atlas)");
    return 0;
#endif
}
