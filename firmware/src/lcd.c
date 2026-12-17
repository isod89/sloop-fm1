/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* ST7789-class 240x240 panel on SPI1:
 * PC9 CLK, PC10 DO, PC7 CS, PC8 D/C, backlight PA2 active low. Polled DMA
 * transfers; every source buffer must be in RAM.
 * A pixel transfer is left running (lcd_busy): the next LCD access, or a write
 * to its source buffer (lcd_sync), waits for it, so the main loop works
 * while the last strip of a frame goes out. */
/* pins and SPI1: bsp/boards/fm1/fm1_lcd_hw.h */
#ifndef LCD_BAUD
#define LCD_BAUD 2u                /* lsb/(BAUD+1): 4 = 12 MHz; ALTER v0.64: 2 = 20 MHz (Romain 11/11: clean on his FM-1; the ST7789 takes 62 MHz) */
#endif

static uint8_t lcd_small[64];
static uint8_t lcd_busy;           /* a lcd_data DMA may still run; CS is low */

static void lcd_spin(uint32_t n)
{
    for (volatile uint32_t i = 0; i < n; i++)
        ;
}

#if BOARD_SMK37
/* SMK-37 Pro ST7789V 240x240: the stock v016 table with a SWRESET in
 * front (stock relies on the power-on reset) and NORON instead of its DISPOFF + 50 ms;
 * lcd_init sends DISPON after the clear. Same format as below. */
static const uint8_t LCD_SEQ[] = {
    0x01, 0,                     /* SWRESET */
    0x00, 1, 150,
    0x11, 0,                     /* SLPOUT */
    0x00, 1, 120,
    0x36, 1, 0x00,               /* MADCTL: top-left origin, RGB order */
    0x3A, 1, 0x55,               /* COLMOD: RGB565 */
    0xB2, 5, 0x0C, 0x0C, 0x00, 0x33, 0x33,
    0xB7, 1, 0x35,
    0xBB, 1, 0x32,
    0xC2, 1, 0x01,
    0xC3, 1, 0x15,
    0xC4, 1, 0x20,
    0xC6, 1, 0x0F,
    0xD0, 2, 0xA4, 0xA1,
    0xE0, 14, 0xD0, 0x08, 0x0E, 0x09, 0x09, 0x05, 0x31, 0x33, 0x48, 0x17, 0x14, 0x15, 0x31, 0x34,
    0xE1, 14, 0xD0, 0x08, 0x0E, 0x09, 0x09, 0x05, 0x31, 0x33, 0x48, 0x17, 0x14, 0x15, 0x31, 0x34,
    0x21, 0,                     /* INVON: IPS panel */
    0x13, 0,                     /* NORON */
};
#else
/* ST7789V init (0.6.1): M-VAVE's own register values, in the order M-VAVE's firmware sends them – display off, sleep
 * out, porch, gate, VCOM, the supplies, 60 Hz, both gammas, then pixel format, scan, one data line, full brightness,
 * inversion. Until 0.6 only reset, colour, scan and inversion went out and the rest stayed at the panel's defaults: the
 * first FM-1s look right with that, the newer ones (the FM-1/M-VAVE logo under the screen) come out washed out, without
 * reds, or blank. The values and the order as Jake Handy found them for h1 (github.com/jakehandy/h1, 0.3.1).
 * The clock stays at 12 MHz (LCD_BAUD 4), M-VAVE's own. Format: cmd, n, n data bytes; cmd 0x00 = wait (~ms). */
static const uint8_t LCD_SEQ[] = {
    0x01, 0,                     /* SWRESET */
    0x00, 1, 150,
    0x28, 0,                     /* DISPOFF */
    0x00, 1, 100,
    0x11, 0,                     /* SLPOUT */
    0x00, 1, 120,
    0xB2, 5, 0x0C, 0x0C, 0x0C, 0x00, 0x33,   /* PORCTRL */
    0xB7, 1, 0x56,               /* GCTRL */
    0xBB, 1, 0x18,               /* VCOMS */
    0xC0, 1, 0x2C,               /* LCMCTRL */
    0xC2, 1, 0x01,               /* VDVVRHEN */
    0xC3, 1, 0x1F,               /* VRHS */
    0xC4, 1, 0x20,               /* VDVS */
    0xC6, 1, 0x0F,               /* FRCTRL2: 60 Hz */
    0xD0, 2, 0xA6, 0xA1,         /* PWCTRL1 */
    0xE0, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,   /* PVGAMCTRL */
    0xE1, 14, 0xD0, 0x0D, 0x14, 0x0B, 0x0B, 0x07, 0x3A, 0x44, 0x50, 0x08, 0x13, 0x13, 0x2D, 0x32,   /* NVGAMCTRL */
    0x36, 1, 0x00,               /* MADCTL: top-left origin, RGB order */
    0x3A, 1, 0x55,               /* COLMOD: RGB565 */
    0xE7, 1, 0x00,               /* SPI2EN: one data line */
    0x51, 1, 0xFF,               /* WRDISBV: full brightness */
    0x21, 0,                     /* INVON: IPS panel */
    0x13, 0,                     /* NORON */
};
#endif

