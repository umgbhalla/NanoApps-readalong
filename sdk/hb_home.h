#ifndef HB_HOME_H
#define HB_HOME_H
#include "hb_shared.h"

/* Call once on gesture release from a foreground surface. Return 1 when
 * queued, 0 for unsupported, inactive or already pending. Return from the
 * frame normally. RetailOS owns navigation and the usual exit callback. */
static inline int hb_app_request_home(void)
{
    hb_shared_t *s = hb_shared;
    if (!s || s->platform != HB_PLATFORM || !(s->services & HB_SERVICE_HOME) ||
        !s->foreground) return 0;
    uint32_t empty = 0;
    return __atomic_compare_exchange_n(&s->home_request, &empty, s->foreground,
                                        0, __ATOMIC_RELEASE, __ATOMIC_RELAXED);
}

#define HB_LAUNCH_PIXELS (240u * 432u)

static inline uint16_t hb_launch_rgb565(uint32_t c)
{
    return (uint16_t)(((c >> 8) & 0xf800u) | ((c >> 5) & 0x7e0u) | ((c >> 3) & 31u));
}

static inline int hb_launch_window_ok(const volatile uint32_t *lcd, uint32_t base)
{
    return (lcd[1] & 0x30u) == 0x10u && ((lcd[8] >> 8) & 15u) == 7u &&
           (lcd[10] & 0xfffu) == 240u && !lcd[11] && lcd[12] == 0x00f001b0u &&
           !lcd[13] && !(base & 3u) && base >= 0x08000000u &&
           base <= 0x0c000000u - HB_LAUNCH_PIXELS * 4u;
}

/* Copy LCD window zero into caller-owned, tightly packed RGB565. Only
 * during app initialization. On failure ignore the destination. */
static inline int hb_launch_snapshot(uint16_t *dst, uint32_t pixels)
{
    hb_shared_t *s = hb_shared;
    if (!s || s->platform != HB_PLATFORM || !(s->services & HB_SERVICE_LAUNCH) ||
        !s->foreground || !dst || ((uintptr_t)dst & 1u) || pixels < HB_LAUNCH_PIXELS)
        return 0;
    volatile const uint32_t *lcd = (volatile const uint32_t *)0x38900000u;
    for (int attempt = 0; attempt < 2; ++attempt) {
        uint32_t base = lcd[9] & 0x7fffffffu;
        if (!hb_launch_window_ok(lcd, base)) return 0;
        const volatile uint32_t *src = (const volatile uint32_t *)(uintptr_t)base;
        for (uint32_t i = 0; i < HB_LAUNCH_PIXELS; ++i)
            dst[i] = hb_launch_rgb565(src[i]);
        if ((lcd[9] & 0x7fffffffu) == base && hb_launch_window_ok(lcd, base)) return 1;
    }
    return 0;
}
#endif
