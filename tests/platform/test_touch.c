#include <assert.h>
#include <stdio.h>
#include "hb_touch2.h"
static hb_shared_t s;
hb_shared_t *hb_shared = &s;

int main(void)
{
    hb_touch_snap_t *snap = &s.touch_snap;
    hb_touch2_t t;
    hb_gesture_t g = {0};
    assert(!hb_touch2_read(&t));
    snap->magic = HB_TOUCH_SNAP_MAGIC;
    snap->seq = UINT32_MAX;
    for (int i = 0; i < 8; ++i) snap->finger[i][1] = HB_TOUCH_SNAP_EMPTY;
    snap->finger[7][0] = 5;
    snap->finger[7][1] = 0;
    snap->finger[7][2] = 100;
    snap->finger[7][3] = 100;
    snap->finger[1][0] = 9;
    snap->finger[1][1] = 2;
    snap->finger[1][2] = 140;
    snap->finger[1][3] = 100;
    assert(hb_touch2_read(&t) && t.count == 2 && t.point[0].id == 5);
    assert(hb_touch2_update(&g, &t) == HB_GESTURE_BEGIN);
    assert(hb_touch2_update(&g, &t) == HB_GESTURE_IDLE);
    snap->seq++;
    snap->finger[1][2] = 100;
    snap->finger[1][3] = 180;
    assert(hb_touch2_read(&t) && hb_touch2_update(&g, &t) == HB_GESTURE_MOVE);
    assert(g.scale == 512 && g.rotation == 900 && g.x == 100 && g.y == 140);
    snap->seq++;
    snap->finger[1][0] = 10;
    assert(hb_touch2_read(&t) && hb_touch2_update(&g, &t) == HB_GESTURE_BEGIN);
    snap->seq++;
    snap->finger[2][1] = 0;
    assert(hb_touch2_read(&t) && t.count == 3 && hb_touch2_update(&g, &t) == HB_GESTURE_END);
    snap->finger[2][1] = 1;
    snap->finger[1][1] = 3;
    assert(hb_touch2_read(&t) && t.count == 1);
    snap->finger[7][2] = -1;
    assert(hb_touch2_read(&t) && !t.count);
    assert(hb_touch2_update(&g, NULL) == HB_GESTURE_IDLE);
    puts("PASS touch: magic, slots, identity, wrap, scale, rotation, lift");
}
