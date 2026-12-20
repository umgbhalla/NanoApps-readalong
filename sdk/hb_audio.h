/*
 * hb_audio.h — NanoApps on-device audio engine (public API).
 *
 * Decodes the package's CBR MP3 segment stream (tools/hb_audio_pack.py:
 * 22050 Hz mono, 576 samples/frame, 1280 frames/segment, 4 preroll frames)
 * with minimp3 in-app and plays the PCM through the RetailOS SFX voice
 * engine using hba_output.c's chained LPCM descriptors.
 *
 * Position is authoritative: start frame + frames of blocks the OS has
 * finished + in-block progress read from the voice's remaining-sample
 * counter (voice+0x50). No wall-clock playhead is used anywhere.
 *
 * State model:
 *   - "playing": audio output is active.
 *   - "paused": held at pos_ms (after hb_audio_pause() or hb_audio_stop(),
 *               and right after open before the first start). pos_ms is frozen.
 *   - "ended":  the source drained (all produced blocks finished playing).
 *               pos_ms is the last consumed frame in ms (normally duration_ms;
 *               less if a segment was missing/truncated).
 */
#ifndef HB_AUDIO_H
#define HB_AUDIO_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int present;                 /* 1 if stream block parsed */
    char format[24];             /* "mp3-cbr-segments" */
    char codec[8];               /* "mp3" */
    int32_t sample_rate;         /* 22050 */
    int32_t channels;            /* source channels, normally one */
    int32_t bitrate_kbps;
    int32_t frame_samples;       /* 576 */
    int32_t frames_per_segment;
    int32_t preroll_frames;
    int32_t total_frames;
    int32_t segment_count;
    char dir[48];                /* "audio/seg" */
    char pattern[24];            /* "s%04d.mp3" */
    int32_t duration_ms;
} hb_audio_mp3_t;

typedef struct {
    int audio_ok;                /* opened successfully */
    int playing;                 /* audio output is active (not paused/ended) */
    int paused;                  /* paused/held at pos_ms */
    int ended;                   /* reached total_frames */
    int32_t pos_ms;              /* authoritative position from real audio consumption */
    int32_t duration_ms;
} hb_audio_state_t;


/* Signed interleaved source frames. The player copies the queue and borrows
 * sample memory until close. All entries share a rate and channel count. */
#define HB_AUDIO_QUEUE_MAX 32
typedef struct {
    const int16_t *samples;
    uint32_t frames;
} hb_audio_pcm_t;

/* One player per surface. Open replaces any previous stream and holds at 0.
 * MP3 entries are consecutive segments named by info->pattern under root/dir.
 * PCM entries form one seekable timeline. Return 1 for success. */
int hb_audio_open(const char *root, const hb_audio_mp3_t *info);
int hb_audio_open_pcm(const hb_audio_pcm_t *queue, unsigned count,
                      unsigned rate, unsigned channels);
int hb_audio_play(void);  /* resume at the exact held frame, replay if ended */
int hb_audio_start_at(int32_t ms);
int hb_audio_seek(int32_t ms); /* preserves playing/held state */
int hb_audio_pause(void);
void hb_audio_stop(void); /* release DAC, keep position */
void hb_audio_close(void);
/* Call once per UI frame to drain diagnostics and pump if spawn failed.
 * get_state returns 0 with the last snapshot when the worker owns the gate. */
void hb_audio_frame(void);
int hb_audio_pause_on_unplug(int enable); /* opt-in per open, zero if unavailable */
int hb_audio_get_state(hb_audio_state_t *out);

#ifdef __cplusplus
}
#endif
#endif
