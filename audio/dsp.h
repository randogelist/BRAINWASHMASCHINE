#ifndef AUDIO_DSP_H
#define AUDIO_DSP_H

#include <stddef.h>

/* Fixed 4096-sample Hann FFT; a bin covers sample_rate / 4096 Hz.
   All operations on one instance must be serialized by the caller. */
#define DSP_FFT_SIZE 4096
#define DSP_BINS (DSP_FFT_SIZE / 2 + 1)
#define DSP_DB_FLOOR (-120.0f)

typedef struct DspState {
    float ring[DSP_FFT_SIZE];
    size_t next;
    size_t filled;
    /* Per-instance immutable FFT plan. Initialized by dsp_init; avoiding
       global mutable tables permits independent audio threads. */
    double window[DSP_FFT_SIZE];
    double window_sum;
    double stage_real[12], stage_imag[12];
} DspState;

void dsp_init(DspState *s);
/* Clear old samples while keeping the precomputed plan. Must follow init. */
void dsp_reset_signal(DspState *s);
void dsp_push(DspState *s, const float *samples, size_t count);
/* Samples in time order; silence precedes the first full window. */
void dsp_waveform(const DspState *s, float out[DSP_FFT_SIZE]);
/* Peak-amplitude dBFS, Hann coherent-gain corrected, floor -120 dBFS.
   Spectrum reflects the supplied samples; bin k is k * sample_rate / 4096 Hz. */
void dsp_spectrum_db(const DspState *s, float out[DSP_BINS]);
/* Compute bins through max_hz, inclusive; all remaining bins are set to
   DSP_DB_FLOOR. A zero sample rate returns silence. */
void dsp_spectrum_db_up_to(const DspState *s, float out[DSP_BINS],
                           unsigned sample_rate, unsigned max_hz);

#endif
