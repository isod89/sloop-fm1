#pragma once
#include <stdint.h>
#include "bootguard.h"

#define SLOOP_WIFI_BOOT_DELAY_MS 1500u
#define SW_BC_MAGIC              0x57494649u /* "WIFI" */

typedef struct {
    uint32_t magic;
    uint8_t in_init;
    uint8_t last_bad;
    uint8_t pad[2];
} sw_boot_guard_t;

static inline uint8_t sw_boot_begin(volatile sw_boot_guard_t *g,
                                    const bootguard_t *bg,
                                    uint8_t *enabled,
                                    uint8_t *boot_pending)
{
    if (g->magic != SW_BC_MAGIC) {
        g->magic = SW_BC_MAGIC;
        g->in_init = 0u;
        g->last_bad = 0u;
    }
    if (g->in_init) {
        g->last_bad = 1u;
        g->in_init = 0u;
    }
    if ((bg && bg->failed > 0u) || g->last_bad) {
        if (boot_pending)
            *boot_pending = 0u;
        if (enabled)
            *enabled = 0u;
        return 0u;
    }
    if (boot_pending)
        *boot_pending = 1u;
    if (enabled)
        *enabled = 1u;
    return 1u;
}

static inline void sw_boot_init_enter(volatile sw_boot_guard_t *g)
{
    g->in_init = 1u;
}

static inline void sw_boot_init_ok(volatile sw_boot_guard_t *g)
{
    g->in_init = 0u;
    g->last_bad = 0u;
}

static inline void sw_boot_clear_bad(volatile sw_boot_guard_t *g)
{
    g->last_bad = 0u;
}

static inline void sw_boot_healthy(volatile sw_boot_guard_t *g)
{
    g->last_bad = 0u;
}
