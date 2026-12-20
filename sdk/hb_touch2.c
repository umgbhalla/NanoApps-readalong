#include "hb_touch2.h"

int hb_touch2_read(hb_touch2_t *out)
{
    if (!hb_shared || !out) return 0;
    volatile hb_touch_snap_t *snap = &hb_shared->touch_snap;
    if (__atomic_load_n(&snap->magic, __ATOMIC_ACQUIRE) != HB_TOUCH_SNAP_MAGIC) return 0;
    hb_touch2_t t = { .seq = __atomic_load_n(&snap->seq, __ATOMIC_ACQUIRE) };
    for (int i = 0; i < 8; ++i) {
        volatile int32_t *f = snap->finger[i];
        int status = f[1];
        if (status != 0 && status != 2) continue;
        hb_contact_t p = {f[0], f[2], f[3]};
        if ((unsigned)p.x >= 240 || (unsigned)p.y >= 432) continue;
        if (t.count < 2) t.point[t.count] = p;
        ++t.count;
    }
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if (t.seq != snap->seq || snap->magic != HB_TOUCH_SNAP_MAGIC) return 0;
    if (t.count == 2 && t.point[0].id > t.point[1].id) {
        hb_contact_t tmp = t.point[0];
        t.point[0] = t.point[1];
        t.point[1] = tmp;
    }
    *out = t;
    return 1;
}

/* The display diagonal is under 512 px. */
static int length(int x, int y)
{
    int r = 0, squared = x*x + y*y;
    for (int bit = 256; bit; bit >>= 1)
        if ((r+bit)*(r+bit) <= squared) r += bit;
    return r;
}

/* atan(t) ~ t * (45 + 15.6 * (1 - t)) degrees on the first octant. */
static int angle(int x, int y)
{
    int a = x < 0 ? -x : x, b = y < 0 ? -y : y;
    int t = a > b ? b * 256 / a : a * 256 / b;
    int deg = t * (450 * 256 + 156 * (256 - t)) / 65536;
    if (b > a) deg = 900 - deg;
    if (x < 0) deg = 1800 - deg;
    return y < 0 ? -deg : deg;
}

int hb_touch2_update(hb_gesture_t *g, const hb_touch2_t *t)
{
    if (!g) return HB_GESTURE_IDLE;
    if (t && g->valid && g->seq == t->seq) return HB_GESTURE_IDLE;
    g->valid = t != 0;
    if (t) g->seq = t->seq;
    if (t && t->count == 2) {
        hb_contact_t a = t->point[0], b = t->point[1];
        if (a.id != b.id && (unsigned)a.x < 240 && (unsigned)b.x < 240 &&
            (unsigned)a.y < 432 && (unsigned)b.y < 432) {
            int dx = b.x-a.x, dy = b.y-a.y;
            int d = length(dx, dy);
            if (d >= 6) {
                int theta = angle(dx, dy);
                g->x = (a.x+b.x)/2;
                g->y = (a.y+b.y)/2;
                if (!g->active || a.id != g->id0 || b.id != g->id1) {
                    g->active = 1;
                    g->id0 = a.id;
                    g->id1 = b.id;
                    g->distance = d;
                    g->angle = theta;
                    if (!g->scale) g->scale = 256;
                    g->base_scale = g->scale;
                    g->base_rotation = g->rotation;
                    return HB_GESTURE_BEGIN;
                }
                int scale = g->base_scale * d / g->distance;
                g->scale = scale < 64 ? 64 : scale > 1024 ? 1024 : scale;
                g->rotation = (g->base_rotation + theta - g->angle + 3600) % 3600;
                return HB_GESTURE_MOVE;
            }
        }
    }
    int was = g->active;
    g->active = 0;
    return was ? HB_GESTURE_END : HB_GESTURE_IDLE;
}
