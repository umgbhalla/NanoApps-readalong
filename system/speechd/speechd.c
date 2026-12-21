/* A boot-lifetime receiver, one copied chapter and three rotating PCM
 * slots. Only the firmware sees the receiver. No app pointer crosses Home. */
#include "hb_speech.h"
#include "hb_audio_power.h"
#include "hb_heap.h"
#include "hb_keys.h"
#include "hb_jack.h"
#include "audio/hba_worker.h"
#include "audio/hba_output.h"
#include "word_pcm.h"
#include <string.h>
#ifndef SPEECH_TEST
#include "vocalizer.h"
#endif

extern int speech_lock(int poll);
extern void speech_unlock(void);
extern int speech_worker_start(void);

#define MAX_LINES 768u
#define MAX_TEXT 98304u
#define NATIVE_CAP 192000u
#define PCM_CAP (12u * SPEECH_RATE)
#define CHUNK_BYTES 144u
#define SLOTS 3u

typedef struct {
    char text[MAX_TEXT];
    unsigned offsets[MAX_LINES];
    int16_t samples[NATIVE_CAP], pcm[SLOTS][PCM_CAP];
} storage_t;

static hb_shared_t private_state, *host;
static storage_t *pool;
static unsigned owner, count, next, offset, current, head, ready;
static struct { uint64_t begin, end; unsigned line, chapter; } slot[SLOTS];
/* Absolute book frames. Render can be several blocks ahead of sound. */
static uint64_t base, cursor, position, tail;
static unsigned opened, detached;
static hb_jack_t jack;
static unsigned active, held, ended, pending, discard, used, failure, init_error;
static unsigned initialized, since, submitted, elapsed;

#include "book.h"

static int copy_chapter(const hb_speech_t *m)
{
    if (!m->lines || !m->count || m->count > MAX_LINES || m->index >= m->count)
        return 0;
    unsigned n = 0;
    for (unsigned i = 0; i < m->count; ++i) {
        const char *line = m->lines[i];
        if (!line || !*line) return 0;
        pool->offsets[i] = n;
        do {
            if (n == MAX_TEXT) return 0;
            pool->text[n++] = *line;
        } while (*line++);
    }
    return 1;
}

/* Prefer spaces at a phrase boundary. Never split a UTF-8 code point. */
static unsigned phrase_bytes(const char *s)
{
    unsigned n = 0, space = 0;
    while (n < CHUNK_BYTES && s[n]) {
        if (s[n] == ' ' && n) space = n;
        ++n;
    }
    if (!s[n]) return n;
    if (space) return space;
    while (n && ((unsigned char)s[n] & 0xc0u) == 0x80u) --n;
    return n;
}

static void power(void)
{
    if (owner && (host->services & HB_SERVICE_AUDIO_POWER))
        hb_audio_power_publish(book.chapters ? &host->speech_audio_us : &host->surface_audio_us,
                               !held && !ended && !failure);
}

static void stop(void)
{
    if (opened) hba_out_close();
    opened = 0;
    if (pending) discard = 1;
    held = 1;
    power();
    book.chapters = book.loaded = book.playing = detached = 0;
    owner = count = next = offset = active = ready = held = ended = failure = elapsed = 0;
    base = cursor = position = tail = head = 0;
}

static void release_idle(void)
{
    if (!owner && !pending && pool) {
        hb_os_free(pool);
        pool = NULL;
    }
}

static void fail(unsigned error)
{
    if (!failure) hba_worker_log("SAYFAIL", error, current);
    failure = error;
    if (opened) hba_out_close();
    opened = 0;
    active = ready = 0;
    if (pending) discard = 1;
    power();
}

static void submit(void)
{
    const char *s = pool->text + pool->offsets[next] + offset;
    unsigned n = phrase_bytes(s);
    if (!n) { fail(12); return; }
    submitted = next;
    unsigned bytes = n;
    offset += n;
    while (s[n] == ' ') { ++n; ++offset; }
    if (!s[n]) { ++next; offset = 0; }
    used = 0;
    since = hb_time_uptime_us();
    pending = 1;
    hba_worker_log("SAYREQ", submitted, since);
    voice_submit(s, bytes);
}

