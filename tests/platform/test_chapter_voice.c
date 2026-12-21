#include <assert.h>
#include <stdio.h>
#include "chapter_voice.h"

static char text[8193];
static ra_chapter_t ch;
static voice_text_t v;
static int16_t src[192000], dst[264600];

int main(int argc, char **argv)
{
    assert(argc == 2);
    char breaks[] = "   First. \r\n\nSecond!\nThird?";
    assert(split_lines(&v, breaks, sizeof breaks-1) && v.count == 3);
    assert(!strcmp(v.line[0], "First.") && !strcmp(v.line[2], "Third?"));
    assert(v.paragraph[0] && v.paragraph[1] && !v.paragraph[2]);
    char bad[] = "cut\0off";
    assert(!split_lines(&v, bad, sizeof bad-1));
    memset(text, 'x', 513);
    assert(!split_lines(&v, text, 513));
    for (unsigned i = 0; i <= SENTENCES; ++i) { text[2*i] = 'x'; text[2*i+1] = '\n'; }
    assert(!split_lines(&v, text, 2*(SENTENCES+1)));
    FILE *f = fopen(argv[1], "rb");
    assert(f);
    unsigned n = fread(text, 1, sizeof text, f);
    assert(feof(f) && !ferror(f));
    fclose(f);
    assert(split_lines(&v, text, n) && v.count == 5);
    assert(v.paragraph[0] && !v.paragraph[1] && v.paragraph[2] && v.paragraph[4]);
    assert(!map_chapter(&ch, &v));
    src[191999] = 97;
    assert(word_pcm(src, 192000, dst, 264600) == 264600 && dst[264599] == 97);
    assert(!word_pcm(src, 192001, dst, 264600));
    for (unsigned i = 0; i < v.count; i++) v.spans[i].frames = 44101 + i;
    assert(map_chapter(&ch, &v));
    assert(!strcmp(ch.text_id[0], "ch01-d6676374"));
    ra_state_t st;
    ra_state_init(&st);
    assert(ra_state_open_chapter(&st, &ch, 0, VOICE_ID, 1, 1) >= 0);
    unsigned frames = 0;
    for (unsigned i = 0; i < v.count; ++i) {
        frames += v.spans[i].frames;
        int t = (int)((frames * 1000ull + 22049) / 22050);
        ra_state_update(&st, VOICE_ID, t-1, 0);
        assert(st.active_sentence == (int)i);
        ra_state_update(&st, VOICE_ID, t, 1);
        assert(st.active_sentence == (i+1 == v.count ? -1 : (int)i+1));
    }
    ra_state_update(&st, VOICE_ID, 0, 0);
    assert(st.active_sentence == 0 && !st.playing);
    v.spans[0].frames = MAX_PCM;
    assert(!map_chapter(&ch, &v));
    puts("PASS actual ReadAlong text IDs, input limits, 12s resampling, cumulative cues, pause and rewind");
}
