#ifndef HB_KEYS_H
#define HB_KEYS_H
#include "hb_shared.h"
#include <stddef.h>

enum {
    HB_KEY_SINGLE = 1, HB_KEY_DOUBLE, HB_KEY_TRIPLE, HB_KEY_RELEASE,
    HB_KEY_HOLD, HB_KEY_DOUBLE_HOLD, HB_KEY_TRIPLE_HOLD
};

#if defined(__arm__)
_Static_assert(offsetof(hb_shared_t, ra_media) == 0xe0, "legacy mailbox");
_Static_assert(offsetof(hb_shared_t, events) == 0xf8, "v2 ring");
#endif

/* One cursor per foreground app. Claim once on entry, poll from UI frames.
 * Released is the delayed-up notification, never a second single click. */
typedef struct { uint32_t owner, last, lost; } hb_keys_t;

static inline int hb_keys_claim(hb_keys_t *cursor)
{
    hb_shared_t *s = hb_shared;
    if (!cursor || !s || s->platform != HB_PLATFORM || !s->key_armed ||
        !s->foreground || s->ra_media.magic != HB_RA_MEDIA_MAGIC ||
        s->ra_media.action != HB_KEYS_V2 || s->key_version != 2 ||
        s->key_capacity != HB_KEYS_COUNT || s->ra_media.claim) return 0;
    cursor->owner = s->key_owner = s->foreground;
    cursor->last = __atomic_load_n(&s->ra_media.seq, __ATOMIC_ACQUIRE);
    cursor->lost = 0;
    __atomic_store_n(&s->ra_media.claim, 3, __ATOMIC_RELEASE);
    return 1;
}

static inline int hb_keys_owned(const hb_keys_t *cursor)
{
    hb_shared_t *s = hb_shared;
    return s && cursor && s->platform == HB_PLATFORM &&
           __atomic_load_n(&s->ra_media.claim, __ATOMIC_ACQUIRE) == 3 &&
           cursor->owner && cursor->owner == s->key_owner && cursor->owner == s->foreground;
}

static inline void hb_keys_release(hb_keys_t *cursor)
{
    if (!hb_keys_owned(cursor)) return;
    __atomic_store_n(&hb_shared->ra_media.claim, 0, __ATOMIC_RELEASE);
    hb_shared->key_owner = cursor->owner = 0;
}

static inline int hb_keys_poll(hb_keys_t *cursor, hb_key_event_t *out)
{
    if (!out || !hb_keys_owned(cursor)) return 0;
    uint32_t through = __atomic_load_n(&hb_shared->ra_media.seq, __ATOMIC_ACQUIRE);
    uint32_t n = through - cursor->last;
    if (!n) return 0;
    if (n > INT32_MAX) { cursor->last = through; return 0; }
    if (n > HB_KEYS_COUNT) {
        cursor->lost += n - HB_KEYS_COUNT;
        cursor->last = through - HB_KEYS_COUNT;
    }
    uint32_t want = cursor->last + 1;
    hb_key_event_t *slot = &hb_shared->events[want % HB_KEYS_COUNT];
    if (__atomic_load_n(&slot->seq, __ATOMIC_ACQUIRE) != want) return 0;
    uint32_t code = __atomic_load_n(&slot->code, __ATOMIC_RELAXED);
    uint32_t when = __atomic_load_n(&slot->time_us, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if (__atomic_load_n(&slot->seq, __ATOMIC_RELAXED) != want) return 0;
    cursor->last = want;
    *out = (hb_key_event_t){want, code, when};
    return 1;
}
#endif
