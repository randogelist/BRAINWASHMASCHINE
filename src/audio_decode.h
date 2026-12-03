#ifndef FRAKTAL_AUDIO_DECODE_H
#define FRAKTAL_AUDIO_DECODE_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

/* Native Windows loopback mix samples are little endian. Float buffers may
   contain non-finite data; these map to zero, and all output is clipped to
   [-1,1]. No decoding touches other channels. */
enum AudioSampleKind {
    AUDIO_SAMPLE_FLOAT32 = 1, AUDIO_SAMPLE_PCM16,
    AUDIO_SAMPLE_PCM24, AUDIO_SAMPLE_PCM32
};
typedef void (*AudioBlockCallback)(const float *samples, size_t count, void *context);

static inline float audio_decode_first_channel(const unsigned char *p, int kind)
{
    float x = 0.0f;
    if (kind == AUDIO_SAMPLE_FLOAT32) {
        memcpy(&x, p, sizeof(x));
        if (!isfinite(x)) x = 0.0f;
    } else if (kind == AUDIO_SAMPLE_PCM16) {
        int16_t v; memcpy(&v, p, sizeof(v));
        x = (float)v / 32768.0f;
    } else if (kind == AUDIO_SAMPLE_PCM24) {
        int32_t v = (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16));
        if (v & 0x800000) v -= 0x1000000;
        x = (float)v / 8388608.0f;
    } else if (kind == AUDIO_SAMPLE_PCM32) {
        int32_t v; memcpy(&v, p, sizeof(v));
        x = (float)((double)v / 2147483648.0);
    }
    if (x > 1.0f) x = 1.0f;
    if (x < -1.0f) x = -1.0f;
    return x;
}

/* Output buffer lives until the callback returns. A silent packet permits
   null data; a nonsilent null packet contributes no samples, as before. */
static inline void audio_decode_blocks(const unsigned char *data, size_t frames,
                                       size_t stride, int kind, int silent,
                                       AudioBlockCallback callback, void *context)
{
    float block[256];
    size_t i = 0;
    if (!callback || (!silent && !data)) return;
    while (i < frames) {
        size_t count = frames - i, j;
        if (count > sizeof(block)/sizeof(block[0])) count = sizeof(block)/sizeof(block[0]);
        if (silent) memset(block, 0, count * sizeof(block[0]));
        else for (j = 0; j < count; ++j)
            block[j] = audio_decode_first_channel(data + (i+j)*stride, kind);
        callback(block, count, context);
        i += count;
    }
}
#endif
