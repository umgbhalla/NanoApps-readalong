#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "hb_reloc.h"
#include "services.h"

static hb_shared_t resident;
hb_shared_t *hb_shared = &resident;
static int loads;
extern const hb_service_api_t *payload_entry(hb_shared_t *);
static const hb_service_api_t *wrong_entry(hb_shared_t *sh)
{
    (void)sh;
    static const hb_service_api_t wrong = {0,0,0};
    return &wrong;
}

void hb_trace_log(const char *tag, uint32_t a, uint32_t b)
{ (void)tag; (void)a; (void)b; }
uint32_t hb_reloc_file_status(void) { return 1u << 24; }
void *hb_reloc_load_file_checked_at(const char *path, int volume, void **arena,
    uint32_t *len, uint8_t **base, uint32_t *span, uint32_t *image, uint32_t *version)
{
    (void)arena; (void)len; (void)base; (void)image;
    assert(volume == 0);
    *span = *version = 1;
    ++loads;
    if (!strcmp(path, "/Library/audiod.hbapp")) return (void *)wrong_entry;
    assert(!strcmp(path, "/Library/positiond.hbapp"));
    return loads == 1 ? NULL : (void *)payload_entry;
}

static int speech_active, music_owner;
static int fake_speech(uint32_t caller, void *msg)
{
    hb_speech_t *m = msg;
    assert(caller == 82);
    if (m->op == HB_SAY_STOP || m->op == HB_SAY_LEAVE) speech_active = 0;
    if (m->op == HB_SAY_START) speech_active = 1;
    m->state = speech_active ? HB_SAY_HELD : HB_SAY_IDLE;
    return 1;
}
static int fake_audio(uint32_t caller, void *msg)
{
    hb_bg_message_t *m = msg;
    if (m->op == HB_BG_OPEN) music_owner = caller;
    m->owner = music_owner;
    return 1;
}

int main(void)
{
    hb_position_t m = {.op = HB_POSITION_SAVE, .track = 32, .ms = 7488};
    resident.magic = HB_SHARED_MAGIC;
    resident.version = HB_SHARED_VERSION;
    resident.platform = HB_PLATFORM;
    resident.service = service_dispatch;
    assert(!hb_position(&m));
    resident.services = HB_SERVICE_DIRECTORY;
    assert(!hb_position(&m));
    resident.foreground = 81;
    assert(!hb_service_call(0, &m, sizeof m));
    assert(!hb_service_call(HB_POSITION_V1, &m, sizeof m - 1));
    assert(!hb_position(NULL));
    hb_position_t r = {0};
    assert(!hb_position(&r) && !loads);
    assert(!hb_position(&m) && loads == 1);
    assert(hb_position(&m) && m.publisher == 81 && m.seq == 1 && loads == 2);
    memset(&m, 0, sizeof m);
    resident.foreground = 0;
    assert(!hb_position(&r));
    resident.foreground = 82;
    assert(hb_position(&r) && r.ms == 7488 && r.track == 32 && r.publisher == 81);
    r.op = HB_POSITION_SAVE;
    r.ms = -1;
    assert(!hb_position(&r));
    r.ms = 8000;
    assert(hb_position(&r) && r.publisher == 82 && r.seq == 2 && loads == 2);
    hb_bg_message_t msg = {.op = HB_BG_STATUS};
    assert(!service_media(0, HB_KEY_SINGLE, 1) && !service_media(0, HB_KEY_DOUBLE, 0));
    assert(!hb_background_send(&msg) && loads == 2);
    msg.op = HB_BG_OPEN;
    assert(!hb_background_send(&msg) && loads == 3);
    assert(!hb_background_send(&msg) && loads == 3);
    assert(hb_position(&m) && m.ms == 8000);
    static const hb_service_api_t voice = {HB_SPEECH_V1, sizeof voice, fake_speech};
    static const hb_service_api_t audio = {HB_BG_MAGIC, sizeof audio, fake_audio};
    for (unsigned i = 0; i < sizeof directory / sizeof directory[0]; ++i) {
        service_slot_t *slot = &directory[i];
        if (slot->id == HB_SPEECH_V1) slot->api = &voice;
        if (slot->id == HB_BG_MAGIC) { slot->blocked = 0; slot->api = &audio; }
    }
    hb_speech_t start = {.op = HB_SAY_START};
    music_owner = 81;
    assert(!hb_speech(&start) && !speech_active);
    music_owner = 0;
    assert(hb_speech(&start) && speech_active);
    assert(!hb_background_send(&msg) && !music_owner);
    speech_leave(82);
    assert(!speech_active && hb_background_send(&msg) && music_owner == 82);
    puts("PASS service lifetime, caller, invalid sizes, retry, isolation and ABI rejection");
}
