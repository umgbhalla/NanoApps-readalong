/* 39A10023 disposable guest experiment. A receiver belongs to RetailOS for
 * the whole request. Never pass app code or app storage to its callbacks. */
#include "hb_audio.h"
#include "word_pcm.h"
#include "hb_heap.h"
#include "hb_raw_surface.h"
#include "hb_sdk.h"

#define REG(a) (*(volatile uint32_t *)(a))
#define BYTE(a) (*(volatile uint8_t *)(a))
#define TTS 0x08811598u
#define RATE 16000u
#define CAP (4 * RATE)
static const char *const words[] = {"Hello", "silver", "moon"};
#define COUNT (sizeof words / sizeof words[0])
static int16_t samples[CAP], rendered[4*SPEECH_RATE + COUNT];
static unsigned total, boundary, cursor;
static hb_audio_pcm_t spans[COUNT];
static unsigned offset, used, word;
static uintptr_t receiver;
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
    ((void (*)(const char *, unsigned, unsigned, uintptr_t))0x08161d29u)
        (text, len, 7, receiver);
}

/* Drain the same 16 Ki frame ring as the stock consumer. The callback
 * waits when at least 6144 samples are pending. Take its mutex briefly. */
static void drain(void)
{
    uintptr_t mutex = receiver + 0xcc;
    ((void (*)(uintptr_t))0x0842b491u)(mutex);
    uint32_t frames = REG(receiver + 0x90);
    uintptr_t start = REG(receiver + 0x94);
    uintptr_t rd = REG(receiver + 0x88);
    uintptr_t end = REG(receiver + 0x98);
    int valid = !frames || (frames <= 16384 && frames <= CAP-used &&
        start >= 0x08000000 && start <= 0x0bff8000 && end == start+32768 &&
        rd >= start && rd <= end && !(rd & 1));
    if (valid && frames) {
        for (unsigned i = 0; i < frames; ++i) {
            if (rd == end) rd = start;
            samples[used++] = *(const int16_t *)rd;
            rd += 2;
        }
        REG(receiver + 0x88) = rd;
        REG(receiver + 0x90) = 0;
        BYTE(receiver + 0xdc) = 0;
    }
    int complete = BYTE(receiver + 0xda);
    ((void (*)(uintptr_t))0x0842b497u)(mutex);
    if (!valid) return fail(2);
    if (!complete || BYTE(TTS + 3)) return;
    if (used == offset || !start || end != start+32768) return fail(3);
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
    /* End callback and the task's synchronous synthesis have both returned. */
    ((void (*)(uintptr_t, unsigned))0x0842b3d5u)(start, 63);
    REG(receiver + 0x94) = 0;
    BYTE(receiver + 0xda) = BYTE(receiver + 0xdb) = 0;
    if (++word < COUNT) return submit();
    ((void (*)(uintptr_t))0x0825d02du)(receiver);
    receiver = 0;
    if (!hb_audio_open_pcm(spans, COUNT, SPEECH_RATE, 1) || !hb_audio_play()) return fail(4);
    hb_trace_log("TTSPLAY", total, SPEECH_RATE);
    stage = PLAY;
}

void hb_raw_init(int w, int h)
{
    (void)w; (void)h;
    hb_raw_fill(0x10242a);
    if (!hb_fs_exists("/Data/speech-guest.flag")) { stage = FAILED; return; }
    if (REG(0x08161d28) != 0x43f8e92d || REG(0x0813faf8) != 0x4917b57f ||
        REG(0x080bdb20) != 0x47f0e92d || REG(0x0816937c) != 0x08185301 ||
        REG(0x08161d90) != 0x08990530) return fail(5);
    hb_trace_log("TTSCOLD", REG(TTS), hb_os_heap_largest());
    if (BYTE(TTS+1) || BYTE(TTS+3) || hb_os_heap_largest() < 1048576) return fail(6);
    receiver = (uintptr_t)hb_os_alloc(224);
    if (!receiver) return fail(7);
    ((void (*)(uintptr_t, uint32_t))0x080bdb21u)(receiver, 0x74747320);
    hb_trace_log("TTSCTOR", REG(receiver), REG(receiver + 0x54));
    if (REG(receiver) != 0x087ae3b4 || REG(receiver + 0x54) != 0x40cf4000)
        return fail(11);
    ((void (*)(void))0x0813faf9u)();
    hb_trace_log("TTSINIT", REG(TTS), REG(TTS + 0x10));
    if (!BYTE(TTS+1) || BYTE(TTS+2) != 7 || !REG(TTS+0x10) || !REG(TTS+0x4c))
        return fail(8);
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
