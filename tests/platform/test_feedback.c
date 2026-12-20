#include "hb_sdk.h"
#include "hb_feedback.h"
#include <assert.h>
#include <stdio.h>

static uint32_t now, level, limit;
static bool pressed;
int read_volume(uint32_t *v, uint32_t *m) { *v = level; *m = limit; return limit != 0; }
uint32_t hb_time_uptime_us(void) { return now; }
bool hb_button_pressed(hb_button_t b) { assert(b == HB_BTN_PLAY_PAUSE); return pressed; }

int main(void)
{
    hb_feedback_t f = {0};
    assert(!hb_feedback_poll(&f) && !f.valid);
    level = 80;
    limit = 256;
    assert(hb_feedback_poll(&f) == HB_VOLUME_CHANGED && f.level == 80);
    assert(!hb_feedback_poll(&f));
    pressed = true;
    now = UINT32_MAX - 10;
    limit = 168;
    assert(hb_feedback_poll(&f) == (HB_VOLUME_CHANGED|HB_PLAY_DOWN));
    assert(f.maximum == 168 && f.down && f.down_us == now);
    now = 10;
    pressed = false;
    limit = 0;
    assert(hb_feedback_poll(&f) == HB_PLAY_UP && f.up_us - f.down_us == 21 && !f.valid);
    puts("PASS volume events, route change, independent button edges and wrap");
}
