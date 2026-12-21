#ifndef HB_VOCALIZER_H
#define HB_VOCALIZER_H
/* RetailOS 39A10023 Vocalizer. The firmware owns the callback code.
 * Drain each request until both the end callback and busy flag agree. */
#include "hb_heap.h"
#include "hb_sdk.h"

#define REG(a) (*(volatile uint32_t *)(a))
#define BYTE(a) (*(volatile uint8_t *)(a))
#define TTS 0x08811598u

static uintptr_t receiver;

static int voice_init(void)
{
    if (REG(0x08161d28) != 0x43f8e92d || REG(0x0813faf8) != 0x4917b57f ||
        REG(0x080bdb20) != 0x47f0e92d || REG(0x0816937c) != 0x08185301 ||
        REG(0x08161d90) != 0x08990530) return 5;
    hb_trace_log("TTSCOLD", REG(TTS), hb_os_heap_largest());
    if (BYTE(TTS+1) || BYTE(TTS+3) || hb_os_heap_largest() < 1048576) return 6;
    receiver = (uintptr_t)hb_os_alloc(224);
    if (!receiver) return 7;
    ((void (*)(uintptr_t, uint32_t))0x080bdb21u)(receiver, 0x74747320);
    hb_trace_log("TTSCTOR", REG(receiver), REG(receiver + 0x54));
    if (REG(receiver) != 0x087ae3b4 || REG(receiver + 0x54) != 0x40cf4000)
        return 11;
    ((void (*)(void))0x0813faf9u)();
    hb_trace_log("TTSINIT", REG(TTS), REG(TTS + 0x10));
    if (!BYTE(TTS+1) || BYTE(TTS+2) != 7 || !REG(TTS+0x10) || !REG(TTS+0x4c))
        return 8;
    return 0;
}

static void voice_submit(const char *text, unsigned len)
{
    ((void (*)(const char *, unsigned, unsigned, uintptr_t))0x08161d29u)
        (text, len, 7, receiver);
}

/* Copy a chunk, returning 0 when pending, 1 when finished and -1 on error. */
static int voice_read(int16_t *samples, unsigned *count, unsigned capacity)
{
    unsigned used = *count;
    uintptr_t mutex = receiver + 0xcc;
    ((void (*)(uintptr_t))0x0842b491u)(mutex);
    uint32_t frames = REG(receiver + 0x90);
    uintptr_t start = REG(receiver + 0x94);
    uintptr_t rd = REG(receiver + 0x88);
    uintptr_t end = REG(receiver + 0x98);
    /* Always drain valid ring data. A long utterance can exceed the
     * caller's capacity. Discard the excess until the end callback. */
    int overflow = used > capacity || frames > capacity-used;
    int valid = !frames || (frames <= 16384 &&
        start >= 0x08000000 && start <= 0x0bff8000 && end == start+32768 &&
        rd >= start && rd <= end && !(rd & 1));
    if (valid && frames) {
        for (unsigned i = 0; i < frames; ++i) {
            if (rd == end) rd = start;
            if (!overflow) samples[used++] = *(const int16_t *)rd;
            rd += 2;
        }
        REG(receiver + 0x88) = rd;
        REG(receiver + 0x90) = 0;
        BYTE(receiver + 0xdc) = 0;
    }
    int complete = BYTE(receiver + 0xda);
    ((void (*)(uintptr_t))0x0842b497u)(mutex);
    if (!valid) return -1;
    *count = overflow ? capacity + 1u : used;
    if (!complete || BYTE(TTS + 3)) return 0;
    if (!start || end != start+32768) return -1;
    /* End callback and the task's synchronous synthesis have both returned. */
    ((void (*)(uintptr_t, unsigned))0x0842b3d5u)(start, 63);
    REG(receiver + 0x94) = 0;
    BYTE(receiver + 0xda) = BYTE(receiver + 0xdb) = 0;
    return overflow ? -2 : 1;
}

static inline void voice_close(void)
{
    ((void (*)(uintptr_t))0x0825d02du)(receiver);
    receiver = 0;
}
#endif
