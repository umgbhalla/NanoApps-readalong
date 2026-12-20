#include "hb_background.h"

/* Resident UI task only. The separate worker sees only engine-owned data.
 * Its unload hook and globals must never occupy the surface's shared slots. */
static hb_shared_t private_state;
static uint32_t owner, track;

static int send(uint32_t caller, void *message)
{
    hb_bg_message_t *m = message;
    if (!caller || !m) return 0;
    int ok = 1;
    switch (m->op) {
    case HB_BG_OPEN:
        if (!m->root || !m->stream) return 0;
        ok = hb_audio_open(m->root, m->stream);
        owner = ok ? caller : 0;
        track = ok ? m->track : 0;
        break;
    case HB_BG_JACK:
        if (caller != owner) return 0;
        ok = hb_audio_pause_on_unplug(m->ms);
        break;
    case HB_BG_PLAY:  ok = hb_audio_play(); break;
    case HB_BG_PAUSE: ok = hb_audio_pause(); break;
    case HB_BG_SEEK:  ok = hb_audio_seek(m->ms); break;
    case HB_BG_CLOSE:
        hb_audio_close();
        owner = track = 0;
        break;
    case HB_BG_STATUS: hb_audio_frame(); break;
    default: return 0;
    }
    m->owner = owner;
    m->track = track;
    int fresh = hb_audio_get_state(&m->state);
    return m->op == HB_BG_STATUS ? fresh : ok;
}

static const hb_bg_api_t api = {HB_BG_MAGIC, sizeof api, send};

#ifdef __arm__
__attribute__((section(".text.entry"), used, noinline))
#endif
const hb_bg_api_t *payload_entry(hb_shared_t *resident)
{
    if (!resident || resident->magic != HB_SHARED_MAGIC ||
        resident->version != HB_SHARED_VERSION) return 0;
    private_state.trace = resident->trace;
    hb_shared = &private_state;
    return &api;
}
