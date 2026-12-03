#ifndef FRAKTAL_AUDIO_SIGNAL_TESTS_H
#define FRAKTAL_AUDIO_SIGNAL_TESTS_H
#ifdef __cplusplus
extern "C" {
#endif
/* Tests only the deterministic DSP; never opens an audio device. */
int audio_signal_self_test(void);
#ifdef __cplusplus
}
#endif
#endif
