/* Text-only ReadAlong pilot for a disposable 39A10023 guest. */
#include "hb_sdk.h"
#include "ra_ui.h"
#include "ra_theme.h"
#include "ra_fonts.h"
#include "chapter_voice.h"
#include "vocalizer.h"

static char text[8193];
static voice_text_t source;
static ra_chapter_t chapter;
static ra_ui_t *ui;
static lv_obj_t *status;
static int16_t native[192000], pcm[MAX_PCM];
static unsigned current, used, total;
static uint32_t since;
static int last = -1, finished;

static void fail(unsigned code)
{
    hb_trace_log("TTSFAIL", code, current);
    hb_lv_set_frame_cb(NULL);
    if (status) lv_label_set_text(status, "Speech unavailable");
}

static void submit(void)
{
    lv_label_set_text_fmt(status, "Preparing sentence %u of %u", current+1, source.count);
    used = 0;
    const char *line = source.line[current];
    unsigned n = strlen(line);
    hb_trace_log("SAYTEXT", current, ra_fnv1a32(line, n));
    since = hb_time_uptime_us();
    voice_submit(line, n);
}

static void seek(void *ctx, int32_t ms)
{
    (void)ctx;
    if (hb_audio_seek(ms)) finished = 0;
}

static void playing(void *ctx, int play)
{
    (void)ctx;
    if (play) { if (hb_audio_play()) finished = 0; }
    else hb_audio_pause();
}

static void update(void)
{
    hb_audio_state_t a;
    hb_audio_frame();
    if (!hb_audio_get_state(&a)) return;
    ra_ui_update(ui, VOICE_ID, a.pos_ms, a.playing);
    int visible = ra_ui_highlighted_sentence(ui);
    if (visible != last) {
        last = visible;
        hb_trace_log("SAYMARK", visible, a.pos_ms);
        hb_trace_log("SAYPAGE", ra_ui_state(ui)->page, hb_time_uptime_us());
    }
    if (a.ended && !finished) {
        finished = 1;
        hb_trace_log("SAYEND", a.pos_ms, hb_time_uptime_us());
    }
}

static int chapter_count(void *ctx) { (void)ctx; return 1; }
static int chapter_index(void *ctx) { (void)ctx; return 0; }
static const char *chapter_title(void *ctx, int index)
{
    (void)ctx;
    return index == 0 ? chapter.title : "";
}

static void contents(void *ctx, int index)
{
    (void)ctx; (void)index;
    ra_ui_set_drawer_open(ui, 0);
}

static void shelf(void *ctx)
{
    (void)ctx;
    ra_ui_set_drawer_open(ui, 1);
}

static void drain(void)
{
    int result = voice_read(native, &used, sizeof native / sizeof *native);
    if (result < 0 || hb_time_uptime_us() - since > 15000000u) return fail(20);
    if (!result) return;
    unsigned n = word_pcm(native, used, pcm + total, MAX_PCM-total);
    if (!n) return fail(21);
    source.spans[current] = (hb_audio_pcm_t){pcm+total, n};
    uint32_t hash = 2166136261u;
    for (unsigned i = current ? 0 : SPEECH_RATE*80/1000; i < n; ++i)
        hash = (hash ^ (uint16_t)pcm[total+i]) * 16777619u;
    total += n;
    hb_trace_log("SAYPCM", n, hash);
    hb_trace_log("SAYCOST", used, hb_time_uptime_us() - since);
    if (++current < source.count) return submit();
    voice_close();
    if (!map_chapter(&chapter, &source) ||
        ra_ui_paginate(&chapter, source.line, source.paragraph, NULL) < 0) return fail(22);
    ra_ui_callbacks_t cb = {
        .seek = seek, .set_playing = playing, .chapter_count = chapter_count,
        .current_chapter = chapter_index, .chapter_title = chapter_title,
        .switch_chapter = contents, .exit_to_library = shelf
    };
    ui = ra_ui_create(lv_screen_active(), &cb);
    if (!ui) return fail(23);
    lv_obj_delete(lv_obj_get_parent(status));
    status = NULL;
    ra_ui_open_opts_t opts = {.book_title = "The Lantern Keeper", .chapter_id = chapter.id,
        .audio_id = VOICE_ID, .playing = 1, .start_following = 1};
    ra_ui_open_chapter(ui, &chapter, source.line, source.paragraph, &opts);
    if (!hb_audio_open_pcm(source.spans, source.count, SPEECH_RATE, 1) || !hb_audio_play())
        return fail(24);
    hb_trace_log("SAYPLAY", total, hb_time_uptime_us());
    hb_lv_set_frame_cb(update);
    update();
}

HB_APP_ENTRY(payload_entry)
{
    hb_trace_init();
    hb_wake_lock(true);
    lv_obj_t *screen = lv_screen_active();
    lv_obj_set_style_bg_color(screen, lv_color_hex(ra_theme()->paper), 0);
    lv_obj_t *loading = lv_obj_create(screen);
    lv_obj_remove_style_all(loading);
    lv_obj_set_size(loading, 240, 432);
    lv_obj_set_style_text_color(loading, lv_color_hex(ra_theme()->ink), 0);
    lv_obj_t *title = lv_label_create(loading);
    lv_obj_set_style_text_font(title, &ra_font_head20, 0);
    lv_label_set_text(title, "The Lantern Keeper");
    lv_obj_align(title, LV_ALIGN_CENTER, 0, -20);
    status = lv_label_create(loading);
    lv_obj_set_style_text_font(status, &ra_font_ui14, 0);
    lv_obj_set_style_text_color(status, lv_color_hex(ra_theme()->hilite), 0);
    lv_label_set_text(status, "Preparing narration");
    lv_obj_align(status, LV_ALIGN_CENTER, 0, 12);
    if (!hb_fs_exists("/Data/speech-guest.flag")) return fail(1);
    unsigned n = hb_fs_read("/Data/ReadAlong/books/the-lantern-keeper/chapters/ch01.txt",
                            text, sizeof text);
    if (n >= sizeof text || !split_lines(&source, text, n)) return fail(2);
    hb_trace_log("SAYBEGIN", source.count, hb_time_uptime_us());
    int err = voice_init();
    if (err) return fail(err);
    submit();
    hb_lv_set_frame_cb(drain);
}