/* ALTER (v0.63, the bench: where a frame's time goes) the time spent waiting for the screen's transfers, the pixels sent */
static uint32_t lcd_wait_tk, lcd_px;

static void lcd_sync(void)          /* finish the running transfer (before touching its buffer) */
{
    uint32_t t;
    if (!lcd_busy)
        return;
    t = fm1_ticks();
    fm1_lcd_wait();
    lcd_wait_tk += fm1_ticks() - t;
    fm1_lcd_deselect();
    lcd_busy = 0;
}

static void lcd_cmd(uint8_t c)
{
    lcd_sync();
    fm1_lcd_send_cmd(c);
    fm1_lcd_wait();
    fm1_lcd_deselect();
}

static void lcd_data(const void *p, uint32_t n)
{
    if (!n)
        return;                    /* SPI_CNT = 0 never completes */
    lcd_sync();
    fm1_lcd_send_data(p, n);
    lcd_busy = 1;                  /* completed by lcd_sync */
}

static void lcd_window(uint32_t x0, uint32_t y0, uint32_t x1, uint32_t y1)
{
    lcd_sync();
    lcd_small[0] = (uint8_t)(x0 >> 8);
    lcd_small[1] = (uint8_t)x0;
    lcd_small[2] = (uint8_t)(x1 >> 8);
    lcd_small[3] = (uint8_t)x1;
    lcd_cmd(0x2A);
    lcd_data(lcd_small, 4);
    lcd_small[4] = (uint8_t)(y0 >> 8);       /* own bytes: the x transfer may still read [0..3] */
    lcd_small[5] = (uint8_t)y0;
    lcd_small[6] = (uint8_t)(y1 >> 8);
    lcd_small[7] = (uint8_t)y1;
    lcd_cmd(0x2B);
    lcd_data(lcd_small + 4, 4);
    lcd_cmd(0x2C);
}

static uint16_t lcd_fillbuf[240];

static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, n, k, sw = (uint16_t)((c >> 8) | (c << 8));
    if (!w || !h || x >= 240u || y >= 240u)
        return;
    if (x + w > 240u)
        w = 240u - x;
    if (y + h > 240u)
        h = 240u - y;
    lcd_sync();
    k = 240u / w * w;                       /* whole rows per transfer (narrow fills: one DMA) */
    for (i = 0; i < k; i++)
        lcd_fillbuf[i] = (uint16_t)sw;
    lcd_window(x, y, x + w - 1u, y + h - 1u);
    for (n = w * h; n; n -= k) {
        if (k > n)
            k = n;
        lcd_data(lcd_fillbuf, k * 2u);
    }
}

static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    if (!w || !h)
        return;
    lcd_window(x, y, x + w - 1u, y + h - 1u);
    lcd_data(px, w * h * 2u);
    lcd_px += w * h;
}


static void lcd_init(void)
{
    uint32_t r, x;
    fm1_lcd_hw_init();
    lcd_spin(2000000u);
    for (r = 0; r < sizeof LCD_SEQ; r += 2u + LCD_SEQ[r + 1u]) {
        if (LCD_SEQ[r] == 0x00u) {                       /* pseudo command: wait */
            lcd_spin(LCD_SEQ[r + 2u] * 25000u);          /* ~1 ms per unit (lcd_spin(3000000) ~ 120 ms) */
            continue;
        }
        lcd_cmd(LCD_SEQ[r]);
        for (x = 0; x < LCD_SEQ[r + 1u]; x++)
            lcd_small[x] = LCD_SEQ[r + 2u + x];
        if (LCD_SEQ[r + 1u])
            lcd_data(lcd_small, LCD_SEQ[r + 1u]);
    }
    fm1_lcd_baud(LCD_BAUD);
    lcd_fill(0, 0, 240, 240, 0);
    lcd_cmd(0x29);
	
}

/* MENU > SCREEN OFF (ui.c scr_frame): the panel dark while the sound goes on. s 0: DISPOFF, SLPIN; 1: SLPOUT (the
 * panel wants 120 ms after it, and 120 ms after SLPIN before it: ui.c waits, a frame at a time, never here); 2: DISPON
 * (after the frame that redrew it all). The panel keeps its RAM asleep, but the UI redraws everything before it shows
 * (ui.force). The backlight stays on: PA2 is also the key matrix 595's /OE, so with it
 * high no button, key or knob reads and nothing could wake the screen (#157 follow-up, found on 1.1.5) */
static void lcd_power(uint32_t s)
{
    if (s == 1u)
        lcd_cmd(0x11);                             /* SLPOUT */
    else if (s == 2u)
        lcd_cmd(0x29);                             /* DISPON */
    else {
        lcd_cmd(0x28);                             /* DISPOFF */
        lcd_cmd(0x10);                             /* SLPIN */
    }
}
/* the crash screen, UPDATE, UBOOT: the panel on at once if SCREEN OFF had it asleep (blocking, ~240 ms; the IRQs
 * left as they are: the crash handler calls it) */
static void lcd_wake_now(void)
{
    lcd_spin(3000000u);                            /* (120 ms after a SLPIN) */
    lcd_cmd(0x11);
    lcd_spin(3000000u);
    lcd_cmd(0x29);
    fm1_lcd_backlight(1);
}
