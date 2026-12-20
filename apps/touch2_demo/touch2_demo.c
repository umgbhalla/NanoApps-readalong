#include "hb_sdk.h"
#include "hb_touch2.h"

static hb_gesture_t gesture;
static lv_obj_t *tile, *readout;

static void frame(void)
{
    int event = hb_touch2_transform(&gesture, tile);
    if (event == HB_GESTURE_IDLE) return;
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
    tile = lv_obj_create(screen);
    lv_obj_set_size(tile, 88, 52);
    lv_obj_center(tile);
    lv_obj_set_style_transform_pivot_x(tile, 44, 0);
    lv_obj_set_style_transform_pivot_y(tile, 26, 0);
    lv_obj_set_style_bg_color(tile, lv_color_hex(0x3980ee), 0);
    lv_obj_set_style_border_width(tile, 0, 0);
    lv_obj_t *arrow = lv_label_create(tile);
    lv_label_set_text(arrow, LV_SYMBOL_RIGHT);
    lv_obj_center(arrow);
    readout = lv_label_create(screen);
    lv_label_set_text(readout, "100%    0 deg");
    lv_obj_align(readout, LV_ALIGN_BOTTOM_MID, 0, -32);
    hb_lv_set_frame_cb(frame);
}
