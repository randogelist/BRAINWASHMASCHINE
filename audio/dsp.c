#include "dsp.h"
#include <math.h>
#include <stdint.h>
#include <string.h>

#define DSP_PI 3.14159265358979323846264338327950288

void dsp_init(DspState *s) {
    size_t i, len, stage = 0;
    memset(s, 0, sizeof(*s));
    for (i = 0; i < DSP_FFT_SIZE; ++i) {
        double w = 0.5 - 0.5 * cos(2.0 * DSP_PI * (double)i / (DSP_FFT_SIZE - 1));
        s->window[i] = w;
        s->window_sum += w;
    }
    for (len = 2; len <= DSP_FFT_SIZE; len <<= 1, ++stage) {
        double angle = -2.0 * DSP_PI / (double)len;
        s->stage_real[stage] = cos(angle);
        s->stage_imag[stage] = sin(angle);
    }
}

void dsp_reset_signal(DspState *s) {
    memset(s->ring, 0, sizeof(s->ring));
    s->next = s->filled = 0;
}

void dsp_push(DspState *s, const float *samples, size_t count) {
    size_t i;
    for (i = 0; i < count; ++i) {
        s->ring[s->next] = samples[i];
        s->next = (s->next + 1u) % DSP_FFT_SIZE;
        if (s->filled < DSP_FFT_SIZE) ++s->filled;
    }
}

void dsp_waveform(const DspState *s, float out[DSP_FFT_SIZE]) {
    size_t i, padding = DSP_FFT_SIZE - s->filled;
    size_t start = (s->next + DSP_FFT_SIZE - s->filled) % DSP_FFT_SIZE;
    for (i = 0; i < padding; ++i) out[i] = 0.0f;
    for (i = 0; i < s->filled; ++i)
        out[padding + i] = s->ring[(start + i) % DSP_FFT_SIZE];
}

static void dsp_spectrum_db_limit(const DspState *s, float out[DSP_BINS], size_t max_bin) {
    double re[DSP_FFT_SIZE], im[DSP_FFT_SIZE];
    float wave[DSP_FFT_SIZE];
    size_t i, j, len, stage = 0;
    dsp_waveform(s, wave);
    for (i = 0; i < DSP_FFT_SIZE; ++i) {
        re[i] = (double)wave[i] * s->window[i];
        im[i] = 0.0;
    }
    /* Iterative in-place radix-2 Cooley-Tukey transform. */
    for (i = 1, j = 0; i < DSP_FFT_SIZE; ++i) {
        size_t bit = DSP_FFT_SIZE >> 1;
        while (j & bit) { j ^= bit; bit >>= 1; }
        j ^= bit;
        if (i < j) {
            double t = re[i]; re[i] = re[j]; re[j] = t;
            t = im[i]; im[i] = im[j]; im[j] = t;
        }
    }
    for (len = 2; len <= DSP_FFT_SIZE; len <<= 1, ++stage) {
        const double wlen_r = s->stage_real[stage], wlen_i = s->stage_imag[stage];
        size_t base;
        for (base = 0; base < DSP_FFT_SIZE; base += len) {
            double wr = 1.0, wi = 0.0;
            size_t k;
            for (k = 0; k < len / 2; ++k) {
                size_t a = base + k, b = a + len / 2;
                double vr = re[b] * wr - im[b] * wi;
                double vi = re[b] * wi + im[b] * wr;
                double next_wr;
                re[b] = re[a] - vr; im[b] = im[a] - vi;
                re[a] += vr; im[a] += vi;
                next_wr = wr * wlen_r - wi * wlen_i;
                wi = wr * wlen_i + wi * wlen_r;
                wr = next_wr;
            }
        }
    }
    if (max_bin >= DSP_BINS) max_bin = DSP_BINS - 1;
    for (i = 0; i <= max_bin; ++i) {
        double amplitude = sqrt(re[i] * re[i] + im[i] * im[i]) / s->window_sum;
        double db;
        if (i != 0 && i != DSP_FFT_SIZE / 2) amplitude *= 2.0;
        db = amplitude > 1e-6 ? 20.0 * log10(amplitude) : DSP_DB_FLOOR;
        out[i] = (float)db;
    }
    for (; i < DSP_BINS; ++i) out[i] = DSP_DB_FLOOR;
}

void dsp_spectrum_db(const DspState *s, float out[DSP_BINS]) {
    dsp_spectrum_db_limit(s, out, DSP_BINS - 1);
}

void dsp_spectrum_db_up_to(const DspState *s, float out[DSP_BINS],
                           unsigned sample_rate, unsigned max_hz) {
    if (sample_rate == 0) {
        size_t i;
        for (i = 0; i < DSP_BINS; ++i) out[i] = DSP_DB_FLOOR;
        return;
    }
    {
        const uint64_t calculated = (uint64_t)max_hz * DSP_FFT_SIZE / sample_rate;
        const size_t maximum = calculated >= DSP_BINS ? DSP_BINS - 1 : (size_t)calculated;
        dsp_spectrum_db_limit(s, out, maximum);
    }
}
