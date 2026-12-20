#ifndef HB_KEYS_DISPATCH_H
#define HB_KEYS_DISPATCH_H
#include "hb_keys.h"

/* The resident is the sole producer. A legacy reader claims with 1 and
 * sees the old action=1,seq format. Re-advertise v2 on app teardown. */
static inline void hb_keys_reset(hb_shared_t *s)
{
    __atomic_store_n(&s->ra_media.claim, 0, __ATOMIC_RELEASE);
    s->foreground = s->key_owner = 0;
    s->key_version = 2;
    s->key_capacity = HB_KEYS_COUNT;
    s->ra_media.action = HB_KEYS_V2;
    s->ra_media.magic = HB_RA_MEDIA_MAGIC;
}

static inline int hb_key_equal(const char *a, const char *b)
{
    while (*a && *a == *b) { ++a; ++b; }
    return *a == *b;
}

static inline uint32_t hb_key_classify(const char *name)
{
    const char *prefix = "Handle";
    while (*prefix && *prefix == *name) { ++prefix; ++name; }
    if (*prefix) return 0;
    prefix = *name == 'M' ? "MikeyCenter" : "PlayPause";
    while (*prefix && *prefix == *name) { ++prefix; ++name; }
    if (*prefix) return 0;
    if (!*name) return HB_KEY_SINGLE;
    if (hb_key_equal(name, "DoubleClick")) return HB_KEY_DOUBLE;
    if (hb_key_equal(name, "TripleClick")) return HB_KEY_TRIPLE;
    if (hb_key_equal(name, "Released")) return HB_KEY_RELEASE;
    if (hb_key_equal(name, "PressAndHold")) return HB_KEY_HOLD;
    if (hb_key_equal(name, "DoubleClickAndHold")) return HB_KEY_DOUBLE_HOLD;
    if (hb_key_equal(name, "TripleClickAndHold")) return HB_KEY_TRIPLE_HOLD;
    return 0;
}

/* Return 1 only when the original dispatcher must not run. A capability
 * query never advances a sequence or touches a ring entry. */
static inline int hb_key_dispatch(hb_shared_t *s, uint32_t app_id,
                                  const char *name, int query)
{
    if (!name || !app_id || app_id != s->foreground || !s->key_armed || s->ra_media.magic != HB_RA_MEDIA_MAGIC)
        return 0;
    uint32_t claim = __atomic_load_n(&s->ra_media.claim, __ATOMIC_ACQUIRE);
    if (claim == 3) {
        if (s->key_owner != app_id) return 0;
    } else if (app_id != 0x1009d54eu || (claim != 1 && claim != 2)) return 0;
    uint32_t code = hb_key_classify(name);
    if (!code) return 0;
    int legacy_passthrough = claim < 3 && code > HB_KEY_TRIPLE;
    if (query) return !legacy_passthrough;
    uint32_t when = hb_time_uptime_us();
    hb_trace_log("RAKEYEV", code, when);
    if (legacy_passthrough) return 0;

    uint32_t next = s->ra_media.seq + 1u;
    if (claim == 1) {
        if (code != HB_KEY_SINGLE) return 1;
        s->ra_media.action = HB_KEY_SINGLE;
    } else {
        hb_key_event_t *slot = &s->events[next % HB_KEYS_COUNT];
        /* Invalidate the previous generation before changing either field. */
        __atomic_store_n(&slot->seq, next - 1u, __ATOMIC_RELAXED);
        __atomic_thread_fence(__ATOMIC_RELEASE);
        __atomic_store_n(&slot->code, code, __ATOMIC_RELAXED);
        __atomic_store_n(&slot->time_us, when, __ATOMIC_RELAXED);
        __atomic_store_n(&slot->seq, next, __ATOMIC_RELEASE);
    }
    __atomic_store_n(&s->ra_media.seq, next, __ATOMIC_RELEASE);
    hb_trace_log("RAPHK   ", app_id, next);
    return 1;
}
#endif
