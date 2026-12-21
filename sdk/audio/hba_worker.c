/* RetailOS 39A10023 refill task. See docs/research/G1.md and U8.md. */
#include "hb_sdk.h"
#include "hb_heap.h"
#include "hb_shared.h"
#include "hba_worker.h"
#include "hba_output.h"
#if defined(HBA_DAEMON) || defined(HBA_REFILL_HOST)
#include "hba_media.h"
#endif
#include "../hb_jack.h"
#include <stddef.h>
#include <string.h>

#ifdef HBA_DAEMON
#include "../hb_audio_power.h"
static uint32_t *power_stamp;
void hba_worker_power_init(hb_shared_t *resident)
{
    if (resident->platform == HB_PLATFORM && (resident->services & HB_SERVICE_AUDIO_POWER))
        power_stamp = &resident->daemon_audio_us;
}
static void publish_power(int playing)
{
    if (power_stamp) hb_audio_power_publish(power_stamp, playing);
}
#else
#define publish_power(playing) ((void)0)
#endif

#define STACK_BYTES 65536u
#define LOG_CAP 128u
/* Bound the backlog while reserving one latest entry per critical tag. */
static const char *const retained[] = {
    "RAUND", "RAHWERR", "RADEC", "RAERR", "RAEND", "RASTOP", "RAPAUS", "UNPLUG"
};
#define RETAINED_COUNT (sizeof retained / sizeof retained[0])

/* Only the scheduler and the task lifetime handshake cross the gate. */
static uint32_t gate, quitting;
static uint32_t thread;
static hb_audio_state_t last; /* UI task only */
static int in_pump;
static struct { const char *tag; uint32_t a, b; } logbuf[LOG_CAP + RETAINED_COUNT];
static unsigned nlog, lost;

#if defined(HBA_REFILL_HOST)
#include "refill_platform.h"
#else
typedef int (*create_fn)(uint32_t *, const uint32_t *, void *(*)(void *), void *);
typedef int (*detach_fn)(uint32_t);
typedef void (*sleep_fn)(uint32_t);

static void sleep_us(uint32_t us)
{
    ((sleep_fn)0x084063afu)(us);
}

static int spawn(void *(*entry)(void *))
{
    /* Fail back to UI pumping on an unknown firmware or a low heap.
     * Unlike the SDK WAV example the handle stays joinable, so it remains
     * valid up to the explicit detach below. */
    static const uint32_t attr[10] = {
        0x50544841u, 0, 1, 0, STACK_BYTES, 0, 2, 1, 1, 0
    };
    if (!hb_shared || !hb_shared->prepare_unload ||
        hb_os_heap_largest() < STACK_BYTES + 132u * 1024u) return 0;
    static const struct { uint32_t addr, lo, hi; } code[] = {
        {0x080226f8u, 0x41f0e92d, 0x46160005}, /* create */
        {0x08022748u, 0xb5704923, 0x6802b398}, /* detach */
        {0x084063aeu, 0x717af44f, 0x4288b510}, /* usleep */
        {0x08024948u, 0x0224f8c4, 0x0124f04f}, /* join state */
        {0x0802b6bau, 0x107ee9d4, 0xf8c44788}, /* call app */
        {0x0802b70cu, 0x0230f884, 0xf3a74630}, /* OS exit flag */
    };
    for (unsigned i = 0; i < sizeof code / sizeof code[0]; ++i) {
        const volatile uint16_t *p = (const volatile uint16_t *)(uintptr_t)code[i].addr;
        if ((p[0] | ((uint32_t)p[1] << 16)) != code[i].lo ||
            (p[2] | ((uint32_t)p[3] << 16)) != code[i].hi) return 0;
    }
    uint32_t handle = 0;
    if (((create_fn)0x080226f9u)(&handle, attr, entry, NULL)) return 0;
    thread = handle;
    return 1;
}

static int returned(void)
{
    /* The firmware, not the app, publishes this after the entry returns.
     * After detach the OS may free the handle immediately. */
    if ((thread & 3u) || thread < 0x08000000u || thread > 0x0c000000u - 568u)
        return 0;
    if (*(volatile uint32_t *)(uintptr_t)thread != 0x50544852u ||
        *(volatile uint8_t *)(uintptr_t)(thread + 0x230u) != 1) return 0;
    return ((detach_fn)0x08022749u)(thread) == 0;
}
#endif

