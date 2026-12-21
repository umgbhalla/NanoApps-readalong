#include <assert.h>
#include <stdio.h>
#include "home.h"

hb_shared_t *hb_shared;
int main(void)
{
    hb_shared_t s = {0};
    assert(!hb_app_request_home());
    hb_shared = &s;
    s.foreground = 7;
    assert(!hb_app_request_home());
    s.platform = HB_PLATFORM;
    assert(!hb_app_request_home());
    s.services = HB_SERVICE_HOME;
    assert(hb_app_request_home() && !hb_app_request_home());
    assert(!take_home_request(&s,8) && !take_home_request(&s,7));
    assert(hb_app_request_home() && take_home_request(&s,7));
    assert(!take_home_request(&s,7));
    assert(hb_app_request_home());
    cancel_home_request(&s);
    assert(!take_home_request(&s,7));
    s.foreground = 0;
    assert(!hb_app_request_home());
    uint16_t pixel = 0;
    assert(!hb_launch_snapshot(&pixel, HB_LAUNCH_PIXELS));
    s.foreground = 3;
    assert(!hb_launch_snapshot(&pixel, HB_LAUNCH_PIXELS));
    s.services |= HB_SERVICE_LAUNCH;
    assert(!hb_launch_snapshot(NULL, HB_LAUNCH_PIXELS));
    assert(!hb_launch_snapshot(&pixel, HB_LAUNCH_PIXELS - 1));
    uint32_t lcd[14] = {[1]=16, [8]=0x2107ff, [10]=240, [12]=0x00f001b0};
    assert(hb_launch_window_ok(lcd, 0x0bec3f00));
    assert(!hb_launch_window_ok(lcd, 0x08000001));
    assert(!hb_launch_window_ok(lcd, 0x0bffffff));
    assert(!hb_launch_window_ok(lcd, 0x0bfffffc));
    assert(!hb_launch_window_ok(lcd, 0));
    for (unsigned i = 8; i <= 13; ++i) {
        if (i == 9) continue;
        lcd[i] ^= 0x100;
        assert(!hb_launch_window_ok(lcd, 0x0bec3f00));
        lcd[i] ^= 0x100;
    }
    lcd[1] = 48;
    assert(!hb_launch_window_ok(lcd, 0x0bec3f00));
    for (unsigned c = 0; c < 65536; ++c) {
        uint32_t rgb = (c >> 11) << 19 | ((c >> 5) & 63) << 10 | (c & 31) << 3;
        assert(hb_launch_rgb565(0xff000000 | rgb) == c);
    }
    puts("PASS launch guards, geometry and 65536 RGB565 values");
    puts("PASS Home compatibility, duplicate, owner, cancellation and one-shot delivery");
}
