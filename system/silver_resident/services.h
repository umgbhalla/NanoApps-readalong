#ifndef HB_RESIDENT_SERVICES_H
#define HB_RESIDENT_SERVICES_H
#include "audio/hba_media.h"
#include "hb_position.h"
#include "hb_resume.h"
#include "hb_speech.h"

/* Add one entry for each trusted native service. Never load a path supplied
 * by a surface. A rejected image might have started work, so quarantine it
 * for the boot. A missing file can be supplied on a later disk refresh. */
typedef struct {
    uint32_t id, bytes, open_op;
    const char *path;
    const hb_service_api_t *api;
    int blocked;
} service_slot_t;

static service_slot_t directory[] = {
    {HB_SPEECH_V1, sizeof(hb_speech_t), HB_SAY_START, "/Library/speechd.hbapp", 0, 0},
    {HB_RESUME_V1, sizeof(hb_resume_t), HB_RESUME_LOAD, "/Library/resumed.hbapp", 0, 0},
    {HB_BG_MAGIC, sizeof(hb_bg_message_t), HB_BG_OPEN, "/Library/audiod.hbapp", 0, 0},
    {HB_POSITION_V1, sizeof(hb_position_t), HB_POSITION_SAVE, "/Library/positiond.hbapp", 0, 0},
};

/* Neither player may preempt the other. Reads never load a cold service. */
static const hb_service_api_t *loaded_service(uint32_t id)
{
    for (unsigned i = 0; i < sizeof directory / sizeof directory[0]; ++i)
        if (directory[i].id == id) return directory[i].api;
    return 0;
}

static inline void speech_leave(uint32_t caller)
{
    const hb_service_api_t *api = loaded_service(HB_SPEECH_V1);
    hb_speech_t leave = {.op = HB_SAY_LEAVE};
    if (caller && api && !api->send(caller, &leave)) {
        leave.op = HB_SAY_STOP; /* old foreground-only speechd */
        api->send(caller, &leave);
    }
}

static int service_dispatch(uint32_t id, void *message, uint32_t bytes)
{
    if (!hb_shared || !hb_shared->foreground || !message || ((uintptr_t)message & 3u))
        return 0;
    for (unsigned i = 0; i < sizeof directory / sizeof directory[0]; ++i) {
        service_slot_t *slot = &directory[i];
        if (id != slot->id) continue;
        if (bytes < sizeof(uint32_t) || slot->blocked) return 0;
        uint32_t op = *(const uint32_t *)message;
        int extended = id == HB_SPEECH_V1 && (op == HB_SAY_BOOK ||
                       op == HB_SAY_BOOK_STATUS || op == HB_SAY_ATTACH);
        if (bytes != (extended ? sizeof(hb_speech_book_t) : slot->bytes)) return 0;
        if (id == HB_SPEECH_V1 && op > HB_SAY_ATTACH) return 0;
        if (id == HB_SPEECH_V1 && (op == HB_SAY_START || op == HB_SAY_BOOK)) {
            const hb_service_api_t *audio = loaded_service(HB_BG_MAGIC);
            hb_bg_message_t status = {.op = HB_BG_STATUS};
            if (audio) {
                audio->send(hb_shared->foreground, &status);
                if (status.owner) return 0;
            }
        }
        if (id == HB_BG_MAGIC && op == HB_BG_OPEN) {
            const hb_service_api_t *speech = loaded_service(HB_SPEECH_V1);
            hb_speech_t status = {.op = HB_SAY_STATUS};
            if (speech && (!speech->send(hb_shared->foreground, &status) ||
                           status.state != HB_SAY_IDLE)) return 0;
        }
        if (!slot->api) {
            if (op != slot->open_op && !(extended && op == HB_SAY_BOOK) &&
                !(id == HB_RESUME_V1 && op == HB_RESUME_SAVE))
                return 0;
            void *arena = 0;
            uint8_t *base = 0;
            uint32_t len, span, image, version;
            slot->blocked = 1; /* no recursive initialization */
            void *entry = hb_reloc_load_file_checked_at(slot->path, 0, &arena, &len,
                                                         &base, &span, &image, &version);
            if (!entry) {
                slot->blocked = 0;
                hb_trace_log("SVCFAIL", id, hb_reloc_file_status());
                return 0;
            }
            const hb_service_api_t *api = ((hb_service_entry_t)entry)(hb_shared);
            if (!api || api->magic != id || api->size != sizeof *api || !api->send) {
                hb_trace_log("SVCBAD", id, version);
                return 0;
            }
            slot->api = api;
            slot->blocked = 0;
            hb_trace_log("SVCREADY", id, span);
        }
        return slot->api->send(hb_shared->foreground, message);
    }
    return 0;
}

/* Never load from a capability probe or a key press. The foreground
 * ring has first refusal. The daemon checks the current owner's identity. */
static inline int service_media(uint32_t foreground, unsigned code, int query)
{
    if (code < HB_KEY_SINGLE || code > HB_KEY_TRIPLE) return 0;
    const hb_service_api_t *speech = loaded_service(HB_SPEECH_V1);
    if (speech) {
        hb_speech_t key = {.op = query ? HB_SAY_KEY_QUERY : HB_SAY_KEY_ACTION, .index = code};
        if (speech->send(0, &key)) return 1;
    }
    for (unsigned i = 0; i < sizeof directory / sizeof directory[0]; ++i) {
        const service_slot_t *slot = &directory[i];
        if (slot->id != HB_BG_MAGIC || !slot->api) continue;
        hb_bg_message_t key = {.op = query ? HBA_KEY_QUERY : HBA_KEY_ACTION,
                               .owner = foreground, .ms = (int32_t)code};
        return slot->api->send(0, &key);
    }
    return 0;
}

/* Preserve the P4 entry point for older surfaces. */
static int hb_background_send(hb_bg_message_t *m)
{
    return service_dispatch(HB_BG_MAGIC, m, sizeof *m);
}
#endif
