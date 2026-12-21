#ifndef HB_BACKGROUND_H
#define HB_BACKGROUND_H
#include "hb_audio.h"
#include "hb_service.h"

#define HB_BG_MAGIC 0x31474248u
enum { HB_BG_STATUS, HB_BG_OPEN, HB_BG_PLAY, HB_BG_PAUSE, HB_BG_SEEK, HB_BG_CLOSE,
       HB_BG_JACK /* owner only, ms = 1 enable / 0 disable until next OPEN */,
       HB_BG_CUES /* owner only, root = cue array, ms = count */ };

#define HB_BG_MAX_CUES 131072u
typedef struct { uint32_t start_ms, end_ms; } hb_bg_cue_t;

/* Synchronous UI mailbox. OPEN copies the description before returning.
 * STATUS returns 0 for a cached snapshot. No app callback is retained. */
typedef struct hb_bg_message {
    uint32_t op;
    int32_t ms;
    const char *root;
    const hb_audio_mp3_t *stream;
    uint32_t track;              /* caller's stable content ID */
    uint32_t owner;              /* originating app ID, returned by service */
    hb_audio_state_t state;
} hb_bg_message_t;

typedef hb_service_api_t hb_bg_api_t;
typedef hb_service_entry_t hb_bg_entry_t;

static inline int hb_background(hb_bg_message_t *m)
{
    return m && hb_shared && hb_shared->platform == HB_PLATFORM &&
           (hb_shared->services & HB_SERVICE_AUDIO) && hb_shared->foreground &&
           hb_shared->background && hb_shared->background(m);
}

/* After OPEN, publish chronological, non-overlapping [start,end) intervals.
 * The daemon copies them before return. No app memory survives Home.
 * The existing wire size is unchanged. Older services reject this op. */
static inline int hb_bg_set_cues(uint32_t track, const hb_bg_cue_t *cues, uint32_t count)
{
    if (!cues || !count || count > HB_BG_MAX_CUES) return 0;
    hb_bg_message_t m = {.op = HB_BG_CUES, .ms = (int32_t)count,
                         .root = (const char *)cues, .track = track};
    return hb_background(&m);
}
#endif
