#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../firmware/src/bootguard.h"
#include "../firmware/src/wifi_boot.h"

static void test_cold_power_on(void)
{
    bootguard_t bg;
    sw_boot_guard_t g;
    uint8_t enabled = 0u, boot_pending = 0u, start;
    uint32_t mode;

    /* Uninitialized SRAM garbage on cold power-on (even bogus in_init/last_bad). */
    memset(&bg, 0xA5, sizeof(bg));
    g.magic = 0x12345678u;
    g.in_init = 1u;
    g.last_bad = 1u;

    mode = bootguard_begin(&bg);
    assert(mode == BOOT_NORMAL);
    assert(bg.failed == 0u);

    start = sw_boot_begin(&g, &bg, &enabled, &boot_pending);
    assert(start == 1u);
    assert(enabled == 1u);
    assert(boot_pending == 1u);
    assert(g.magic == SW_BC_MAGIC);
    assert(g.in_init == 0u);
    assert(g.last_bad == 0u);
}

static void test_wdt_hang_skips_autostart_without_rescue(void)
{
    bootguard_t bg;
    sw_boot_guard_t g;
    uint8_t enabled = 1u, boot_pending = 1u, start;
    uint32_t mode;

    memset(&bg, 0, sizeof(bg));
    memset(&g, 0, sizeof(g));

    assert(bootguard_begin(&bg) == BOOT_NORMAL);
    assert(sw_boot_begin(&g, &bg, &enabled, &boot_pending) == 1u);
    assert(enabled == 1u && boot_pending == 1u);

    /* Simulate entering Wi-Fi RF init and suffering a WDT reset/crash. */
    sw_boot_init_enter(&g);
    assert(g.in_init == 1u);

    /* Second boot: bootguard sees failed=1 (still BOOT_NORMAL, NOT BOOT_RECOVERY). */
    mode = bootguard_begin(&bg);
    assert(mode == BOOT_NORMAL);
    assert(bg.failed == 1u);

    start = sw_boot_begin(&g, &bg, &enabled, &boot_pending);
    assert(start == 0u);
    assert(enabled == 0u);
    assert(boot_pending == 0u);
    assert(g.in_init == 0u);
    assert(g.last_bad == 1u);

    /* Even if bootguard were clean while last_bad persists across warm reset, keep Wi-Fi off. */
    bg.failed = 0u;
    start = sw_boot_begin(&g, &bg, &enabled, &boot_pending);
    assert(start == 0u);
    assert(enabled == 0u);
    assert(boot_pending == 0u);
    assert(g.last_bad == 1u);

    /* Healthy 30s uptime clears bootguard + last_bad so next boot resumes auto-start. */
    bg.failed = 1u;
    bootguard_clear(&bg);
    sw_boot_healthy(&g);
    assert(bg.failed == 0u);
    assert(g.last_bad == 0u);

    mode = bootguard_begin(&bg);
    assert(mode == BOOT_NORMAL);
    start = sw_boot_begin(&g, &bg, &enabled, &boot_pending);
    assert(start == 1u);
    assert(enabled == 1u);
    assert(boot_pending == 1u);
}

static void test_manual_toggle_and_unrelated_failure(void)
{
    bootguard_t bg;
    sw_boot_guard_t g;
    uint8_t enabled = 0u, boot_pending = 0u;

    memset(&bg, 0, sizeof(bg));
    memset(&g, 0, sizeof(g));

    assert(bootguard_begin(&bg) == BOOT_NORMAL);
    assert(sw_boot_begin(&g, &bg, &enabled, &boot_pending) == 1u);

    /* Normal RF init completion clears in_init and last_bad. */
    g.last_bad = 1u;
    sw_boot_init_enter(&g);
    sw_boot_init_ok(&g);
    assert(g.in_init == 0u);
    assert(g.last_bad == 0u);

    /* Simulate previous bad Wi-Fi init, then manual toggle ON clearing last_bad. */
    g.last_bad = 1u;
    sw_boot_clear_bad(&g);
    assert(g.last_bad == 0u);
    bootguard_clear(&bg);
    assert(bootguard_begin(&bg) == BOOT_NORMAL);
    assert(sw_boot_begin(&g, &bg, &enabled, &boot_pending) == 1u);
    assert(enabled == 1u && boot_pending == 1u);

    /* Unrelated early crash (bootguard.failed > 0 with clean sw_boot_guard) also defers Wi-Fi. */
    bg.failed = 1u;
    assert(sw_boot_begin(&g, &bg, &enabled, &boot_pending) == 0u);
    assert(enabled == 0u && boot_pending == 0u);

    bootguard_clear(&bg);
    sw_boot_healthy(&g);
    assert(bootguard_begin(&bg) == BOOT_NORMAL);
    assert(sw_boot_begin(&g, &bg, &enabled, &boot_pending) == 1u);
    assert(enabled == 1u && boot_pending == 1u);
}

static void test_manual_rescue_key(void)
{
    assert(bootguard_manual(1u) == 1); /* OCT- alone enters manual rescue */
    assert(bootguard_manual(0u) == 0); /* no keys */
    assert(bootguard_manual(2u) == 0); /* OCT+ alone */
    assert(bootguard_manual(3u) == 0); /* OCT- + OCT+ keeps panel calibration */
}

int main(void)
{
    test_cold_power_on();
    test_wdt_hang_skips_autostart_without_rescue();
    test_manual_toggle_and_unrelated_failure();
    test_manual_rescue_key();
    puts("wifi_boot_test: all assertions passed");
    return 0;
}
