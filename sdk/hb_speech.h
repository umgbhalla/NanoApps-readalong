#ifndef HB_SPEECH_H
#define HB_SPEECH_H
#include "hb_service.h"

/* Foreground, sentence-indexed speech. START copies all lines before
 * returning. STATUS is nonblocking, zero means poll again next frame. */
#define HB_SPEECH_V1 0x31535454u
enum { HB_SAY_STATUS, HB_SAY_START, HB_SAY_PAUSE, HB_SAY_RESUME, HB_SAY_STOP,
       HB_SAY_BOOK, HB_SAY_BOOK_STATUS, HB_SAY_ATTACH, HB_SAY_LEAVE,
       HB_SAY_KEY_QUERY, HB_SAY_KEY_ACTION };
enum { HB_SAY_IDLE, HB_SAY_PREPARING, HB_SAY_PLAYING, HB_SAY_HELD,
       HB_SAY_ENDED, HB_SAY_FAILED };
typedef struct {
    uint32_t op;
    const char *const *lines;
    uint32_t count, index;  /* zero-based first sentence, then current sentence */
    uint32_t state, elapsed_ms, error;
} hb_speech_t;

static inline int hb_speech(hb_speech_t *m)
{
    return hb_service_call(HB_SPEECH_V1, m, sizeof *m);
}

/* BOOK opts into Home playback. voice.lines names the ordered chapter
 * files relative to /Data/ReadAlong/books/<book>. voice.count counts
 * chapters, chapter and voice.index select the first chapter/sentence.
 * ATTACH is synchronous on launch. BOOK_STATUS polls without waiting. */
typedef struct {
    hb_speech_t voice;
    uint32_t chapter;
    char book[64];
} hb_speech_book_t;

static inline int hb_speech_book(hb_speech_book_t *m)
{
    return hb_shared && hb_shared->platform == HB_PLATFORM &&
           (hb_shared->services & HB_SERVICE_BOOK) &&
           hb_service_call(HB_SPEECH_V1, m, sizeof *m);
}
#endif
