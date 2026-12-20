/* Tap to pause/resume. Tap the bottom strip to seek. */
#include "hb_audio.h"
#include "hb_raw_surface.h"
#include "hb_sdk.h"
#include "hb_keys.h"
#include "hb_feedback.h"
#include "hb_key_edges.h"

static hb_edges_t edges;

static hb_feedback_t feedback;

static hb_keys_t keys;

static int16_t tone[2][11025];
static int down, width, height;

void hb_raw_init(int w, int h)
{
    hb_trace_log("HBCLAIM", hb_keys_claim(&keys), 0);
    width = w;
    height = h;
    hb_audio_pcm_t melody[12];
    for (int i = 0; i < 11025; ++i) {
        int phase = i * 220 % 11025;
        tone[0][i] = (phase < 5512 ? phase : 11025 - phase) - 2756;
        tone[1][i] = tone[0][i] / 2;
    }
    for (int i = 0; i < 12; ++i)
        melody[i] = (hb_audio_pcm_t){tone[i % 2], 11025};
    if (hb_audio_open_pcm(melody, 12, 22050, 1)) hb_audio_play();
}

void hb_raw_frame(const hb_spoint_t *touch)
{
    hb_edge_t raw[3];
    unsigned count = hb_key_edges(&edges, raw);
    for (unsigned i = 0; i < count; ++i)
        hb_trace_log("HBEDGE", raw[i].code, raw[i].seq);
    unsigned events = hb_feedback_poll(&feedback);
    if (events & HB_VOLUME_CHANGED) hb_trace_log("HBVOL", feedback.level, feedback.maximum);
    if (events & HB_PLAY_DOWN) hb_trace_log("HBDOWN", feedback.down_us, 0);
    if (events & HB_PLAY_UP) hb_trace_log("HBUP", feedback.up_us, 0);
    hb_audio_state_t a;
    hb_audio_frame();
    hb_audio_get_state(&a);
    hb_key_event_t e;
    if (hb_keys_poll(&keys, &e)) {
        hb_trace_log("HBKEY", e.code, e.seq);
        if (e.code == HB_KEY_SINGLE) {
            if (a.playing) hb_audio_pause();
            else hb_audio_play();
        } else if (e.code == HB_KEY_DOUBLE) hb_audio_seek(a.pos_ms + 1000);
        else if (e.code == HB_KEY_TRIPLE) hb_audio_seek(a.pos_ms - 1000);
        else if (e.code == HB_KEY_HOLD) hb_audio_stop();
    }
    if (touch->down && !down && a.audio_ok) {
        if (touch->y < 70) hb_trace_log("HBOPT", hb_feedback_custom_hud(touch->x > width/2), 0);
        else if (touch->y > height - 80) hb_audio_seek(touch->x * a.duration_ms / width);
        else if (a.playing) hb_audio_pause();
        else hb_audio_play();
    }
    down = touch->down;
    hb_raw_fill(0x10242a);
    if (feedback.valid && hb_time_uptime_us() - feedback.changed_us < 1400000u) {
        int filled = 132 * feedback.level / feedback.maximum;
        hb_raw_fill_rect(6, 62, 5, 132, 0x426068);
        hb_raw_fill_rect(6, 194-filled, 5, filled, 0x72ffdd);
    }
    if (feedback.down) hb_raw_disc(width/2, height/2, 52, 0xffffff);
    hb_raw_disc(width/2, height/2, 46, a.audio_ok ? 0x26bda2 : 0xcd4455);
    if (a.playing) {
        hb_raw_fill_rect(width/2 - 15, height/2 - 18, 10, 36, 0xffffff);
        hb_raw_fill_rect(width/2 + 5, height/2 - 18, 10, 36, 0xffffff);
    } else {
        for (int i = 0; i < 34; ++i)
            hb_raw_fill_rect(width/2 - 12 + i, height/2 - 17 + i/2, 1, 34-i, 0xffffff);
    }
    hb_raw_fill_rect(0, height-48, width, 6, 0x426068);
    if (a.duration_ms) hb_raw_fill_rect(0, height-48, width*a.pos_ms/a.duration_ms, 6, 0x72ffdd);
}
