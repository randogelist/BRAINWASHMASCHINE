#ifndef AUDIO_CAPTURE_H
#define AUDIO_CAPTURE_H

#include <stddef.h>
#include <windows.h>
#include <objbase.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <mmreg.h>
#include "audio_decode.h"

/* All functions must run on the same thread. Open a zero/uninitialized object
   once; close before opening it again. The callback sees channel 1 only. */
typedef struct AudioCapture {
    unsigned int sample_rate;
    unsigned int channels;
    unsigned int discontinuities;
    IMMDeviceEnumerator *enumerator;
    IMMDevice *device;
    IAudioClient *client;
    IAudioCaptureClient *capture;
    WAVEFORMATEX *format;
    int sample_kind;
    int started;
    int com_owned;
} AudioCapture;

typedef void (*AudioSampleCallback)(float sample, void *context);

/* Return 0 on success, -1 on failure; diagnostic goes into error if provided. */
int audio_capture_open(AudioCapture *a, char *error, size_t error_size);
int audio_capture_poll(AudioCapture *a, AudioSampleCallback callback, void *context,
                       char *error, size_t error_size);
/* Same format conversion and error semantics as audio_capture_poll; avoids a
   callback and ring-buffer call for every individual sample. */
int audio_capture_poll_blocks(AudioCapture *a, AudioBlockCallback callback, void *context,
                              char *error, size_t error_size);
void audio_capture_close(AudioCapture *a);

#endif
