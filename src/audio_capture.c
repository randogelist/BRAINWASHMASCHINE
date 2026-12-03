#define COBJMACROS
#include "audio_capture.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

/* Standard audio subtype GUIDs. Avoid requiring a KS-specific import library. */
static const GUID subtype_pcm =
    {0x00000001, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
static const GUID subtype_float =
    {0x00000003, 0x0000, 0x0010, {0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71}};
/* Explicit SDK identifiers avoid depending on optional GUID libraries. */
static const GUID audio_clsid_device_enumerator =
    {0xbcde0395,0xe52f,0x467c,{0x8e,0x3d,0xc4,0x57,0x92,0x91,0x69,0x2e}};
static const GUID audio_iid_device_enumerator =
    {0xa95664d2,0x9614,0x4f35,{0xa7,0x46,0xde,0x8d,0xb6,0x36,0x17,0xe6}};
static const GUID audio_iid_client =
    {0x1cb9ad4c,0xdbfa,0x4c32,{0xb1,0x78,0xc2,0xf5,0x68,0xa7,0x03,0xb2}};
static const GUID audio_iid_capture_client =
    {0xc8adbd64,0xe71e,0x48a0,{0xa4,0xde,0x18,0x5c,0x39,0x5c,0xd3,0x17}};

static int fail(char *error, size_t size, const char *operation, HRESULT hr)
{
    if (error && size) {
        if (hr == S_OK) snprintf(error, size, "%s", operation);
        else snprintf(error, size, "%s (HRESULT 0x%08lX)", operation, (unsigned long)hr);
        error[size - 1] = '\0';
    }
    return -1;
}

void audio_capture_close(AudioCapture *a)
{
    if (!a) return;
    if (a->client && a->started) IAudioClient_Stop(a->client);
    if (a->capture) IAudioCaptureClient_Release(a->capture);
    if (a->client) IAudioClient_Release(a->client);
    if (a->format) CoTaskMemFree(a->format);
    if (a->device) IMMDevice_Release(a->device);
    if (a->enumerator) IMMDeviceEnumerator_Release(a->enumerator);
    if (a->com_owned) CoUninitialize();
    memset(a, 0, sizeof(*a));
}

int audio_capture_open(AudioCapture *a, char *error, size_t error_size)
{
    HRESULT hr;
    WORD tag, bits;
    if (!a) return fail(error, error_size, "Missing capture state", S_OK);
    memset(a, 0, sizeof(*a));
    if (error && error_size) error[0] = '\0';

    hr = CoInitializeEx(NULL, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr)) a->com_owned = 1;
    else if (hr != RPC_E_CHANGED_MODE) return fail(error, error_size, "COM initialization failed", hr);
    /* RPC_E_CHANGED_MODE means the caller already initialized a different
       apartment; using that existing apartment is valid on this same thread. */
    hr = CoCreateInstance(&audio_clsid_device_enumerator, NULL, CLSCTX_ALL,
                          &audio_iid_device_enumerator, (void **)&a->enumerator);
    if (FAILED(hr)) { fail(error, error_size, "Audio device enumeration failed", hr); goto bad; }
    hr = IMMDeviceEnumerator_GetDefaultAudioEndpoint(a->enumerator, eRender, eConsole, &a->device);
    if (FAILED(hr)) { fail(error, error_size, "No default playback device", hr); goto bad; }
    hr = IMMDevice_Activate(a->device, &audio_iid_client, CLSCTX_ALL, NULL, (void **)&a->client);
    if (FAILED(hr)) { fail(error, error_size, "Opening playback endpoint failed", hr); goto bad; }
    hr = IAudioClient_GetMixFormat(a->client, &a->format);
    if (FAILED(hr)) { fail(error, error_size, "Reading audio mix format failed", hr); goto bad; }

    tag = a->format->wFormatTag;
    bits = a->format->wBitsPerSample;
    if (tag == WAVE_FORMAT_EXTENSIBLE) {
        WAVEFORMATEXTENSIBLE *ext;
        if (a->format->cbSize < 22) {
            fail(error, error_size, "Invalid extended audio format", S_OK); goto bad;
        }
        ext = (WAVEFORMATEXTENSIBLE *)a->format;
        if (IsEqualGUID(&ext->SubFormat, &subtype_pcm)) tag = WAVE_FORMAT_PCM;
        else if (IsEqualGUID(&ext->SubFormat, &subtype_float)) tag = WAVE_FORMAT_IEEE_FLOAT;
        else { fail(error, error_size, "Unsupported audio subtype", S_OK); goto bad; }
    }
    if (tag == WAVE_FORMAT_IEEE_FLOAT && bits == 32) a->sample_kind = AUDIO_SAMPLE_FLOAT32;
    else if (tag == WAVE_FORMAT_PCM && bits == 16) a->sample_kind = AUDIO_SAMPLE_PCM16;
    else if (tag == WAVE_FORMAT_PCM && bits == 24) a->sample_kind = AUDIO_SAMPLE_PCM24;
    else if (tag == WAVE_FORMAT_PCM && bits == 32) a->sample_kind = AUDIO_SAMPLE_PCM32;
    else { fail(error, error_size, "Unsupported mix format (need 32-bit float or 16/24/32-bit PCM)", S_OK); goto bad; }
    if (!a->format->nChannels || !a->format->nSamplesPerSec ||
        a->format->nBlockAlign < a->format->nChannels * (bits / 8)) {
        fail(error, error_size, "Invalid audio mix format", S_OK); goto bad;
    }
    a->sample_rate = a->format->nSamplesPerSec;
    a->channels = a->format->nChannels;
    /* Shared mode, timer-driven loopback: zero duration requests default buffer. */
    hr = IAudioClient_Initialize(a->client, AUDCLNT_SHAREMODE_SHARED,
                                 AUDCLNT_STREAMFLAGS_LOOPBACK, 0, 0, a->format, NULL);
    if (FAILED(hr)) { fail(error, error_size, "Starting loopback capture failed", hr); goto bad; }
    hr = IAudioClient_GetService(a->client, &audio_iid_capture_client, (void **)&a->capture);
    if (FAILED(hr)) { fail(error, error_size, "Opening loopback capture service failed", hr); goto bad; }
    hr = IAudioClient_Start(a->client);
    if (FAILED(hr)) { fail(error, error_size, "Starting audio capture failed", hr); goto bad; }
    a->started = 1;
    return 0;
bad:
    audio_capture_close(a);
    return -1;
}

