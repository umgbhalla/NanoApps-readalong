#include "ra_manifest.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static package_t book;
static chapter_view_t view;
static chapter_load_t job;
static int parse(const char *extra, const char *fields)
{
    char buf[1024];
    int n = snprintf(buf, sizeof buf, "{\"book\":{\"id\":\"test\"},%s"
        "\"chapters\":[{\"id\":\"one\",\"text\":\"one.txt\"%s}]}", extra, fields);
    return ra_manifest_parse(&book, buf, n);
}
static int read_text(const char *name, char *buf, int cap)
{
    assert(!strcmp(name,"one.txt") && cap > 32);
    strcpy(buf, "Hello!\n\nWorld.\n");
    return (int)strlen(buf);
}
static int pages(ra_chapter_t *c, const char *const *lines, const uint8_t *para, ra_pagination_t *p)
{
    (void)p;
    assert(c->sentence_count == 2 && !c->audio_duration_ms && !c->cue_count);
    assert(!strcmp(lines[1],"World.") && para[1]);
    return 0;
}
int main(void)
{
    const char *mode = "\"narration\":\"vocalizer\",";
    assert(!parse("", ""));
    assert(parse("", ",\"cues\":\"one.tsv\"") && !book.vocalizer);
    assert(!parse(mode, ",\"audio_id\":\"a\""));
    assert(!parse(mode, ",\"cues\":\"one.tsv\""));
    assert(!parse(mode, ",\"inline_image_count\":1"));
    assert(!parse(mode, ",\"end_ms\":1"));
    assert(!parse("\"audio\":{\"files\":[{\"id\":\"a\"}]},\"narration\":\"vocalizer\",", ""));
    assert(parse(mode, "") && book.vocalizer);
    chapter_begin(&job, &view, book.chapters);
    for (int i = 0; i < 10 && job.phase != CH_READY; ++i)
        assert(chapter_step(&job, read_text, pages) >= 0);
    assert(job.phase == CH_READY);
    puts("PASS explicit Vocalizer book, real chapter loader, no recording or cues");
}
