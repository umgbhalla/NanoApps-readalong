#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define SPEECH_TEST
static int voice_init(void) { return 0; }
static int result, inflight;
static char phrase[145];
static void voice_submit(const char *s, unsigned n)
{
    assert(!inflight && n && n < sizeof phrase);
    memcpy(phrase, s, n);
    phrase[n] = 0;
    inflight = 1;
}
static int voice_read(int16_t *dst, unsigned *n, unsigned limit)
{
    assert(inflight && limit >= 320);
    if (!result) return 0;
    inflight = 0;
    for (*n = 0; *n < 320; ++*n) dst[*n] = phrase[0];
    return result;
}

#include "../../system/speechd/speechd.c"

hb_shared_t *hb_shared;
static uint32_t now = 123, free_bytes = 8000000;
static unsigned played, finished, starts, drains;
static hba_out_pull_fn render;
static int16_t buf[2000];
uint32_t hb_time_uptime_us(void) { return now; }
static uint32_t largest = 8000000;
uint32_t hb_os_heap_largest(void) { return largest; }
uint32_t hb_os_heap_free(void) { return free_bytes; }
void *hb_os_alloc(uint32_t n) { return malloc(n); }
void hb_os_free(void *p) { free(p); }
void hb_trace_log(const char *s, uint32_t a, uint32_t b) { (void)s; (void)a; (void)b; }
void hba_worker_log(const char *s, uint32_t a, uint32_t b)
{ if (!strcmp(s, "SAYDRAIN")) ++drains; hb_trace_log(s,a,b); }
int speech_lock(int poll) { (void)poll; return 1; }
void speech_unlock(void) {}
int speech_worker_start(void) { return 1; }
void hba_out_close(void) { render = NULL; }
void hba_out_stop(void) { render = NULL; }
void hba_out_pause(void) { render = NULL; }
void hba_out_get_pos(hba_out_pos_t *p) { *p = (hba_out_pos_t){.completed_frames = played}; }
int hba_out_finished(void) { return finished; }
int hba_out_take_starved(uint64_t *n) { (void)n; return 0; }
int hba_out_start(uint32_t hz, hba_out_pull_fn fn, void *ctx, unsigned flags)
{
    assert(hz == 22050 && !ctx && flags == HBA_OUT_FADE_IN);
    render = fn;
    ++starts;
    played = finished = 0;
    return 1;
}

static hb_speech_t command(unsigned op)
{
    hb_speech_t m = {.op = op};
    assert(send(42, &m));
    return m;
}

int main(void)
{
    hb_shared_t sh = {.magic = HB_SHARED_MAGIC, .version = HB_SHARED_VERSION,
                      .services = HB_SERVICE_AUDIO_POWER};
    assert(payload_entry(&sh) == &api);
    char a[] = "Alpha";
    const char *lines[] = {a, "Beta", "Charlie"};
    hb_speech_t m = {.op = HB_SAY_START, .lines = lines};
    assert(!send(42, &m) && !pool);
    m.count = MAX_LINES + 1;
    assert(!send(42, &m) && !pool);
    m.count = 3;
    free_bytes = sizeof *pool;
    assert(!send(42, &m) && !pool);
    free_bytes = 8000000;
    largest = sizeof *pool - 1;
    assert(!send(42, &m) && !pool);
    largest = sizeof *pool + 4096;
    assert(send(42, &m) && sh.surface_audio_us == now);
    a[0] = 'X';
    assert(!send(43, &m) && speech_tick() && !strcmp(phrase,"Alpha"));
    result = 1;
    assert(speech_tick() && render && !strcmp(phrase,"Beta"));
    speech_tick();
    assert(render(buf, 600, NULL) == 600 && starts == 1);
    assert(buf[881] == 'A' && buf[882] == 'B');
    assert(!strcmp(phrase,"Charlie"));
    played = 200;
    assert(command(HB_SAY_PAUSE).state == HB_SAY_HELD && !sh.surface_audio_us && !render);
    assert(!speech_tick() && position == 200);
    command(HB_SAY_RESUME);
    speech_tick();
    assert(render(buf, 682, NULL) == 682 && buf[481] == 'A' && buf[482] == 'B');
    played = 241;
    speech_tick();
    assert(command(HB_SAY_STATUS).index == 1 && !strcmp(phrase, "Charlie"));
    speech_tick();
    assert(render(buf, 600, NULL) == 441 && buf[0] == 'C' && starts == 2);
    played = 682;
    speech_tick();
    assert(current == 2);
    played += 441;
    finished = 1;
    assert(!speech_tick() && command(HB_SAY_STATUS).state == HB_SAY_ENDED);
    command(HB_SAY_STOP);
    assert(!pool && !sh.surface_audio_us);
    sh.surface_audio_us = 99;
    speech_tick();
    assert(sh.surface_audio_us == 99);

    result = 0;
    assert(send(42, &m) && speech_tick());
    command(HB_SAY_STOP);
    assert(pool && !owner && speech_tick());
    m.index = 2;
    assert(send(42,&m) && speech_tick());
    result = 1;
    assert(speech_tick() && drains == 1 && !render && !strcmp(phrase,"Charlie"));
    command(HB_SAY_STOP);
    assert(!speech_tick() && drains == 2 && !pool);
    result = -2;
    assert(send(42,&m) && speech_tick());
    assert(!speech_tick() && command(HB_SAY_STATUS).error == 15 && !render);
    command(HB_SAY_STOP);
    result = 0;
    assert(send(42,&m) && speech_tick());
    now += 20000001;
    assert(speech_tick() && command(HB_SAY_STATUS).error == 13);
    command(HB_SAY_STOP);
    result = 1;
    assert(!speech_tick() && !pool);
    char unicode[150];
    memset(unicode, 'a', 143);
    strcpy(unicode+143, "\xc3\xa9!");
    assert(phrase_bytes(unicode) == 143);
    unicode[80] = ' ';
    assert(phrase_bytes(unicode) == 80);
    puts("PASS speech ownership, lookahead, joins, held samples, navigation, teardown, errors");
}
