/* SPDX-License-Identifier: GPL-3.0-only */
/* The packed splash must render the exact original RGB565 image in two bands. */
#include <stdint.h>
#include <stdio.h>

static uint32_t hash = 0x811C9DC5u, pixels, bands, bad;
static void lcd_sync(void) {}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    (void)x; (void)y; (void)w; (void)h; (void)c;
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *p)
{
    bad += x != 0u || y != 10u + pixels / 240u || w != 240u || !h || h > 120u;
    for (uint32_t i = 0; i < w * h; i++)
        hash = (hash ^ p[i]) * 16777619u;
    pixels += w * h;
    bands++;
}
#define __attribute__(x)                       /* host build: ignore device sections */
#include "../firmware/src/gfx.c"
#define FELUCCA_VERSION "test"
#include "../firmware/src/splash.c"

int main(void)
{
    sloop_logo_draw(10u);
    /* Reference: the SLOOP 2.8.5 RLE renderer, with the original uncompressed asset. */
    bad += hash != 0x48C0927Du || pixels != 240u * 188u || bands != 2u;
    printf("splash: %u pixels, %u bands, hash %08x%s\n", pixels, bands, hash, bad ? " FAIL" : " (identical)");
    return !!bad;
}
