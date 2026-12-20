/* Tap to pause/resume. Tap the bottom strip to seek. */
#include "hb_audio.h"
#include "hb_raw_surface.h"
#include "hb_sdk.h"

static int16_t tone[2][11025];
static int down, width, height;

void hb_raw_init(int w, int h)
{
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
    hb_audio_state_t a;
    hb_audio_frame();
    hb_audio_get_state(&a);
    if (touch->down && !down && a.audio_ok) {
        if (touch->y > height - 80) hb_audio_seek(touch->x * a.duration_ms / width);
        else if (a.playing) hb_audio_pause();
        else hb_audio_play();
    }
    down = touch->down;
    hb_raw_fill(0x10242a);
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
