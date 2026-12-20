#ifndef HB_KEY_EDGES_H
#define HB_KEY_EDGES_H
#include "hb_sdk.h"

/* Drop-in physical side-key sampler. Works without a media claim or new
 * resident. Poll once per frame, independent of OS click recognition.
 * Time is the first observation in uptime microseconds, modulo 2^32.
 * A full press between two samples is invisible. Simultaneous changes
 * share a timestamp and are reported in physical top-to-bottom order. */
enum {
    HB_RAW_PLUS_DOWN = 1, HB_RAW_PLUS_UP,
    HB_RAW_PLAY_DOWN, HB_RAW_PLAY_UP,
    HB_RAW_MINUS_DOWN, HB_RAW_MINUS_UP
};
typedef struct { uint32_t code, seq, time_us; } hb_edge_t;
typedef struct { uint32_t seq, held; } hb_edges_t;

/* Start with a zeroed cursor. The caller provides room for three events. */
static inline unsigned hb_key_edges(hb_edges_t *cursor, hb_edge_t out[3])
{
    if (!cursor || !out) return 0;
    const hb_button_t buttons[] = {HB_BTN_VOL_UP, HB_BTN_PLAY_PAUSE, HB_BTN_VOL_DOWN};
    uint32_t now = hb_time_uptime_us();
    unsigned n = 0;
    for (unsigned i = 0; i < 3; ++i) {
        unsigned bit = 1u << i;
        unsigned down = hb_button_pressed(buttons[i]) ? bit : 0;
        if ((cursor->held & bit) == down) continue;
        cursor->held ^= bit;
        out[n].code = 2*i + (down ? 1 : 2);
        out[n].seq = ++cursor->seq;
        out[n++].time_us = now;
    }
    return n;
}
#endif