static void receive(void)
{
    int rc = voice_read(pool->samples, &used, NATIVE_CAP);
    if (!rc) {
        if (!discard && hb_time_uptime_us() - since > 20000000u) fail(13);
        return;
    }
    pending = 0;
    if (rc == -1) {
        /* An invalid ring cannot safely be reused or freed. Quarantine
         * the receiver for the boot. Never submit a second request. */
        init_error = 14;
        if (owner) fail(init_error);
        return;
    }
    if (discard) {
        discard = 0;
        hba_worker_log("SAYDRAIN", submitted, used);
        return;
    }
    if (rc < 0) { fail(15); return; }
    unsigned filling = (head + ready) % SLOTS;
    unsigned frames = word_pcm(pool->samples, used, pool->pcm[filling], PCM_CAP);
    if (!frames) { fail(16); return; }
    uint32_t hash = 2166136261u;
    for (unsigned i = tail ? 0 : SPEECH_RATE * 80 / 1000; i < frames; ++i)
        hash = (hash ^ (uint16_t)pool->pcm[filling][i]) * 16777619u;
    hba_worker_log("SAYPCM", frames, hash);
    slot[filling].begin = tail;
    slot[filling].line = submitted;
    slot[filling].chapter = book.loaded;
    tail += frames;
    slot[filling].end = tail;
    ++ready;
}

/* A single SFX chain crosses phrase boundaries. Retain buffers until
 * the actual playhead passes them, so pause can drop all rendered lead. */
static uint32_t pull(int16_t *dst, uint32_t wanted, void *ctx)
{
    (void)ctx;
    unsigned n = 0;
    for (unsigned j = 0; j < ready && n < wanted; ++j) {
        unsigned i = (head + j) % SLOTS;
        while (cursor < slot[i].end && n < wanted) {
            int16_t sample = pool->pcm[i][cursor++ - slot[i].begin];
            *dst++ = sample;
            *dst++ = sample;
            ++n;
        }
    }
    return n;
}

static void progress(void)
{
    hba_out_pos_t pos;
    uint64_t done;
    hba_out_get_pos(&pos);
    if (hba_out_take_starved(&done)) {
        /* The previous live counter can lead the last whole block.
         * A retired phrase has already been released. */
        position = base + done;
        if (ready && position < slot[head].begin) position = slot[head].begin;
        if (!ready) position = tail;
        hba_out_stop();
        active = 0;
    } else {
        uint64_t played = base + pos.completed_frames + pos.in_block_frames;
        if (played > position) position = played;
        if (hba_out_finished()) active = 0;
    }
    while (ready && position >= slot[head].end) {
        head = (head + 1) % SLOTS;
        --ready;
    }
    if (ready) {
        book.playing = slot[head].chapter;
        current = slot[head].line;
        elapsed = (unsigned)(position - slot[head].begin) * 1000u / SPEECH_RATE;
    }
}

static void pause_voice(void)
{
    if (active) {
        progress();
        hba_out_pause();
        active = 0;
    }
    held = 1;
}

/* Owner-independent keys are internal calls from the resident only.
 * The foreground key ring gets first refusal. Consume boundary gestures. */
static int media_key(hb_speech_t *m)
{
    if (!owner || !book.chapters || ended || failure) return 0;
    if (m->op == HB_SAY_KEY_QUERY) return 1;
    if (m->op != HB_SAY_KEY_ACTION) return 0;
    unsigned code = m->index;
    if (code == HB_KEY_SINGLE) {
        if (held) held = 0;
        else pause_voice();
    } else {
        unsigned target = current;
        if (code == HB_KEY_DOUBLE) ++target;
        else if (code == HB_KEY_TRIPLE && elapsed < 2000 && target) --target;
        if (book.loaded != book.playing && !load_text(book.playing)) {
            fail(18);
            return 1;
        }
        if (target >= count) target = current;
        if (opened) hba_out_close();
        if (pending) discard = 1;
        active = opened = ready = head = offset = elapsed = 0;
        cursor = base = tail = position = 0;
        next = current = target;
    }
    hb_trace_log("SAYKEY", code, current);
    return 1;
}

/* Under the refill gate. Pausing keeps the held sample and finishes only
 * an outstanding request. A late synthesis can restart a drained chain. */
