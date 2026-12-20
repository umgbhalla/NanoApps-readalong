#ifndef HB_SERVICE_H
#define HB_SERVICE_H
#include "hb_shared.h"

/* Boot-lifetime native services. The magic identifies a service AND its ABI.
 * UI-thread calls are synchronous. A service copies any data it needs later.
 * The first word of a message is its operation. Only registered operations can load code. */
typedef struct {
    uint32_t magic, size;
    int (*send)(uint32_t caller, void *message);
} hb_service_api_t;
typedef const hb_service_api_t *(*hb_service_entry_t)(hb_shared_t *resident);

static inline int hb_service_call(uint32_t id, void *message, uint32_t bytes)
{
    return hb_shared && hb_shared->platform == HB_PLATFORM &&
           (hb_shared->services & HB_SERVICE_DIRECTORY) && hb_shared->foreground &&
           hb_shared->service && hb_shared->service(id, message, bytes);
}
#endif
