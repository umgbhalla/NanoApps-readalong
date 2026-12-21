#ifndef SILVER_HOME_REQUEST_H
#define SILVER_HOME_REQUEST_H
#include "hb_home.h"

static inline int take_home_request(hb_shared_t *s, uint32_t app)
{
    uint32_t owner = __atomic_exchange_n(&s->home_request, 0, __ATOMIC_ACQUIRE);
    return owner && owner == app && owner == s->foreground;
}

static inline void cancel_home_request(hb_shared_t *s)
{
    __atomic_store_n(&s->home_request, 0, __ATOMIC_RELEASE);
}
#endif
