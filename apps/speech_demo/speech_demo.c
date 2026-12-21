/* 39A10023 disposable guest experiment. A receiver belongs to RetailOS for
 * the whole request. Never pass app code or app storage to its callbacks. */
#include "hb_audio.h"
#include "word_pcm.h"
#include "hb_heap.h"
#include "hb_raw_surface.h"
#include "hb_sdk.h"

#include "vocalizer.h"
#define RATE 16000u
#define CAP (4 * RATE)
static const char *const words[] = {"Hello", "silver", "moon"};
#define COUNT (sizeof words / sizeof words[0])
static int16_t samples[CAP], rendered[4*SPEECH_RATE + COUNT];
static unsigned total, boundary, cursor;
static hb_audio_pcm_t spans[COUNT];
static unsigned offset, used, word;
static int down;
enum { FAILED, SYNTH, PLAY, DONE };
static int stage;
static uint32_t since;

static void fail(unsigned reason)
{
    hb_trace_log("TTSFAIL", reason, REG(TTS));
    stage = FAILED;
}

static void submit(void)
{
    const char *text = words[word];
    unsigned len = 0;
    while (text[len]) ++len;
    offset = used;
    stage = SYNTH;
    since = hb_time_uptime_us();
    hb_trace_log("TTSPOST", word, len);
    voice_submit(text, len);
}

static void drain(void)
{
    int status = voice_read(samples, &used, CAP);
    if (status < 0) return fail(2);
    if (!status) return;
    if (used == offset) return fail(3);
    unsigned n = word_pcm(samples + offset, used-offset, rendered + total,
                          sizeof rendered / sizeof *rendered - total);
    if (!n) return fail(10);
    spans[word] = (hb_audio_pcm_t){rendered + total, n};
    /* The SDK applies a single 80 ms fade at the start of the queue. */
    uint32_t hash = 2166136261u;
    for (unsigned i = word ? 0 : SPEECH_RATE*80/1000; i < n; ++i)
        hash = (hash ^ (uint16_t)rendered[total+i]) * 16777619u;
    hb_trace_log("TTSPCM", n, hash);
    total += n;
    hb_trace_log("TTSWORD", offset, used);
    if (++word < COUNT) return submit();
    voice_close();
    if (!hb_audio_open_pcm(spans, COUNT, SPEECH_RATE, 1) || !hb_audio_play()) return fail(4);
    hb_trace_log("TTSPLAY", total, SPEECH_RATE);
    stage = PLAY;
}

void hb_raw_init(int w, int h)
{
    (void)w; (void)h;
    hb_raw_fill(0x10242a);
    if (!hb_fs_exists("/Data/speech-guest.flag")) { stage = FAILED; return; }
    int error = voice_init();
    if (error) return fail(error);
    submit();
}

void hb_raw_frame(const hb_spoint_t *p)
{
    if (stage == SYNTH) {
        drain();
        if (stage == SYNTH && hb_time_uptime_us() - since > 8000000u) fail(9);
    }
    hb_audio_frame();
    hb_audio_state_t a;
    if (hb_audio_get_state(&a) && stage == PLAY) {
        /* Observe only. Never estimate word starts from queue submission. */
        while (cursor < COUNT && (uint32_t)a.pos_ms*SPEECH_RATE >= boundary*1000u) {
            hb_trace_log("TTSCLOCK", cursor, a.pos_ms);
            boundary += spans[cursor++].frames;
        }
        if (a.ended) {
            hb_trace_log("TTSEND", a.pos_ms, total);
            stage = DONE;
        }
    }
    if (p->down && !down) {
        if (stage == PLAY) {
            hb_audio_stop();
            hb_trace_log("TTSCANC", a.pos_ms, 0);
            stage = DONE;
        } else if (stage == DONE && hb_audio_start_at(0)) {
            cursor = boundary = 0;
            stage = PLAY;
        }
    }
    down = p->down;
    hb_raw_fill(0x10242a);
    hb_raw_disc(120, 200, 48, stage == FAILED ? 0xc44349 : stage == PLAY ? 0x47dcaf : 0x647d8c);
}
