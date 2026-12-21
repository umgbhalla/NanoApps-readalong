#ifndef HB_AUDIO_POWER_H
#define HB_AUDIO_POWER_H
#include "hb_shared.h"
#include "hb_sdk.h"

/* One writer per player, serialized with its refill and controls. Refresh
 * during playback. Zero releases immediately. Keep zero reserved at wrap. */
static inline void hb_audio_power_publish(uint32_t *stamp, int playing)
{
    uint32_t now = playing ? hb_time_uptime_us() : 0;
    __atomic_store_n(stamp, playing && !now ? UINT32_MAX : now, __ATOMIC_RELEASE);
}

static inline int hb_audio_power(int playing)
{
    hb_shared_t *s = hb_shared;
    if (!s || s->platform != HB_PLATFORM || !(s->services & HB_SERVICE_AUDIO_POWER))
        return 0;
    hb_audio_power_publish(&s->surface_audio_us, playing);
    return 1;
}

static inline int hb_audio_power_live(uint32_t *stamp)
{
    uint32_t t = __atomic_load_n(stamp, __ATOMIC_ACQUIRE);
    if (!t) return 0;
    if (hb_time_uptime_us() - t < 5000000u) return 1;
    /* Clear expired votes so they cannot revive on the next timer wrap. */
    return !__atomic_compare_exchange_n(stamp, &t, 0, 0, __ATOMIC_ACQ_REL,
                                        __ATOMIC_ACQUIRE) && t != 0;
}
#endif
