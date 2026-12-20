#ifndef HB_TOUCH2_H
#define HB_TOUCH2_H
#include "hb_shared.h"

typedef struct { int32_t id, x, y; } hb_contact_t;
typedef struct {
    uint32_t seq, count; /* count > 2 means ambiguous. Only two points stored. */
    hb_contact_t point[2];
} hb_touch2_t;

/* Non-destructive. Zero means missing or unstable snapshot. */
int hb_touch2_read(hb_touch2_t *out);

typedef struct {
    uint32_t seq;
    int valid, active, id0, id1;
    int distance, angle, base_scale, base_rotation;
    int scale, rotation, x, y; /* LVGL units: 256 = 1x, 900 = 90 degrees */
} hb_gesture_t;

enum { HB_GESTURE_IDLE, HB_GESTURE_BEGIN, HB_GESTURE_MOVE, HB_GESTURE_END };
/* Start with a zeroed tracker. Null input cancels a gesture. */
int hb_touch2_update(hb_gesture_t *g, const hb_touch2_t *touch);

#ifdef HB_LV_SURFACE_APP
#include "lvgl/lvgl.h"
/* Call on the LVGL frame callback. Set the target pivot once at creation. */
static inline int hb_touch2_transform(hb_gesture_t *g, lv_obj_t *obj)
{
    hb_touch2_t t;
    int event = hb_touch2_update(g, hb_touch2_read(&t) ? &t : NULL);
    if (event == HB_GESTURE_MOVE) {
        lv_obj_set_style_transform_scale(obj, g->scale, 0);
        lv_obj_set_style_transform_rotation(obj, g->rotation, 0);
    }
    return event;
}
#endif
#endif
