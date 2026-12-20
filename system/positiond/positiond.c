#include "hb_position.h"

/* The resident serializes calls on the UI thread. No task or timer needed. */
static hb_position_t saved;

static int position_send(uint32_t caller, void *message)
{
    hb_position_t *m = message;
    if (!caller || !m) return 0;
    if (m->op == HB_POSITION_SAVE) {
        if (!m->track || m->ms < 0) return 0;
        saved.track = m->track;
        saved.ms = m->ms;
        saved.publisher = caller;
        ++saved.seq;
    } else if (m->op != HB_POSITION_READ || !saved.publisher) return 0;
    m->track = saved.track;
    m->ms = saved.ms;
    m->publisher = saved.publisher;
    m->seq = saved.seq;
    return 1;
}

static const hb_service_api_t api = {HB_POSITION_V1, sizeof api, position_send};

const hb_service_api_t *payload_entry(hb_shared_t *host)
{
    if (!host || host->magic != HB_SHARED_MAGIC || host->version != HB_SHARED_VERSION)
        return 0;
    return &api;
}
