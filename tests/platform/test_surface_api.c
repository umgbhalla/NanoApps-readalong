/* Compile a generic LVGL client against public SDK headers alone. */
#include "hb_home.h"
#include "hb_sdk.h"
#include "hb_lv_surface.h"

_Static_assert(HB_LAUNCH_PIXELS == HB_SCREEN_W * HB_SCREEN_H, "physical Home image");

int capture_at_launch(uint16_t *pixels, uint32_t capacity)
{
    return hb_launch_snapshot(pixels, capacity);
}

int update_before_frame(void)
{
    int angle = hb_orientation();
    return hb_orientation_changed() && hb_display_set_rotation(angle);
}

int exit_on_release(void)
{
    return hb_app_request_home();
}
