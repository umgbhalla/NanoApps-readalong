#ifndef HB_LANDSCAPE_H
#define HB_LANDSCAPE_H
#include <stdint.h>

/* Landscape left means top of the device to the left. Rotate content
 * clockwise. Iterate physical rows so the slow framebuffer writes stream. */
static inline void hb_landscape_copy(unsigned int *dst, const unsigned int *src,
                                     int x1, int y1, int x2, int y2, int right)
{
    if (right) {
        for (int x = x2; x >= x1; --x) {
            unsigned int *d = dst + (431-x)*240 + y1;
            for (int y = y1; y <= y2; ++y)
                *d++ = src[y*432 + x] | 0xff000000u;
        }
        return;
    }
    for (int x = x1; x <= x2; ++x) {
        unsigned int *d = dst + x*240 + 239-y2;
        for (int y = y2; y >= y1; --y)
            *d++ = src[y*432 + x] | 0xff000000u;
    }
}
#endif
