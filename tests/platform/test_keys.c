#include <assert.h>
#include <stdint.h>
#include <stdio.h>
static uint32_t hb_time_uptime_us(void) { return 45; }
static int traces;
static void hb_trace_log(const char *tag, uint32_t a, uint32_t b)
{ ++traces; (void)tag; (void)a; (void)b; }
#include "hb_keys_dispatch.h"

static hb_shared_t state;
hb_shared_t *hb_shared = &state;
int main(void)
{
    hb_keys_t c = {0}, other = {0};
    hb_key_event_t e;
    hb_keys_reset(&state);
    state.foreground = 77;
    assert(!hb_keys_claim(&c));
    state.platform = HB_PLATFORM;
    assert(!hb_keys_claim(&c));
    state.key_armed = 1;
    state.ra_media.seq = UINT32_MAX - 1;
    assert(hb_keys_claim(&c) && !hb_keys_claim(&other));
    const char *suffix[] = {"", "DoubleClick", "TripleClick", "Released",
                            "PressAndHold", "DoubleClickAndHold", "TripleClickAndHold"};
    for (int remote = 0; remote < 2; ++remote) {
        for (unsigned i = 0; i < 7; ++i) {
            char name[64];
            snprintf(name, sizeof name, "Handle%s%s", remote ? "MikeyCenter" : "PlayPause", suffix[i]);
            assert(!hb_key_dispatch(&state, 42, name, 0));
            assert(hb_key_dispatch(&state, 77, name, 1) && !hb_keys_poll(&c, &e));
            assert(hb_key_dispatch(&state, 77, name, 0));
            assert(hb_keys_poll(&c, &e) && e.code == i+1 && e.time_us == 45);
            assert(!hb_keys_poll(&c, &e));
        }
    }
    const char *stock[] = {"HandleHome", "HandleSleep", "HandleMikeyVolumeUp", "HandleMikeyAllUp",
                           "HandleVolumeDown", "HandlePlayPauseTV", "HandleMikeyCenterFoo", NULL};
    for (unsigned i = 0; i < sizeof stock/sizeof *stock; ++i)
        assert(!hb_key_dispatch(&state, 77, stock[i], 0));
    for (int i = 0; i < 21; ++i) assert(hb_key_dispatch(&state, 77, "HandlePlayPause", 0));
    for (int i = 0; i < 16; ++i) assert(hb_keys_poll(&c, &e));
    assert(!hb_keys_poll(&c, &e) && c.lost == 5);
    hb_keys_release(&c);
    assert(!hb_key_dispatch(&state, 77, "HandleMikeyCenter", 0));
    assert(hb_keys_claim(&c));
    hb_keys_reset(&state);
    assert(!hb_keys_owned(&c));
    state.foreground = 78;
    assert(hb_keys_claim(&other));
    hb_keys_release(&c);
    assert(hb_keys_owned(&other));
    hb_keys_reset(&state);
    state.foreground = 0x1009d54eu;
    for (unsigned claim = 1; claim <= 2; ++claim) {
        state.ra_media.claim = claim;
        for (unsigned i = 3; i < 7; ++i) {
            char name[64];
            snprintf(name, sizeof name, "HandlePlayPause%s", suffix[i]);
            int before = traces;
            assert(!hb_key_dispatch(&state, state.foreground, name, 1) && traces == before);
            assert(!hb_key_dispatch(&state, state.foreground, name, 0) && traces == before+1);
        }
    }
    assert(hb_key_dispatch(&state, state.foreground, "HandlePlayPauseTripleClick", 0));
    assert(state.events[state.ra_media.seq % 16].code == 3);
    state.ra_media.claim = 1;
    assert(hb_key_dispatch(&state, state.foreground, "HandlePlayPause", 0));
    assert(state.ra_media.action == 1);
    puts("PASS keys: side and Mikey, stock forwarding, ownership, wrap, overflow, legacy");
}
