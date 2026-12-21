/* Disposable guest only. Exercise the stock tuner event dispatcher, including
 * selector 2 which the built-in antenna must ignore. No MMIO writes. */
#include "hb_jack.h"
static void jack_event(unsigned event, unsigned selector)
{
    uintptr_t tuner = hb_jack_tuner();
    if (!tuner || *(volatile uint32_t *)0x08473790u != 0x4604b570u) {
        hb_trace_log("NOJACK", tuner, hb_jack_present());
        return;
    }
    ((void (*)(uintptr_t, unsigned, unsigned, unsigned))0x08473791u)
        (tuner, event, selector, 0);
    hb_trace_log("ANTENNA", event, hb_jack_present());
}

#ifdef HB_JACK_AWAY
/* A second surface injects tuner events after Home. No status polls from
 * this surface. Only the returning owner drains the daemon trace. */
static void jack_away(void)
{
    static uint32_t start;
    static unsigned step;
    if (!start) start = hb_time_uptime_us();
    uint32_t dt = hb_time_uptime_us() - start;
    if (step == 0 && dt >= 400000) {
        jack_event(0x60003, 2);
        ++step;
    } else if (step == 1 && dt >= 900000) {
        jack_event(0x60003, 1);
        ++step;
    } else if (step == 2 && dt >= 1900000) {
        jack_event(0x60002, 1);
        ++step;
    }
}
#else
static void jack_test(const hb_audio_state_t *a)
{
    static unsigned stage;
    static uint32_t at;
    if (!stage && a->playing && a->pos_ms > 400) {
        jack_event(0x60001, 1);
        stage++;
    } else if (stage == 1 && a->pos_ms > 900) {
        jack_event(0x60003, 2);
        stage++;
    } else if (stage == 2 && a->pos_ms > 1600) {
        jack_event(0x60003, 1);
        at = hb_time_uptime_us();
        stage++;
    } else if (stage == 3 && hb_time_uptime_us() - at > 500000) {
        hb_trace_log("JACKHOLD", a->pos_ms, a->paused);
        jack_event(0x60002, 1);
        stage++;
    } else if (stage == 4 && hb_time_uptime_us() - at > 1100000) {
        hb_trace_log("REPLUG", a->pos_ms, a->paused);
        jack_event(0x60003, 1);
        stage++;
    }
}
#endif
