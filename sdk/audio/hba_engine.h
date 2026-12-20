#pragma once
#include "../hb_audio.h"

/* Open a stream for `root` (e.g. "/Data/ReadAlong/books/thinking-in-systems").
 * Validates the stream metadata, allocates the segment buffer from the OS heap
 * and checks that the first segment exists. Returns 1 on success. */
int  hba_engine_open(const char *root, const hb_audio_mp3_t *info);

/* Stop and silence audio, free buffers (deferred until OS voices release the
 * PCM blocks if a faded voice is still draining), close the stream. */
void hba_engine_close(void);

/* Seek the decoder to `ms` and PLAY (also resumes from paused/stopped/ended).
 * Returns 1 if playback started (or was already at the end -> ended), 0 on
 * error (missing segment, heap, ...), in which case audio is silent and the
 * position is held at the requested time. */
int  hba_engine_start_at(int32_t ms);

/* Capture the real current position, fade/silence audio, hold the position in
 * the paused state (the DAC-side voice chain stays alive on a silent block).
 * Returns 1. */
int  hba_engine_pause(void);

/* If playing: fade/silence and continue playing from `ms` (re-seeked decoder).
 * If paused/held/ended: just update the held position; returns 1.
 * Returns 0 if a playing seek failed (audio stopped, position held at `ms`). */
int  hba_engine_seek(int32_t ms);

/* Fade/silence audio, release the voice chain and go idle; position held. */
void hba_engine_stop(void);

/* Serialized by hba_worker. Pumps the output chain, decoder and end-of-stream. */
void hba_engine_tick(void);

/* Fill *out with the authoritative snapshot; safe to call every frame. */
void hba_engine_get_state(hb_audio_state_t *out);

/* Diagnostics (S3). Times are microseconds from hb_time_uptime_us(); never
 * used for position. Counters are since hba_engine_open() or the last
 * hba_engine_reset_perf(); underruns/starves are cumulative output-layer
 * counters (subtract underrun_base/starve_base for deltas). */
typedef struct {
    uint32_t underruns, starves;        /* voice chain ran dry / starve recoveries */
    uint32_t underrun_base, starve_base;/* values at the last reset */
    uint32_t catchup_slices;            /* extra render slices while lead was low */
    uint32_t ticks;                     /* playing ticks */
    uint32_t max_tick_us;               /* slowest hba_engine_tick while playing */
    uint32_t max_loop_us;               /* longest gap between playing ticks */
    uint32_t min_lead_ms;               /* lowest queued lead seen (0xffffffff = none) */
    uint32_t seg_sync_reads;            /* synchronous whole-segment reads */
    uint32_t seg_prefetched;            /* crossings/seeks served by a finished prefetch */
    uint32_t seg_prefetch_finished;     /* prefetch still reading at use: finished synchronously */
    uint32_t seg_prefetch_fail;         /* reader/validation failures (fell back) */
    uint32_t max_chunk_us;              /* slowest single prefetch OS call */
    uint32_t max_sync_read_us;          /* slowest synchronous whole-segment read */
    uint32_t perf_traces;               /* RAPERF entries emitted */
    int      prefetch_enabled;          /* 0: heap short, reader failing, or built without */
    int      prefetch_ready;            /* next segment already in memory */
} hb_audio_perf_t;

void hba_engine_get_perf(hb_audio_perf_t *out);
void hba_engine_reset_perf(void);

int hba_engine_open_pcm(const hb_audio_pcm_t *, unsigned, unsigned, unsigned);
int hba_engine_play(void);
