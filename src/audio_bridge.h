#ifndef FRAKTAL_AUDIO_BRIDGE_H
#define FRAKTAL_AUDIO_BRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AudioBridgeSnapshot {
    float band[3];
    float target;
    float output;
    float cutoff1_hz, cutoff2_hz;
    unsigned sample_rate;
    unsigned channels;
    int active;
    char status[256];
} AudioBridgeSnapshot;

/* One instance; all public functions are called from the application UI thread.
   The worker owns COM and WASAPI objects and never modifies UI state.
   Stop signals the worker and waits up to 250 ms. If a driver call is still
   blocked, the worker retains its handles until it exits; start returns 0
   while that stop is pending, and start/stop reap handles after completion.
   At process exit the operating system reclaims any remaining handles. */
int audio_bridge_start(void);
void audio_bridge_stop(void);
void audio_bridge_retry(void);
void audio_bridge_set_config(const float weights[3], float gain,
                             float attack_s, float release_s,
                             float cutoff1_hz, float cutoff2_hz,
                             float smoothing_s);
void audio_bridge_snapshot(AudioBridgeSnapshot *out);

#ifdef __cplusplus
}
#endif
#endif
