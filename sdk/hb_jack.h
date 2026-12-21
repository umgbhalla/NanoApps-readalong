#ifndef HB_JACK_H
#define HB_JACK_H
#include <stdint.h>

/* Read the built-in FM antenna latch, not the forced-antenna preference.
 * 39A10023 only. Never create an OS manager or call into it from refill. */
static inline uintptr_t hb_jack_tuner(void)
{
#if defined(__arm__)
    uintptr_t manager = *(volatile uint32_t *)0x088135f0u;
    if ((manager & 3) || manager < 0x08d00000u || manager > 0x0bfffc00u ||
        *(volatile uint32_t *)manager != 0x08799f28u) return 0;
    uintptr_t tuner = *(volatile uint32_t *)(manager + 0x324);
    if ((tuner & 3) || tuner < 0x08d00000u || tuner > 0x0bfffc00u ||
        *(volatile uint32_t *)tuner != 0x087ed424u ||
        *(volatile uint32_t *)0x087ed458u != 0x0847310du ||
        *(volatile uint32_t *)0x087ed570u != 0x084735d1u ||
        *(volatile uint32_t *)0x087ed574u != 0x084735e9u ||
        *(volatile uint8_t *)(tuner + 0x39c) != 2) return 0;
    return tuner;
#else
    return 0;
#endif
}

static inline int hb_jack_present(void)
{
#ifdef HBA_REFILL_HOST
    extern int test_jack_present(void);
    return test_jack_present();
#else
    uintptr_t tuner = hb_jack_tuner();
    if (!tuner) return -1;
    unsigned v = *(volatile uint8_t *)(tuner + 0x390);
    return v <= 1 ? (int)v : -1;
#endif
}

/* Require three consecutive valid samples on either side. A missing
 * observation breaks a run, but cannot erase a confirmed connection. */
typedef struct { int armed, count; } hb_jack_t;
static inline int hb_jack_lost(hb_jack_t *s, int present)
{
    if (present != 0 && present != 1) { s->count = 0; return 0; }
    if (present == s->armed) { s->count = 0; return 0; }
    if (++s->count < 3) return 0;
    s->count = 0;
    s->armed = present;
    return !present;
}
#endif
