#ifndef CHAPTER_VOICE_H
#define CHAPTER_VOICE_H
#include "readalong.h"
#include "hb_audio.h"
#include "word_pcm.h"
#include <string.h>

#define SENTENCES HB_AUDIO_QUEUE_MAX
#define VOICE_ID "vocalizer"
#define MAX_PCM (34u * SPEECH_RATE)
typedef struct {
    const char *line[SENTENCES];
    uint8_t paragraph[SENTENCES];
    unsigned count;
    hb_audio_pcm_t spans[SENTENCES];
} voice_text_t;

/* ReadAlong chapter text is one sentence per line, blank paragraph breaks. */
static int split_lines(voice_text_t *v, char *text, unsigned size)
{
    int paragraph = 1;
    v->count = 0;
    for (unsigned i = 0; i < size; ) {
        unsigned first = i;
        while (i < size && text[i] != '\n') {
            if (!text[i]) return 0;
            ++i;
        }
        unsigned end = i;
        if (i < size) ++i;
        while (end > first && (text[end-1] == '\r' || text[end-1] == ' ' || text[end-1] == '\t')) --end;
        while (first < end && (text[first] == ' ' || text[first] == '\t')) ++first;
        if (first == end) { paragraph = 1; continue; }
        if (v->count == SENTENCES || end-first > 512) return 0;
        text[end] = 0; /* caller reserves one extra byte */
        v->line[v->count] = text + first;
        v->paragraph[v->count++] = paragraph;
        paragraph = 0;
    }
    return v->count > 0;
}

/* Round cumulative boundaries up. A fresh integer ms cannot select the next
 * sentence before its first source frame. Never sum rounded durations. */
static unsigned cue_ms(unsigned frames)
{
    return (frames * 1000u + SPEECH_RATE-1u) / SPEECH_RATE;
}

static int map_chapter(ra_chapter_t *ch, const voice_text_t *v)
{
    unsigned total = 0;
    for (unsigned i = 0; i < v->count; ++i) {
        unsigned n = v->spans[i].frames;
        if (!n || n > MAX_PCM-total) return 0;
        total += n;
    }
    if (!total || ra_chapter_init(ch, "ch01", "The Light on the Point", VOICE_ID,
                                  cue_ms(total), 0, cue_ms(total)) < 0) return 0;
    for (unsigned i = 0; i < v->count; ++i)
        if (ra_chapter_add_sentence(ch, v->line[i]) < 0) return 0;
    unsigned start = 0;
    for (unsigned i = 0; i < v->count; ++i) {
        unsigned end = start + v->spans[i].frames;
        if (ra_chapter_add_cue(ch, ch->text_id[i], cue_ms(start), cue_ms(end), RA_CUE_TEXT) < 0)
            return 0;
        start = end;
    }
    return ra_chapter_finish(ch) == 0;
}
#endif
