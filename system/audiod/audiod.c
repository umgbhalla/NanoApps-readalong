#include "audio/hba_media.h"
#include "hb_heap.h"
#include "hb_sdk.h"
#include <string.h>

/* Resident UI task only. The separate worker sees only engine-owned data.
 * Its unload hook and globals must never occupy the surface's shared slots. */
static hb_shared_t private_state;
static uint32_t owner, track;
static int started;
static hb_bg_cue_t *cues;
static unsigned cue_count;

static void clear_session(void)
{
    if (cues) hb_os_free(cues);
    cues = NULL;
    cue_count = started = 0;
    owner = track = 0;
}

static int set_cues(const hb_bg_message_t *m)
{
    if (m->track != track || !m->root || m->ms <= 0 ||
        (unsigned)m->ms > HB_BG_MAX_CUES) return 0;
    uint32_t bytes = (unsigned)m->ms * sizeof *cues;
    if (hb_os_heap_largest() < bytes + 128u * 1024u) return 0;
    hb_bg_cue_t *copy = hb_os_alloc(bytes);
    if (!copy) return 0;
    memcpy(copy, m->root, bytes);
    hb_audio_state_t a;
    hb_audio_get_state(&a);
    for (int i = 0; i < m->ms; ++i) {
        if (copy[i].start_ms >= copy[i].end_ms ||
            copy[i].end_ms > (uint32_t)a.duration_ms ||
            (i && copy[i-1].end_ms > copy[i].start_ms)) {
            hb_os_free(copy);
            return 0;
        }
    }
    if (cues) hb_os_free(cues);
    cues = copy;
    cue_count = (unsigned)m->ms;
    hb_trace_log("BGCUES", track, cue_count);
    return 1;
}

static int send(uint32_t caller, void *message)
{
    hb_bg_message_t *m = message;
    if (!m) return 0;
    if (!caller) {
        if (!started || !owner || m->owner == owner ||
            m->ms < HB_KEY_SINGLE || m->ms > HB_KEY_TRIPLE) return 0;
        if (m->op == HBA_KEY_QUERY) {
            hb_audio_state_t a;
            hb_audio_get_state(&a);
            return a.audio_ok && !a.ended;
        }
        return m->op == HBA_KEY_ACTION && hba_worker_media(m->ms, cues, cue_count);
    }
    int ok = 1;
    switch (m->op) {
    case HB_BG_OPEN:
        if (!m->root || !m->stream) return 0;
        clear_session();
        ok = hb_audio_open(m->root, m->stream);
        owner = ok ? caller : 0;
        track = ok ? m->track : 0;
        break;
    case HB_BG_CUES:
        if (caller != owner || !set_cues(m)) return 0;
        break;
    case HB_BG_JACK:
        if (caller != owner) return 0;
        ok = hb_audio_pause_on_unplug(m->ms);
        break;
    case HB_BG_PLAY:
        ok = hb_audio_play();
        if (ok) started = 1;
        break;
    case HB_BG_PAUSE: ok = hb_audio_pause(); break;
    case HB_BG_SEEK:  ok = hb_audio_seek(m->ms); break;
    case HB_BG_CLOSE:
        hb_audio_close();
        clear_session();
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
#ifdef HBA_DAEMON
    hba_worker_power_init(resident);
#endif
    private_state.trace = resident->trace;
    hb_shared = &private_state;
    return &api;
}