static int enter(void)
{
    return !__atomic_exchange_n(&gate, 1, __ATOMIC_ACQUIRE);
}

static void leave(void)
{
    __atomic_store_n(&gate, 0, __ATOMIC_RELEASE);
}

static int stopping(void)
{
    return __atomic_load_n(&quitting, __ATOMIC_ACQUIRE);
}

void hba_worker_yield(void)
{
    /* Only a successful spawn proves the firmware sleep signature. */
    if (thread) sleep_us(1000);
}

/* SDK hb_time_uptime_ms has mutable static state shared by UI users.
 * Only use its raw, stateless microsecond read on the engine side. */
uint32_t hba_worker_ms(void)
{
    static uint32_t base, ms;
    uint32_t delta_ms = (hb_time_uptime_us() - base) / 1000u;
    base += delta_ms * 1000u;
    ms += delta_ms;
    return ms;
}

/* The SDK trace ring is single-writer. Defer worker breadcrumbs until a
 * UI poll, even when the screen stays dark. Tags are string literals. */
void hba_worker_log(const char *tag, uint32_t a, uint32_t b)
{
    if (!in_pump) { hb_trace_log(tag, a, b); return; }
    if (nlog >= LOG_CAP) {
        unsigned k = 0;
        while (k < RETAINED_COUNT && strcmp(tag, retained[k])) ++k;
        if (k == RETAINED_COUNT) { ++lost; return; }
        for (unsigned i = LOG_CAP; i < nlog; ++i) {
            if (strcmp(logbuf[i].tag, tag)) continue;
            --nlog;
            memmove(logbuf+i, logbuf+i+1, (nlog-i) * sizeof *logbuf);
            ++lost;
            break;
        }
    }
    logbuf[nlog].tag = tag;
    logbuf[nlog].a = a;
    logbuf[nlog++].b = b;
}

/* Sample while the task is playing, including when there are no UI frames.
 * Exclude cold allocation and pauses. Keep extrema separately from the
 * short trace queue, so even a multi-hour dark interval can be checked. */
static struct {
    uint32_t previous_ms, playing_ms, next_sample, next_report;
    uint32_t first, low, high, current, first_free, free;
    int active, report;
} heap;

static void sample_heap(int playing)
{
    if (!playing) { heap.active = 0; return; }
    uint32_t now = hba_worker_ms();
    if (heap.active) heap.playing_ms += now - heap.previous_ms;
    heap.previous_ms = now;
    heap.active = 1;
    if (heap.playing_ms < heap.next_sample) return;
    heap.next_sample = heap.playing_ms + 5000u;
    uint32_t largest = hb_os_heap_largest();
    heap.free = hb_os_heap_free();
    if (!heap.next_report) {
        heap.first = heap.low = heap.high = largest;
        heap.first_free = heap.free;
    }
    if (largest < heap.low) heap.low = largest;
    if (largest > heap.high) heap.high = largest;
    heap.current = largest;
    if (heap.playing_ms >= heap.next_report) {
        heap.next_report = heap.playing_ms + 30000u;
        heap.report = 1;
    }
}

static void drain(void)
{
    for (unsigned i = 0; i < nlog; ++i)
        hb_trace_log(logbuf[i].tag, logbuf[i].a, logbuf[i].b);
    if (lost) hb_trace_log("RALOST", lost, 0);
    nlog = lost = 0;
    if (heap.report) {
        hb_trace_log("RAHEAP", heap.first, heap.current);
        hb_trace_log("RAHEXT", heap.low, heap.high);
        hb_trace_log("RAHFREE", heap.first_free, heap.free);
        hb_trace_log("RAHSPAN", heap.playing_ms, heap.next_sample - 5000u);
        heap.report = 0;
    }
}

static hb_jack_t jack;
static int watch_jack;

#ifdef HBA_SPEECH
extern int speech_tick(void);
static int speech_busy;
#endif

