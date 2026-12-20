#ifndef HB_FEEDBACK_H
#define HB_FEEDBACK_H
#include "hb_shared.h"

enum { HB_VOLUME_CHANGED = 1, HB_PLAY_DOWN = 2, HB_PLAY_UP = 4 };
typedef struct {
    uint32_t level, maximum, changed_us, down_us, up_us;
    int valid, down;
} hb_feedback_t;

/* Zero-initialize once. UI task only. The initial volume counts as a change.
 * Timestamps are observations, modulo 2^32 microseconds. No key claim needed. */
unsigned hb_feedback_poll(hb_feedback_t *state);

/* Available only in experimental residents. The default build refuses. */
static inline int hb_feedback_custom_hud(int on)
{
    if (!hb_shared || hb_shared->platform != HB_PLATFORM ||
        !(hb_shared->services & HB_SERVICE_HUD_TEST) || !hb_shared->foreground) return 0;
    hb_shared->hud_owner = on ? hb_shared->foreground : 0;
    return 1;
}
#endif