int speech_tick(void)
{
    if (pending) receive();
    if (!owner) { release_idle(); return pending; }
    if ((failure || ended) && detached) {
        stop();
        release_idle();
        return pending;
    }
    if (failure) return pending;
    if (book.chapters && !held && !ended && hb_jack_lost(&jack, hb_jack_present())) {
        pause_voice();
        hba_worker_log("SAYJACK", book.playing, current);
    }
    if (active) progress();
    if (!held && !active && ready) {
        cursor = base = position;
        opened = 1;
        if (!hba_out_start(SPEECH_RATE, pull, NULL, HBA_OUT_FADE_IN)) {
            fail(17);
            return 0;
        }
        book.playing = slot[head].chapter;
        current = slot[head].line;
        elapsed = (unsigned)(position - slot[head].begin) * 1000u / SPEECH_RATE;
        active = 1;
        hba_worker_log("SAYSTART", current, position);
    }
    if (!held && ready < SLOTS && !pending) {
        if (next == count && book.loaded + 1 < book.chapters) {
            /* All earlier text has been synthesized. Queue the next
             * chapter before the last old PCM leaves the mixer. */
            hba_worker_log("SAYJOIN", book.loaded + 1, (unsigned)tail);
            if (!load_text(book.loaded + 1)) { fail(18); return 0; }
        }
        if (next < count) submit();
    }
    if (!ended && !active && !pending && !ready && next == count && book.loaded + 1 >= book.chapters) {
        ended = 1;
        if (opened) hba_out_close();
        opened = 0;
        hba_worker_log("SAYEND", current, position);
    }
    power();
    return pending || active;
}

static int start(uint32_t caller, hb_speech_t *m)
{
    if (init_error) return 0;
    stop();
    if (!pool) {
        /* Only the chapter needs a contiguous block. The warm voice and
         * receiver can split the heap across chapter changes or re-entry. */
        unsigned largest = hb_os_heap_largest(), available = hb_os_heap_free();
        if (largest >= sizeof *pool && available >= sizeof *pool + 1536u * 1024u)
            pool = hb_os_alloc(sizeof *pool);
        hb_trace_log(pool ? "SAYHEAP" : "SAYNOMEM", largest, available);
    }
    if (!pool) return 0;
    if (m->op == HB_SAY_BOOK) {
        if (!(host->services & HB_SERVICE_BOOK) || !copy_book((hb_speech_book_t *)m)) return 0;
        jack = (hb_jack_t){0};
    } else {
        if (!copy_chapter(m)) return 0;
        count = m->count;
    }
    if (!speech_worker_start()) return 0;
    if (!initialized) {
        init_error = voice_init();
        if (init_error) { hb_trace_log("SAYINIT", init_error, 0); return 0; }
        initialized = 1;
    }
    owner = caller;
    next = current = m->index;
    return 1;
}

static int send(uint32_t caller, void *message)
{
    hb_speech_t *m = message;
    if (!m || !speech_lock(m->op == HB_SAY_STATUS || m->op == HB_SAY_BOOK_STATUS)) return 0;
    if (!caller) {
        int handled = media_key(m);
        power();
        speech_unlock();
        return handled;
    }
    int ok = !owner || caller == owner;
    if (ok) switch (m->op) {
    case HB_SAY_BOOK:
    case HB_SAY_START:
        ok = start(caller, m);
        if (!ok && !owner) stop();
        break;
    case HB_SAY_BOOK_STATUS:
    case HB_SAY_ATTACH: {
        hb_speech_book_t *b = (hb_speech_book_t *)m;
        if ((ok = owner && book.chapters)) {
            b->chapter = book.playing;
            strcpy(b->book, book.id);
            if (m->op == HB_SAY_ATTACH) detached = 0;
        }
        break;
    }
    case HB_SAY_LEAVE:
        if (!book.chapters || ended || failure) stop();
        else {
            detached = 1;
            hb_trace_log("SAYAWAY", book.playing, current);
        }
        break;
    case HB_SAY_STATUS: break;
    case HB_SAY_PAUSE:
        ok = owner && !ended && !failure;
        if (ok) pause_voice();
        break;
    case HB_SAY_RESUME:
        ok = owner && held && !failure;
        if (ok) held = 0;
        break;
    case HB_SAY_STOP: stop(); break;
    default: ok = 0; break;
    }
    if (ok) {
        m->state = !owner ? HB_SAY_IDLE : failure ? HB_SAY_FAILED :
                   ended ? HB_SAY_ENDED : held ? HB_SAY_HELD :
                   active ? HB_SAY_PLAYING : HB_SAY_PREPARING;
        m->index = current;
        m->elapsed_ms = elapsed;
        m->error = failure;
    }
    release_idle();
    power();
    speech_unlock();
    return ok;
}

static const hb_service_api_t api = {HB_SPEECH_V1, sizeof api, send};
#ifdef __arm__
__attribute__((section(".text.entry"), used, noinline))
#endif
const hb_service_api_t *payload_entry(hb_shared_t *resident)
{
    if (!resident || resident->magic != HB_SHARED_MAGIC ||
        resident->version != HB_SHARED_VERSION) return NULL;
    host = resident;
    private_state.trace = resident->trace;
    hb_shared = &private_state;
    return &api;
}
