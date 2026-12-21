#ifndef WORD_PCM_H
#define WORD_PCM_H
#include <stdint.h>

/* Samantha produces 16 kHz mono. The guest SFX model handles 22.05 kHz
 * stereo. Convert each request independently, never interpolate across it. */
#define SPEECH_RATE 22050u
static unsigned word_pcm(const int16_t *src, unsigned n, int16_t *dst, unsigned capacity)
{
    if (!n || n > 192000) return 0;
    unsigned frames = (n * 441u + 319u) / 320u;
    if (frames > capacity) return 0;
    for (unsigned i = 0; i < frames; ++i) {
        unsigned ix = i * 320u / 441u;
        int frac = (int)(i * 320u % 441u);
        int next = src[ix + (ix+1 < n)];
        dst[i] = (int16_t)((src[ix] * (441-frac) + next * frac) / 441);
    }
    return frames;
}
#endif
