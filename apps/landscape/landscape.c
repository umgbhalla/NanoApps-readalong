/* App-local orientation and touch proof for 39A10023. */
#include "lvgl/lvgl.h"
#include "hb_sdk.h"
#include "hb_lv_surface.h"

extern unsigned int hb_lv_flush_us, hb_lv_flush_px;
static lv_obj_t *title, *pad;
static uint32_t us, pixels;
static int count[3], rotated, tapped;
static uint32_t tap_us;

static void touched(lv_event_t *event)
{
    (void)event;
    lv_point_t p;
    lv_indev_get_point(lv_indev_active(), &p);
    hb_trace_log("LANDTAP", p.x, p.y);
    ++tapped;
    tap_us = hb_time_uptime_us();
    lv_obj_set_style_bg_color(pad, lv_color_hex(0xf4b65e), 0);
    lv_label_set_text(title, "Touch received");
}

static void frame(void)
{
    int w = hb_lv_fb_width();
    unsigned i = rotated == 270 ? 2 : w == 432;
    if (hb_lv_flush_px - pixels == 240*432 && count[i] < 8) {
        hb_trace_log("LANDFLUS", rotated, hb_lv_flush_us-us);
        ++count[i];
    }
    pixels = hb_lv_flush_px;
    us = hb_lv_flush_us;
    if (count[i] < 8) lv_obj_invalidate(lv_screen_active());
    int next = hb_orientation();
    if (hb_orientation_changed()) hb_trace_log("LANDTURN", next, hb_time_uptime_us());
    if (tapped) {
        next = rotated;
        if (hb_time_uptime_us() - tap_us > 1500000u)
            next = tapped == 1 ? HB_LANDSCAPE_RIGHT : HB_PORTRAIT;
    }
    if (next != rotated && count[i] == 8 && hb_display_set_rotation(next)) {
        rotated = next;
        lv_label_set_text(title, next == 90 ? "Landscape left" :
                          next == 270 ? "Landscape right" : "Portrait");
        if (next == 270) lv_obj_set_style_bg_color(pad, lv_color_hex(0x41c6a6), 0);
        hb_trace_log("LANDSIZE", hb_lv_fb_width(), hb_lv_fb_height());
        int x = 62, y = 366;
        hb_display_map_touch(&x, &y);
        hb_trace_log("LANDMAP", x, y);
        hb_trace_log("LANDDIR", rotated,
                     hb_lv_framebuffer() == lv_display_get_user_data(lv_display_get_default()));
    }
}

HB_APP_ENTRY(payload_entry)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x122439), 0);
    title = lv_label_create(screen);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_label_set_text(title, "Portrait");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 32);
    pad = lv_obj_create(screen);
    lv_obj_set_size(pad, 100, 84);
    lv_obj_set_style_bg_color(pad, lv_color_hex(0x41c6a6), 0);
    lv_obj_set_style_border_width(pad, 0, 0);
    lv_obj_align(pad, LV_ALIGN_BOTTOM_RIGHT, -20, -20);
    lv_obj_add_event_cb(pad, touched, LV_EVENT_CLICKED, 0);
    lv_obj_t *text = lv_label_create(pad);
    lv_label_set_text(text, "Tap");
    lv_obj_center(text);
    int32_t sample[3];
    hb_accel_read_raw(sample);
    hb_trace_log("LANDXY", sample[0], sample[1]);
    hb_trace_log("LANDTIME", hb_time_uptime_us(), hb_orientation());
    hb_lv_set_frame_cb(frame);
}
