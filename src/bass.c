#include "bass.h"
#include <math.h>
#include <string.h>

void bass_init(BassState *state)
{
    memset(state, 0, sizeof(*state));
}

float bass_smooth_output(float previous, float input, float tau_s, float dt_s)
{
    double result;
    if (!isfinite(input)) input = 0.0f;
    if (input < 0.0f) input = 0.0f;
    if (input > 1.0f) input = 1.0f;
    if (!isfinite(previous)) previous = input;
    if (previous < 0.0f) previous = 0.0f;
    if (previous > 1.0f) previous = 1.0f;
    if (!isfinite(tau_s) || tau_s <= 0.0f) return input;
    if (!isfinite(dt_s) || dt_s <= 0.0f) return previous;
    result = previous + (-expm1(-(double)dt_s / tau_s)) * (input - previous);
    return (float)result;
}

void bass_normalize_cutoffs(float *cutoff1_hz, float *cutoff2_hz)
{
    float a = *cutoff1_hz, b = *cutoff2_hz;
    if (!isfinite(a)) a = 60.0f;
    if (!isfinite(b)) b = 120.0f;
    if (a < 21.0f) a = 21.0f;
    if (a > 248.0f) a = 248.0f;
    if (b < 22.0f) b = 22.0f;
    if (b > 249.0f) b = 249.0f;
    if (b < a + 1.0f) b = a + 1.0f;
    *cutoff1_hz = a;
    *cutoff2_hz = b;
}

void bass_update(BassState *state, const float db[DSP_BINS], unsigned sample_rate,
                 const float weights[3], float gain, float attack_s,
                 float release_s, float dt_s, float cutoff1_hz, float cutoff2_hz)
{
    float low[3], high[3];
    double sum = 0.0, weight_sum = 0.0;
    int band;

    bass_normalize_cutoffs(&cutoff1_hz, &cutoff2_hz);
    low[0] = 20.0f; low[1] = cutoff1_hz; low[2] = cutoff2_hz;
    high[0] = cutoff1_hz; high[1] = cutoff2_hz; high[2] = 250.0f;
    if (!isfinite(gain) || gain < 0.0f) gain = 0.0f;
    for (band = 0; band < 3; ++band) {
        float peak = DSP_DB_FLOOR;
        double amplitude;
        size_t bin;
        float weight = weights[band];
        for (bin = 1; sample_rate != 0 && bin < DSP_BINS; ++bin) {
            double hz = (double)bin * sample_rate / DSP_FFT_SIZE;
            if (band == 2 ? hz > high[band] : hz >= high[band]) break;
            if (hz >= low[band] && isfinite(db[bin]) && db[bin] > peak)
                peak = db[bin];
        }
        /* DSP_DB_FLOOR denotes silence, not a real -120 dBFS signal. */
        amplitude = peak <= DSP_DB_FLOOR ? 0.0 : pow(10.0, (double)peak / 20.0) * gain;
        if (!isfinite(amplitude) || amplitude > 1.0) amplitude = 1.0;
        if (amplitude < 0.0) amplitude = 0.0;
        state->band[band] = (float)amplitude;
        if (!isfinite(weight) || weight < 0.0f) weight = 0.0f;
        weight_sum += weight;
        sum += (double)weight * amplitude;
    }
    state->target = weight_sum > 0.0 ? (float)(sum / weight_sum) : 0.0f;
    if (!isfinite(dt_s) || dt_s < 0.0f) dt_s = 0.0f;
    {
        float tau = state->target > state->output ? attack_s : release_s;
        if (!isfinite(tau) || tau <= 0.0f) {
            state->output = state->target;
        } else if (dt_s > 0.0f) {
            double alpha = 1.0 - exp(-(double)dt_s / tau);
            state->output += (float)(alpha * (state->target - state->output));
        }
    }
    if (state->output < 0.0f) state->output = 0.0f;
    if (state->output > 1.0f) state->output = 1.0f;
}
