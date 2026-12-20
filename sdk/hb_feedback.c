#include "hb_sdk.h"
#include "hb_feedback.h"

#ifndef HB_FEEDBACK_TEST
static int read_volume(uint32_t *level, uint32_t *maximum)
{
    uintptr_t m = *(volatile uint32_t *)0x08812ce0u;
    if ((m & 3u) || m < 0x08000000u || m > 0x0bffff00u ||
        *(volatile uint32_t *)m != 0x087a04b0u ||
        *(volatile uint32_t *)0x087a0534u != 0x081e44adu) return 0;
    *maximum = ((uint32_t (*)(void *))0x081e44adu)((void *)m);
    *level = *(volatile uint32_t *)(m + 0x6c);
    return *maximum && *maximum <= 256 && *level <= *maximum;
}
#else
extern int read_volume(uint32_t *, uint32_t *);
#endif

unsigned hb_feedback_poll(hb_feedback_t *s)
{
    if (!s) return 0;
    uint32_t us = hb_time_uptime_us(), level, max;
    unsigned events = 0;
    int down = hb_button_pressed(HB_BTN_PLAY_PAUSE);
    if (down != s->down) {
        s->down = down;
        if (down) s->down_us = us;
        else s->up_us = us;
        events |= down ? HB_PLAY_DOWN : HB_PLAY_UP;
    }
    if (!read_volume(&level, &max)) s->valid = 0;
    else if (!s->valid || level != s->level || max != s->maximum) {
        s->level = level;
        s->maximum = max;
        s->changed_us = us;
        s->valid = 1;
        events |= HB_VOLUME_CHANGED;
    }
    return events;
}