typedef struct LegacyCallback {
    AudioSampleCallback callback;
    void *context;
} LegacyCallback;
static void emit_legacy_block(const float *samples, size_t count, void *context)
{
    LegacyCallback *legacy = (LegacyCallback *)context;
    size_t i;
    for (i = 0; i < count; ++i) legacy->callback(samples[i], legacy->context);
}

static int audio_capture_poll_impl(AudioCapture *a, AudioSampleCallback callback,
                                   AudioBlockCallback block_callback, void *context,
                                   char *error, size_t error_size)
{
    UINT32 pending = 0;
    HRESULT hr;
    if (!a || !a->capture || (!callback && !block_callback))
        return fail(error, error_size, "Capture is not ready", S_OK);
    if (error && error_size) error[0] = '\0';
    hr = IAudioCaptureClient_GetNextPacketSize(a->capture, &pending);
    if (FAILED(hr)) return fail(error, error_size, "Reading loopback packet size failed", hr);
    while (pending) {
        BYTE *data = NULL;
        UINT32 frames = 0;
        DWORD flags = 0;
        hr = IAudioCaptureClient_GetBuffer(a->capture, &data, &frames, &flags, NULL, NULL);
        if (FAILED(hr)) return fail(error, error_size, "Reading loopback audio failed", hr);
        if (flags & AUDCLNT_BUFFERFLAGS_DATA_DISCONTINUITY) a->discontinuities++;
        if (block_callback)
            audio_decode_blocks(data, frames, a->format->nBlockAlign, a->sample_kind,
                                (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0, block_callback, context);
        else {
            LegacyCallback legacy = { callback, context };
            audio_decode_blocks(data, frames, a->format->nBlockAlign, a->sample_kind,
                                (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0, emit_legacy_block, &legacy);
        }
        hr = IAudioCaptureClient_ReleaseBuffer(a->capture, frames);
        if (FAILED(hr)) return fail(error, error_size, "Releasing loopback packet failed", hr);
        hr = IAudioCaptureClient_GetNextPacketSize(a->capture, &pending);
        if (FAILED(hr)) return fail(error, error_size, "Reading loopback packet size failed", hr);
    }
    return 0;
}

int audio_capture_poll(AudioCapture *a, AudioSampleCallback callback, void *context,
                       char *error, size_t error_size)
{
    if (!callback) return fail(error, error_size, "Capture is not ready", S_OK);
    return audio_capture_poll_impl(a, callback, NULL, context, error, error_size);
}

int audio_capture_poll_blocks(AudioCapture *a, AudioBlockCallback callback, void *context,
                              char *error, size_t error_size)
{
    if (!callback) return fail(error, error_size, "Capture is not ready", S_OK);
    return audio_capture_poll_impl(a, NULL, callback, context, error, error_size);
}
