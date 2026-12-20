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
/* Transform local points into an LVGL line or polygon around (cx, cy).
 * Avoid offscreen transform layers on RGB565 builds. Use screen-sized inputs. */
static inline lv_point_precise_t hb_touch2_transform(const hb_gesture_t *g,
                                                     int x, int y, int cx, int cy)
{
    int angle = g->rotation / 10;
    int sn = lv_trigo_sin(angle), cs = lv_trigo_sin(angle + 90);
    int scale = g->scale ? g->scale : 256;
    int dx = ((x*cs - y*sn) >> 7) * scale;
    int dy = ((x*sn + y*cs) >> 7) * scale;
    return (lv_point_precise_t){cx + (dx >> 16), cy + (dy >> 16)};
}
#endif
#endif