static void tick(void)
{
#ifdef HBA_SPEECH
    speech_busy = speech_tick();
#endif
    if (watch_jack && hb_jack_lost(&jack, hb_jack_present())) {
        hb_audio_state_t a;
        hba_engine_get_state(&a);
        if (a.playing && hba_engine_pause()) {
            hba_engine_get_state(&a);
            heap.active = 0;
            hba_worker_log("UNPLUG", a.pos_ms, 0);
        }
    }
    hba_engine_tick();
}

#ifdef HBA_REFILL_HOST
/* Model a long dark interval with no UI drain on the simulated clock. */
void hba_test_dark_tick(unsigned reports)
{
    in_pump = 1;
    for (unsigned i = 0; i < reports; ++i) hba_worker_log("RAWORK", i, 0);
    tick();
    in_pump = 0;
}
#endif

static void *pump(void *arg)
{
    (void)arg;
    uint32_t start = hb_time_uptime_us(), ticks = 0, busy = 0;
    while (!stopping()) {
        uint32_t delay = 10000;
        if (enter()) {
            uint32_t t = hb_time_uptime_us();
            in_pump = 1;
            tick();
            hb_audio_state_t a;
            hba_engine_get_state(&a);
            publish_power(a.playing);
            sample_heap(a.playing);
            ticks++;
            uint32_t end = hb_time_uptime_us();
            busy += end - t;
            if (end - start >= 5000000u) {
                if (a.playing) {
                    hba_worker_log("RAWORK", ticks, (uint32_t)a.pos_ms);
                    hba_worker_log("RABUSY", busy, end - start);
                }
                start = end;
                ticks = busy = 0;
            }
            in_pump = 0;
            delay = a.playing ? 20000u : 50000u;
#ifdef HBA_SPEECH
            if (speech_busy) delay = 10000u;
#endif
            leave();
        }
        sleep_us(delay);
    }
    return NULL;
}

/* Controls can wait for one refill. Yield the core while waiting. */
static int control(void)
{
    while (!enter()) {
        if (stopping()) return 0;
        sleep_us(1000);
    }
    if (stopping()) { leave(); return 0; }
    drain();
    return 1;
}

#ifdef HBA_SPEECH
/* The service uses the same gate for commands, receiver and output.
 * The permanent pump drains in-flight synthesis even after UI teardown. */
int speech_lock(int poll)
{
    if (poll) {
        if (!enter()) return 0;
        drain();
        return 1;
    }
    return control();
}

int speech_worker_start(void)
{
    return thread || (hba_out_init() && spawn(pump));
}

void speech_unlock(void) { leave(); }
#endif

static int finish(int result)
{
    hba_engine_get_state(&last);
    publish_power(last.playing);
    leave();
    return result;
}

#if defined(HBA_DAEMON) || defined(HBA_REFILL_HOST)
/* First start strictly after pos. In a gap, back picks the last start.
 * Within a cue, back restarts only after the first two seconds. */
static int32_t cue_target(unsigned code, const hb_bg_cue_t *c, unsigned n, uint32_t pos)
{
    unsigned lo = 0, hi = n;
    while (lo < hi) {
        unsigned mid = lo + (hi - lo) / 2;
        if (c[mid].start_ms <= pos) lo = mid + 1;
        else hi = mid;
    }
    if (code == HB_KEY_DOUBLE) return lo < n ? (int32_t)c[lo].start_ms : -1;
    if (lo && pos < c[lo-1].end_ms && pos - c[lo-1].start_ms <= 2000u) --lo;
    return lo ? (int32_t)c[lo-1].start_ms : -1;
}

/* Read and act under one gate, including against unplug and EOF. Once
 * owned, even an edge or failed seek must not fall through to Music. */
