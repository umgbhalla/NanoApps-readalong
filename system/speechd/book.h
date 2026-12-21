/* Bounded playlist copied once on the UI task. The refill task needs
 * only the current text. The three PCM slots own earlier utterances. */
#define MAX_CHAPTERS 128u
static struct {
    char id[64], paths[MAX_CHAPTERS][72];
    unsigned chapters, loaded, playing;
} book;

static int copy_name(char *dst, unsigned cap, const char *name, int file)
{
    if (!name || !*name) return 0;
    unsigned i = 0;
    for (; i < cap; ++i) {
        char c = name[i];
        dst[i] = c;
        if (!c) break;
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '-' || c == '_') continue;
        if (file && ((c == '/' && i == 8) || (c == '.' && i && name[i-1] != '.'))) continue;
        return 0;
    }
    if (i == cap) return 0;
    if (!file) return 1;
    return i > 13 && !strncmp(dst, "chapters/", 9) && !strcmp(dst+i-4, ".txt");
}

static int load_text(unsigned chapter)
{
    if (chapter >= book.chapters) return 0;
    char path[sizeof "/Data/ReadAlong/books//" + sizeof book.id + sizeof book.paths[0]];
    strcpy(path, "/Data/ReadAlong/books/");
    strcpy(path + strlen(path), book.id);
    strcpy(path + strlen(path), "/");
    strcpy(path + strlen(path), book.paths[chapter]);
    unsigned n = hb_fs_size(path);
    if (!n || n >= MAX_TEXT || hb_fs_read(path, pool->text, n) != n) return 0;
    pool->text[n] = 0;
    count = next = offset = 0;
    for (unsigned i = 0; i < n;) {
        unsigned start = i;
        while (i < n && pool->text[i] != '\n') {
            if (!pool->text[i]) return 0;
            ++i;
        }
        unsigned end = i++;
        while (end > start && (pool->text[end-1] == '\r' || pool->text[end-1] == ' ' ||
                               pool->text[end-1] == '\t')) --end;
        pool->text[end] = 0;
        if (start == end) continue;
        if (count == MAX_LINES) return 0;
        pool->offsets[count++] = start;
    }
    book.loaded = chapter;
    hba_worker_log("SAYLOAD", chapter, count);
    return count != 0;
}

static int copy_book(const hb_speech_book_t *m)
{
    if (!m->voice.lines || m->voice.count > MAX_CHAPTERS || m->chapter >= m->voice.count ||
        !copy_name(book.id, sizeof book.id, m->book, 0)) return 0;
    for (unsigned i = 0; i < m->voice.count; ++i)
        if (!copy_name(book.paths[i], sizeof book.paths[i], m->voice.lines[i], 1)) return 0;
    book.chapters = m->voice.count;
    book.playing = m->chapter;
    return load_text(m->chapter) && m->voice.index < count;
}
