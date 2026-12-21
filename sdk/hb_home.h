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
#endif
