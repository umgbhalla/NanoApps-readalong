#include <assert.h>
#include <stdio.h>
#include "../../apps/speech_demo/word_pcm.h"

int main(void)
{
    int16_t src[] = {-32768, 32767, -123, 5000};
    int16_t out[6] = {0};
    assert(!word_pcm(src, 0, out, 6));
    assert(!word_pcm(src, 4, out, 5) && !out[0]);
    assert(word_pcm(src, 4, out, 6) == 6);
    assert(out[0] == -32768 && out[1] == (-32768*121+32767*320)/441);
    assert(out[4] == (5000*398-123*43)/441 && out[5] == 5000);
    assert(word_pcm(src+1, 1, out, 2) == 2 && out[0] == 32767 && out[1] == 32767);
    static int16_t full[64000], pcm[88200];
    full[63999] = 27;
    assert(word_pcm(full, 64000, pcm, 88200) == 88200 && pcm[88199] == 27);
    puts("PASS speech resampling, capacity, endpoint and exact rate");
}
