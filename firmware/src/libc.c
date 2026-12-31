/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* The few libc routines the compiler may call implicitly (struct copies,
 * zeroing). Freestanding: no other libc. */
#include <stdint.h>

/* The aligned fast paths can read and write objects of any declared type. */
typedef uint32_t mem_word_t __attribute__((__may_alias__));

void *memset(void *d, int c, unsigned n)
{
    unsigned char *p = d;
    unsigned char b = (unsigned char)c;
    if ((((uintptr_t)p & 3u) == 0u) && n >= 4u) {
        uint32_t w = (uint32_t)b * 0x01010101u;
        mem_word_t *wp = (mem_word_t *)(void *)p;
        for (; n >= 4u; n -= 4u)
            *wp++ = w;
        p = (unsigned char *)wp;
    }
    while (n--)
        *p++ = b;
    return d;
}

void *memcpy(void *d, const void *s, unsigned n)
{
    unsigned char *p = d;
    const unsigned char *q = s;
    if (((((uintptr_t)p | (uintptr_t)q) & 3u) == 0u) && n >= 4u) {
        mem_word_t *wp = (mem_word_t *)(void *)p;
        const mem_word_t *wq = (const mem_word_t *)(const void *)q;
        for (; n >= 4u; n -= 4u)
            *wp++ = *wq++;
        p = (unsigned char *)wp;
        q = (const unsigned char *)wq;
    }
    while (n--)
        *p++ = *q++;
    return d;
}

int memcmp(const void *a, const void *b, unsigned n)
{
    const unsigned char *p = a, *q = b;
    for (; n; n--, p++, q++)
        if (*p != *q)
            return *p - *q;
    return 0;
}

static int str_eq(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static unsigned str_len(const char *s)
{
    unsigned n = 0;
    while (s[n])
        n++;
    return n;
}

static void str_cpy(char *d, const char *s, unsigned max)
{
    unsigned i = 0;
    while (s[i] && i + 1 < max) {
        d[i] = s[i];
        i++;
    }
    d[i] = 0;
}

/* decimal with an optional fixed point: fmt_fix(buf, -63, 1) -> "-6.3" */
static void fmt_fix(char *b, int32_t v, int decimals)
{
    char t[12];
    int n = 0, neg = v < 0, i;
    uint32_t u = (uint32_t)(neg ? -v : v);
    do {
        t[n++] = (char)('0' + u % 10u);
        u /= 10u;
        if (n == decimals)
            t[n++] = '.';
    } while (u || n <= decimals);
    if (neg)
        t[n++] = '-';
    for (i = 0; i < n; i++)
        b[i] = t[n - 1 - i];
    b[n] = 0;
}

static void fmt_int(char *b, int32_t v) { fmt_fix(b, v, 0); }

static uint32_t rng_state = 0x1234567u;
static uint32_t rng(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return rng_state;
}
