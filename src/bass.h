#ifndef AUDIO_BASS_H
#define AUDIO_BASS_H

#include "dsp.h"

/*
 * Bands are FFT-bin peaks in [20,c1), [c1,c2), [c2,250] Hz.
 * Defaults are c1=60 and c2=120. Cuts stay between the endpoints,
 * with at least 1 Hz between neighbouring cutoffs.
 * band[] contains gain-adjusted linear peak amplitudes clamped to [0,1];
 * target is their normalized nonnegative weighted mean, or zero if all
 * weights are zero. output follows target with one-pole attack/release.
 * These are control signals, not calibrated measures of bass loudness.
 */
typedef struct BassState {
    float band[3];
    float target;
    float output;
} BassState;

void bass_init(BassState *state);
/* Normalize non-finite/out-of-range cuts and enforce strict ordering. */
void bass_normalize_cutoffs(float *cutoff1_hz, float *cutoff2_hz);
void bass_update(BassState *state, const float db[DSP_BINS], unsigned sample_rate,
                 const float weights[3], float gain, float attack_s,
                 float release_s, float dt_s, float cutoff1_hz, float cutoff2_hz);

/* A separate symmetric output smoother after the attack/release envelope.
 * tau_s is a time constant in seconds; zero bypasses it. */
float bass_smooth_output(float previous, float input, float tau_s, float dt_s);

#endif
