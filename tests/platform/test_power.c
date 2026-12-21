#include <assert.h>
#include <stdio.h>
#include "audio_power.h"

static hb_shared_t resident;
hb_shared_t *hb_shared;
static uint32_t now;
static int refresh;
uint32_t hb_time_uptime_us(void)
{
    /* Simulate the refill task updating the vote during an expiry check. */
    if (refresh) {
        refresh = 0;
        hb_audio_power(1);
    }
    return now;
}

int main(void)
{
    assert(!hb_audio_power(1));
    hb_shared = &resident;
    assert(!hb_audio_power(1));
    resident.platform = HB_PLATFORM;
    resident.services = HB_SERVICE_DIRECTORY | HB_SERVICE_AUDIO;
    assert(!hb_audio_power(1) && !resident.surface_audio_us);
    resident.services |= HB_SERVICE_AUDIO_POWER;
    assert(allow_unforced_sleep(NULL));
    assert(hb_audio_power(1) && !allow_unforced_sleep(NULL)); /* timer zero */
    assert(hb_audio_power(0) && allow_unforced_sleep(NULL));
    now = UINT32_MAX - 999u;
    hb_audio_power_publish(&resident.daemon_audio_us, 1);
    now += 4999999u;
    assert(!allow_unforced_sleep(NULL));
    ++now;
    assert(allow_unforced_sleep(NULL) && !resident.daemon_audio_us);
    hb_audio_power_publish(&resident.daemon_audio_us, 1);
    assert(hb_audio_power(1));
    assert(hb_audio_power(0) && !allow_unforced_sleep(NULL)); /* Home */
    hb_audio_power_publish(&resident.daemon_audio_us, 0);
    assert(allow_unforced_sleep(NULL));
    assert(hb_audio_power(1));
    now += 5000000u;
    refresh = 1;
    assert(!allow_unforced_sleep(NULL) && resident.surface_audio_us == now);
    now += 5000000u;
    assert(allow_unforced_sleep(NULL) && !resident.surface_audio_us);
    hb_audio_power_publish(&resident.speech_audio_us, 1);
    hb_audio_power_publish(&resident.surface_audio_us, 0);
    hb_audio_power_publish(&resident.daemon_audio_us, 0);
    assert(!allow_unforced_sleep(NULL));
    hb_audio_power_publish(&resident.speech_audio_us, 0);
    assert(allow_unforced_sleep(NULL));
    puts("PASS power: older resident, independent players, release, expiry, wrap and concurrent refresh");
}
