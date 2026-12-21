#ifndef HB_RESIDENT_AUDIO_POWER_H
#define HB_RESIDENT_AUDIO_POWER_H
#include "hb_audio_power.h"

/* 39A10023 IPodPowerListener. Only unforced sleep (slot 0) depends on
 * audio. No UI calls or worker locks on the OS power task. */
static int allow_unforced_sleep(void *self)
{
    (void)self;
    return !hb_audio_power_live(&hb_shared->speech_audio_us) &&
           !hb_audio_power_live(&hb_shared->daemon_audio_us) &&
           !hb_audio_power_live(&hb_shared->surface_audio_us);
}

#if defined(__arm__)
/* The listener and its vtable remain resident for the entire boot. Use
 * the existing singleton only, on the UI task, after a successful load. */
static void audio_power_register(void)
{
    static uintptr_t methods[8];
    static uintptr_t *listener;
    if (listener) return;
    uintptr_t power = *(volatile uint32_t *)0x089091b8u;
    if ((power & 3u) || power < 0x08d00000u || power > 0x0bffff4cu ||
        *(volatile uint32_t *)power != 0x087f035cu ||
        *(volatile uint32_t *)0x087f0390u != 0x0847501du ||
        *(volatile uint32_t *)0x087f0394u != 0x0847512du ||
        *(volatile uint32_t *)0x0847501cu != 0x4604b513u ||
        hb_os_heap_largest() < 128u * 1024u) return;
    /* TMusicModel uses all eight defaults. Preserve the other seven. */
    static const uint32_t defaults[] = {
        0x0845c409u, 0x0845c40fu, 0x0845c401u, 0x0845c407u,
        0x0845c40du, 0x0845c405u, 0x0845c413u, 0x0845c415u
    };
    for (unsigned i = 0; i < 8; ++i) {
        if (((volatile uint32_t *)0x08799ef8u)[i] != defaults[i]) return;
        methods[i] = defaults[i];
    }
    methods[0] = (uintptr_t)allow_unforced_sleep;
    listener = methods;
    typedef int (*register_fn)(uintptr_t, uintptr_t **);
    if (((register_fn)0x0847501du)(power, &listener))
        hb_shared->services |= HB_SERVICE_AUDIO_POWER;
    hb_trace_log("BGPOWER", power, hb_shared->services);
}
#endif
#endif