int hba_worker_media(unsigned code, const hb_bg_cue_t *cues, unsigned count)
{
    if (!control()) return 0;
    hb_audio_state_t a;
    hba_engine_get_state(&a);
    if (!a.audio_ok || a.ended) return finish(0);
    hb_trace_log("BGKEY", code, a.pos_ms);
    int ok = 1;
    if (code == HB_KEY_SINGLE) {
        if (a.playing) heap.active = 0;
        ok = a.playing ? hba_engine_pause() : hba_engine_play();
    } else {
        int32_t target = cue_target(code, cues, count, a.pos_ms);
        if (target >= 0) ok = hba_engine_seek(target);
        else hb_trace_log("BGEDGE", code, count);
    }
    hba_engine_get_state(&a);
    hb_trace_log(ok ? "BGRESULT" : "BGFAIL", a.pos_ms, a.playing);
    return finish(1);
}
#endif

int hb_audio_pause_on_unplug(int enable)
{
    if ((enable != 0 && enable != 1) || !control()) return 0;
    if (enable == watch_jack) return finish(1);
    jack = (hb_jack_t){0};
    int present = enable ? hb_jack_present() : -1;
    watch_jack = enable && present >= 0;
    if (watch_jack) hb_jack_lost(&jack, present);
    return finish(!enable || watch_jack);
}

static int opened(int ok)
{
    watch_jack = 0;
    memset(&heap, 0, sizeof heap);
    heap.next_sample = 10000u;
#if !defined(HBA_REFILL_HOST)
    /* Home stops draws before prepare_unload runs on the next launch.
     * Close now, but keep the normal unload barrier for late voices. */
    if (ok && hb_shared->platform == HB_PLATFORM) hb_shared->on_exit = hb_audio_close;
#endif
    if (ok && !thread) {
        int started = spawn(pump);
        hb_trace_log("RATHREAD", started, thread);
#ifdef HBA_DAEMON
        if (!started) {
            hba_engine_close();
            ok = 0;
        }
#endif
    }
    return finish(ok);
}

int hb_audio_open(const char *root, const hb_audio_mp3_t *info)
{
    if (!control()) return 0;
    return opened(hba_engine_open(root, info));
}

int hb_audio_open_pcm(const hb_audio_pcm_t *items, unsigned count,
                      unsigned rate, unsigned channels)
{
    if (!control()) return 0;
    return opened(hba_engine_open_pcm(items, count, rate, channels));
}

int hb_audio_play(void)
{
    if (!control()) return 0;
    return finish(hba_engine_play());
}

void hb_audio_stop(void)
{
    if (!control()) return;
    hba_engine_stop();
    heap.active = 0;
    finish(1);
}

void hb_audio_close(void)
{
    if (!control()) return;
    watch_jack = 0;
    hba_engine_close();
    heap.active = 0;
    finish(1);
}

int hb_audio_start_at(int32_t ms)
{
    if (!control()) return 0;
    return finish(hba_engine_start_at(ms));
}

int hb_audio_seek(int32_t ms)
{
    if (!control()) return 0;
    return finish(hba_engine_seek(ms));
}

int hb_audio_pause(void)
{
    if (!control()) return 0;
    heap.active = 0;
    return finish(hba_engine_pause());
}

int hb_audio_get_state(hb_audio_state_t *out)
{
    if (!out) return 0;
    int fresh = 0;
    if (enter()) {
        if (!stopping()) {
            hba_engine_get_state(&last);
            fresh = 1;
        }
        leave();
    }
    *out = last;
    return fresh;
}

void hb_audio_frame(void)
{
    if (!enter()) return;
    if (!stopping()) {
        drain();
        if (!thread) {
            tick();
            hba_engine_get_state(&last);
            sample_heap(last.playing);
        }
    }
    leave();
}

int hba_worker_shutdown(void)
{
    __atomic_store_n(&quitting, 1, __ATOMIC_RELEASE);
    /* Serialize against open publishing the thread handle. New commands
     * are excluded by quitting, including on a retry after APPBUSY. */
    if (!enter()) return 0;
    leave();
    if (thread) {
        /* A late exit is safe. APPBUSY keeps the image alive for retry. */
        for (int i = 0; i < 60; ++i) {
            if (returned()) {
                hb_trace_log("RAJOIN", thread, i);
                thread = 0;
                break;
            }
            sleep_us(1000);
        }
        if (thread) return 0;
    }
    if (!enter()) return 0;
    drain();
    leave();
    return 1;
}
