#ifndef HB_POSITION_H
#define HB_POSITION_H
#include "hb_service.h"

/* The most recently published listening position, shared until reboot.
 * Unlike the audio player this snapshot survives an explicit stream close. */
#define HB_POSITION_V1 0x31534f50u
enum { HB_POSITION_READ, HB_POSITION_SAVE };
typedef struct {
    uint32_t op, track, publisher, seq;
    int32_t ms;
} hb_position_t;

static inline int hb_position(hb_position_t *m)
{
    return hb_service_call(HB_POSITION_V1, m, sizeof *m);
}
#endif
