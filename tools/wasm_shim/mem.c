/* SPDX-License-Identifier: GPL-3.0-only */
/* (tools/build_preview.py without Emscripten: clang --target=wasm32 + wasm-ld) the few libc calls the preview needs */
#include <stddef.h>
#include <stdint.h>

void *memcpy(void *d, const void *s, size_t n) {
  unsigned char *a = d;
  const unsigned char *b = s;
  if (n >= 4 && (((uintptr_t)a ^ (uintptr_t)b) & 3u) == 0) {
    while (((uintptr_t)a & 3u) != 0) { *a++ = *b++; n--; }
    uint32_t *aw = (uint32_t *)a;
    const uint32_t *bw = (const uint32_t *)b;
    while (n >= 4) { *aw++ = *bw++; n -= 4; }
    a = (unsigned char *)aw;
    b = (const unsigned char *)bw;
  }
  while (n--) *a++ = *b++;
  return d;
}

void *memmove(void *d, const void *s, size_t n) {
  unsigned char *a = d;
  const unsigned char *b = s;
  if ((uintptr_t)a < (uintptr_t)b) while (n--) *a++ = *b++;
  else { a += n; b += n; while (n--) *--a = *--b; }
  return d;
}

void *memset(void *d, int c, size_t n) {
  unsigned char *a = d;
  unsigned char v = (unsigned char)c;
  if (n >= 4) {
    while (((uintptr_t)a & 3u) != 0) { *a++ = v; n--; }
    uint32_t w = (uint32_t)v * 0x01010101u;
    uint32_t *aw = (uint32_t *)a;
    while (n >= 4) { *aw++ = w; n -= 4; }
    a = (unsigned char *)aw;
  }
  while (n--) *a++ = v;
  return d;
}

int memcmp(const void *x, const void *y, size_t n) {
  const unsigned char *a = x, *b = y;
  for (; n; n--, a++, b++) if (*a != *b) return *a - *b;
  return 0;
}
