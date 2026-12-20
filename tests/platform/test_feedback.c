#include "hb_sdk.h"
#include "hb_feedback.h"
#include "hb_key_edges.h"
#include <assert.h>
#include <stdio.h>

static uint32_t now, level, limit;
static bool pressed, plus, minus;
int read_volume(uint32_t *v, uint32_t *m) { *v = level; *m = limit; return limit != 0; }
uint32_t hb_time_uptime_us(void) { return now; }
bool hb_button_pressed(hb_button_t b) {
    if (b == HB_BTN_VOL_UP) return plus;
    if (b == HB_BTN_VOL_DOWN) return minus;
    assert(b == HB_BTN_PLAY_PAUSE);
    return pressed;
}

int main(void)
{
    hb_feedback_t f = {0};
    assert(!hb_feedback_poll(&f) && !f.valid);
    level = 80;
    limit = 256;
    assert(hb_feedback_poll(&f) == HB_VOLUME_CHANGED && f.level == 80);
    assert(!hb_feedback_poll(&f));
    pressed = true;
    now = UINT32_MAX - 10;
    limit = 168;
    assert(hb_feedback_poll(&f) == (HB_VOLUME_CHANGED|HB_PLAY_DOWN));
    assert(f.maximum == 168 && f.down && f.down_us == now);
    now = 10;
    pressed = false;
    limit = 0;
    assert(hb_feedback_poll(&f) == HB_PLAY_UP && f.up_us - f.down_us == 21 && !f.valid);
    hb_edges_t cursor = {.seq = UINT32_MAX-1};
    hb_edge_t e[3];
    assert(hb_key_edges(&cursor, e) == 0);
    plus = pressed = minus = true;
    assert(hb_key_edges(&cursor, e) == 3);
    assert(e[0].code == HB_RAW_PLUS_DOWN && e[0].seq == UINT32_MAX);
    assert(e[1].code == HB_RAW_PLAY_DOWN && e[1].seq == 0 && e[1].time_us == now);
    assert(e[2].code == HB_RAW_MINUS_DOWN && e[2].seq == 1);
    assert(!hb_key_edges(&cursor, e));
    now++;
    pressed = false;
    assert(hb_key_edges(&cursor, e) == 1 && e[0].code == HB_RAW_PLAY_UP &&
           e[0].seq == 2 && e[0].time_us == now);
    plus = minus = false;
    assert(hb_key_edges(&cursor, e) == 2 && e[0].code == HB_RAW_PLUS_UP &&
           e[1].code == HB_RAW_MINUS_UP && cursor.held == 0);
    puts("PASS volume events, route change, independent button edges and wrap");
}
