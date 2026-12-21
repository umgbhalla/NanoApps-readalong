/* Demo for the ReadAlong Lantern fixture staged by tests/platform/guest.py.
 * Tap to pause/resume. The bottom red button closes the background stream. */
#include "hb_background.h"
#include "hb_position.h"
#include "hb_resume.h"
#include "hb_raw_surface.h"
#include "hb_sdk.h"

#if defined(HB_JACK_GUEST) || defined(HB_JACK_AWAY)
#include "../../tests/platform/jack_guest.h"
#endif

#ifdef HB_HOME_GUEST
#include "hb_home.h"
#include "hb_keys.h"
static hb_keys_t keys;
static int leave_on_up;
static void home_exit(void) { hb_trace_log("HOMEEXIT", hb_shared->foreground, keys.last); }
#endif

#ifdef HB_NOW_PLAYING_GUEST
#include "../../tests/platform/now_playing.h"
#endif

static const hb_audio_mp3_t lantern = {
    .present = 1, .format = "mp3-cbr-segments", .codec = "mp3",
    .sample_rate = 22050, .channels = 1, .bitrate_kbps = 48,
    .frame_samples = 576, .frames_per_segment = 1280, .preroll_frames = 4,
    .total_frames = 1864, .segment_count = 2, .dir = "audio/seg",
    .pattern = "s%04d.mp3", .duration_ms = 48692
};
static hb_resume_t resume = {
    .book = "the-lantern-keeper",
    .edition = "9afca93c5425a920dc8715fc0b3a77fde8e20016f7bf60809dbec94c881044ca"
};
static hb_bg_message_t m;
static int down, last_second;

void hb_raw_init(int w, int h)
{
    (void)w;
    (void)h;
#ifdef HB_SNAPSHOT_GUEST
    static uint16_t snap[HB_LAUNCH_PIXELS];
    int captured = hb_launch_snapshot(snap, HB_LAUNCH_PIXELS);
    volatile uint32_t *lcd = (volatile uint32_t *)0x38900000u;
    hb_trace_log("SNAPBASE", lcd[9], lcd[8]);
    hb_trace_log("SNAPSIZE", lcd[12], lcd[10]);
    if (hb_fs_exists("/Data/snap.flg")) {
        const char *file = !hb_fs_exists("/Data/snap1.bin") ? "/Data/snap1.bin" :
                           !hb_fs_exists("/Data/snap2.bin") ? "/Data/snap2.bin" :
                           "/Data/snap3.bin";
        hb_trace_log("SNAPDUMP", captured, captured && hb_fs_write(file, snap, sizeof snap));
    }
#endif
    last_second = -1;
#ifdef HB_HOME_GUEST
    hb_trace_log("HOMEKEY", hb_keys_claim(&keys), hb_shared->ra_media.seq);
    hb_shared->on_exit = home_exit;
#endif
#ifdef HB_JACK_AWAY
    if (hb_shared->foreground == 0x19e6e9f3u) {
        jack_event(0x60001, 1);
        return;
    }
#endif
    m.op = HB_BG_STATUS;
    hb_background(&m);
#ifdef HB_NOW_PLAYING_GUEST
    observe_music(m.owner ? 3 : 0, &m.state);
#endif
    if (m.owner) {
        hb_position_t saved = {.op = HB_POSITION_READ};
        if (hb_position(&saved) && saved.publisher == m.owner && saved.track == m.track)
            hb_trace_log("POSREAD", saved.ms, saved.seq);
        hb_trace_log("BGRETURN", m.state.pos_ms, m.owner);
        return;
    }
    m.op = HB_BG_OPEN;
    m.track = 1;
    m.root = "/Data/ReadAlong/books/the-lantern-keeper";
    m.stream = &lantern;
    if (!hb_background(&m)) return;
    /* Chronological text intervals from the two Lantern chapters. */
    const hb_bg_cue_t cues[] = {
        {0,6888}, {7488,11128}, {11728,15396}, {15996,20777}, {21377,25362},
        {28475,32871}, {33471,38564}, {39164,43543}, {44143,48124}
    };
    hb_bg_set_cues(m.track, cues, sizeof cues / sizeof cues[0]);
    m.op = HB_BG_JACK;
    m.ms = 1;
    hb_trace_log("JACKARM", hb_background(&m), 0);
    resume.op = HB_RESUME_LOAD;
    resume.duration_ms = m.state.duration_ms;
    if (hb_resume(&resume)) {
        m.op = HB_BG_SEEK;
        m.ms = resume.ms;
        if (hb_background(&m) && m.state.paused && !m.state.playing)
            hb_trace_log("RESTORE", m.state.pos_ms, resume.seq);
        return;
    }
    m.op = HB_BG_PLAY;
    hb_trace_log("BGSTART", hb_background(&m), 0);
}

void hb_raw_frame(const hb_spoint_t *p)
{
#ifdef HB_JACK_AWAY
    if (hb_shared->foreground == 0x19e6e9f3u) {
        jack_away();
        return;
    }
#endif
    m.op = HB_BG_STATUS;
#ifdef HB_HOME_GUEST
    if (p->down && !down && p->y < 100) leave_on_up = 1;
    if (!p->down && down && leave_on_up) {
        leave_on_up = 0;
        int first = hb_app_request_home();
        hb_trace_log("HOMEREQ", first, hb_app_request_home());
    }
    if (!leave_on_up)
#endif
    if (p->down && !down)
        m.op = p->y > 320 ? HB_BG_CLOSE : m.state.playing ? HB_BG_PAUSE : HB_BG_PLAY;
    down = p->down;
    int fresh = hb_background(&m);
#ifdef HB_JACK_GUEST
    if (fresh) jack_test(&m.state);
#endif
#ifdef HB_NOW_PLAYING_GUEST
    if (fresh && m.op == HB_BG_CLOSE) observe_music(4, &m.state);
    else if (fresh && m.op == HB_BG_PAUSE) observe_music(2, &m.state);
    else if (fresh && m.state.playing && last_second != m.state.pos_ms / 1000 &&
             m.state.pos_ms >= 1000) observe_music(1, &m.state);
#endif
    if (fresh && m.owner == hb_shared->foreground &&
        (m.op == HB_BG_PAUSE || (m.state.playing && last_second != m.state.pos_ms / 1000 &&
         (m.state.pos_ms / 1000) % 5 == 1))) {
        resume.op = HB_RESUME_SAVE;
        resume.duration_ms = m.state.duration_ms;
        resume.ms = m.state.pos_ms;
        if (hb_resume(&resume)) hb_trace_log("SAVED", resume.ms, resume.seq);
    }
    if (fresh && last_second != m.state.pos_ms / 1000) {
        last_second = m.state.pos_ms / 1000;
        if (m.state.playing && last_second == 1) {
            hb_position_t mark = {.op = HB_POSITION_SAVE, .track = m.track, .ms = m.state.pos_ms};
            if (hb_position(&mark)) hb_trace_log("POSSAVE", mark.ms, mark.seq);
        }
        hb_trace_log("BGPOS", m.state.pos_ms, m.state.playing);
    }
    hb_raw_fill(0x132737);
    hb_raw_disc(120, 172, 46, m.state.playing ? 0x47dcaf : 0x778899);
    hb_raw_fill_rect(90, 342, 60, 42, 0xc44349);
    if (m.state.duration_ms)
        hb_raw_fill_rect(0, 278, (int)((int64_t)m.state.pos_ms*240/m.state.duration_ms), 6, 0x47dcaf);
}
