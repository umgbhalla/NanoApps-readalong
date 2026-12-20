#include "hb_sdk.h"
#include "hb_touch2.h"

static hb_gesture_t gesture;
static lv_obj_t *tile, *readout;

static void draw(void)
{
    static const int arrow[][2] = {
        {-38,-10}, {6,-10}, {6,-26}, {40,0}, {6,26}, {6,10}, {-38,10}, {-38,-10}
    };
    static lv_point_precise_t points[8];
    for (int i = 0; i < 8; ++i)
        points[i] = hb_touch2_transform(&gesture, arrow[i][0], arrow[i][1], 120, 210);
    lv_line_set_points(tile, points, 8);
    lv_obj_invalidate(tile);
}

static void frame(void)
{
    hb_touch2_t t;
    if (!hb_touch2_read(&t)) return;
    int event = hb_touch2_update(&gesture, &t);
    if (event == HB_GESTURE_IDLE) return;
    draw();
    hb_trace_log(event == HB_GESTURE_BEGIN ? "T2BEGIN" :
                 event == HB_GESTURE_END ? "T2END" : "T2MOVE",
                 gesture.scale, gesture.rotation);
    lv_label_set_text_fmt(readout, "%d%%    %d deg", gesture.scale*100/256,
                          gesture.rotation/10);
}

HB_APP_ENTRY(payload_entry)
{
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x101b32), 0);
    lv_obj_set_style_text_color(screen, lv_color_white(), 0);
    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "Pinch and rotate");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 30);
    tile = lv_line_create(screen);
    lv_obj_set_size(tile, 240, 400);
    lv_obj_set_style_line_color(tile, lv_color_hex(0x61bcff), 0);
    lv_obj_set_style_line_width(tile, 6, 0);
    lv_obj_set_style_line_rounded(tile, true, 0);
    draw();
    readout = lv_label_create(screen);
    lv_label_set_text(readout, "100%    0 deg");
    lv_obj_align(readout, LV_ALIGN_BOTTOM_MID, 0, -32);
    hb_lv_set_frame_cb(frame);
}
