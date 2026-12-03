#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "audio_bridge.h"
#include "audio_capture.h"
#include "dsp.h"
#include "bass.h"

/* UI reads only synchronized snapshots; COM and DSP stay on the worker. */
static SRWLOCK bridge_lock = SRWLOCK_INIT;
static HANDLE worker_thread;
static HANDLE stop_event;
static volatile LONG retry_requested;
static AudioBridgeSnapshot shared_snapshot;
static float shared_weights[3] = {1.0f, 1.0f, 1.0f};
static float shared_gain = 4.0f, shared_attack = .05f, shared_release = .4f;
static float shared_cutoff1_hz = 60.0f, shared_cutoff2_hz = 120.0f;
static float shared_smoothing_s = .12f;

typedef struct PacketContext {
    DspState *dsp;
    size_t samples;
} PacketContext;

static void push_block(const float *samples, size_t count, void *context)
{
    PacketContext *packets = (PacketContext *)context;
    dsp_push(packets->dsp, samples, count);
    packets->samples += count;
}

static DWORD WINAPI audio_worker(LPVOID unused)
{
    AudioCapture capture;
    DspState dsp;
    BassState bass;
    AudioBridgeSnapshot snapshot;
    float spectrum[DSP_BINS], weights[3], gain, attack, release, cutoff1_hz, cutoff2_hz;
    float smoothing_s, smoothed_output = 0.0f;
    char error[256] = "Starting audio capture...";
    ULONGLONG last_tick = GetTickCount64(), last_samples = 0;
    ULONGLONG last_open = 0;
    int active = 0, spectrum_valid = 0;
    unsigned spectrum_rate = 0;
    (void)unused;
    memset(&capture, 0, sizeof(capture));
    memset(&snapshot, 0, sizeof(snapshot));
    dsp_init(&dsp);
    bass_init(&bass);
    /* Short polling improves signal response. Empty polls reuse the last FFT;
       the filters still advance using actual elapsed wall time. */
    while (WaitForSingleObject(stop_event, 15) == WAIT_TIMEOUT) {
        ULONGLONG now = GetTickCount64();
        int retry = InterlockedExchange(&retry_requested, 0) != 0;
        float dt = (float)(now - last_tick) / 1000.0f;
        last_tick = now;
        if (retry && active) {
            audio_capture_close(&capture);
            active = 0;
            dsp_reset_signal(&dsp);
            spectrum_valid = 0;
            last_samples = 0;
        }
        if (!active && (last_open == 0 || retry || now - last_open >= 3000)) {
            last_open = now;
            if (audio_capture_open(&capture, error, sizeof(error)) == 0) {
                active = 1;
                spectrum_valid = 0;
                snprintf(error, sizeof(error), "Audio active: %u Hz, %u channel(s); first channel",
                         capture.sample_rate, capture.channels);
            }
        }
        if (active) {
            PacketContext packets;
            packets.dsp = &dsp;
            packets.samples = 0;
            if (audio_capture_poll_blocks(&capture, push_block, &packets, error, sizeof(error)) != 0) {
                audio_capture_close(&capture);
                active = 0;
                dsp_reset_signal(&dsp);
                spectrum_valid = 0;
                last_samples = 0;
            } else {
                snprintf(error, sizeof(error), "Audio active: %u Hz, %u channel(s); first channel",
                         capture.sample_rate, capture.channels);
                if (packets.samples) { last_samples = now; spectrum_valid = 0; }
                else if (last_samples && now - last_samples > 500) {
                    dsp_reset_signal(&dsp);
                    spectrum_valid = 0;
                    last_samples = 0;
                }
            }
        }
        {
            const unsigned rate = active ? capture.sample_rate : 48000;
            if (!spectrum_valid || spectrum_rate != rate) {
                dsp_spectrum_db_up_to(&dsp, spectrum, rate, 250);
                spectrum_rate = rate;
                spectrum_valid = 1;
            }
        }
        AcquireSRWLockShared(&bridge_lock);
        memcpy(weights, shared_weights, sizeof(weights));
        gain = shared_gain; attack = shared_attack; release = shared_release;
        cutoff1_hz = shared_cutoff1_hz; cutoff2_hz = shared_cutoff2_hz;
        smoothing_s = shared_smoothing_s;
        ReleaseSRWLockShared(&bridge_lock);
        bass_update(&bass, spectrum, active ? capture.sample_rate : 48000,
                    weights, gain, attack, release, dt, cutoff1_hz, cutoff2_hz);
        smoothed_output = bass_smooth_output(smoothed_output, bass.output, smoothing_s, dt);
        snapshot.band[0] = bass.band[0];
        snapshot.band[1] = bass.band[1];
        snapshot.band[2] = bass.band[2];
        snapshot.target = bass.target;
        snapshot.output = smoothed_output;
        snapshot.cutoff1_hz = cutoff1_hz;
        snapshot.cutoff2_hz = cutoff2_hz;
        snapshot.sample_rate = active ? capture.sample_rate : 0;
        snapshot.channels = active ? capture.channels : 0;
        snapshot.active = active;
        snprintf(snapshot.status, sizeof(snapshot.status), "%s", error);
        AcquireSRWLockExclusive(&bridge_lock);
        shared_snapshot = snapshot;
        ReleaseSRWLockExclusive(&bridge_lock);
    }
    if (active) audio_capture_close(&capture);
    return 0;
}

/* Only the application/UI thread calls lifecycle functions. Keep the event
   alive as long as the worker can use it, including after a timed-out stop. */
static int reap_finished_worker(void)
{
    if (!worker_thread) return 1;
    if (WaitForSingleObject(worker_thread, 0) != WAIT_OBJECT_0) return 0;
    CloseHandle(worker_thread);
    CloseHandle(stop_event);
    worker_thread = NULL;
    stop_event = NULL;
    return 1;
}

int audio_bridge_start(void)
{
    if (worker_thread && !reap_finished_worker()) {
        const DWORD event_status = WaitForSingleObject(stop_event, 0);
        if (event_status == WAIT_TIMEOUT) return 1;
        AcquireSRWLockExclusive(&bridge_lock);
        shared_snapshot.active = 0;
        snprintf(shared_snapshot.status, sizeof(shared_snapshot.status),
                 "Audio is still stopping; retry shortly.");
        ReleaseSRWLockExclusive(&bridge_lock);
        return 0;
    }
    stop_event = CreateEventA(NULL, TRUE, FALSE, NULL);
    if (!stop_event) return 0;
    AcquireSRWLockExclusive(&bridge_lock);
    memset(&shared_snapshot, 0, sizeof(shared_snapshot));
    snprintf(shared_snapshot.status, sizeof(shared_snapshot.status), "Starting audio capture...");
    ReleaseSRWLockExclusive(&bridge_lock);
    InterlockedExchange(&retry_requested, 0);
    worker_thread = CreateThread(NULL, 0, audio_worker, NULL, 0, NULL);
    if (!worker_thread) {
        CloseHandle(stop_event);
        stop_event = NULL;
        return 0;
    }
    return 1;
}

void audio_bridge_stop(void)
{
    if (!worker_thread) return;
    SetEvent(stop_event);
    if (WaitForSingleObject(worker_thread, 250) == WAIT_OBJECT_0) {
        (void)reap_finished_worker();
        AcquireSRWLockExclusive(&bridge_lock);
        shared_snapshot.active = 0;
        snprintf(shared_snapshot.status, sizeof(shared_snapshot.status), "Audio stopped.");
        ReleaseSRWLockExclusive(&bridge_lock);
    } else {
        AcquireSRWLockExclusive(&bridge_lock);
        shared_snapshot.active = 0;
        snprintf(shared_snapshot.status, sizeof(shared_snapshot.status),
                 "Audio is still stopping; retry shortly.");
        ReleaseSRWLockExclusive(&bridge_lock);
    }
}

void audio_bridge_retry(void)
{
    InterlockedExchange(&retry_requested, 1);
}

void audio_bridge_set_config(const float weights[3], float gain,
                             float attack_s, float release_s,
                             float cutoff1_hz, float cutoff2_hz,
                             float smoothing_s)
{
    int i;
    if (!weights) return;
    bass_normalize_cutoffs(&cutoff1_hz, &cutoff2_hz);
    AcquireSRWLockExclusive(&bridge_lock);
    for (i = 0; i < 3; ++i)
        shared_weights[i] = isfinite(weights[i]) && weights[i] >= 0.0f ? weights[i] : 0.0f;
    shared_gain = isfinite(gain) && gain >= 0.0f ? gain : 0.0f;
    shared_attack = isfinite(attack_s) && attack_s >= 0.0f ? attack_s : 0.0f;
    shared_release = isfinite(release_s) && release_s >= 0.0f ? release_s : 0.0f;
    shared_cutoff1_hz = cutoff1_hz;
    shared_cutoff2_hz = cutoff2_hz;
    shared_smoothing_s = isfinite(smoothing_s) && smoothing_s >= 0.0f ? smoothing_s : 0.0f;
    ReleaseSRWLockExclusive(&bridge_lock);
}

void audio_bridge_snapshot(AudioBridgeSnapshot *out)
{
    if (!out) return;
    AcquireSRWLockShared(&bridge_lock);
    *out = shared_snapshot;
    ReleaseSRWLockShared(&bridge_lock);
    /* A worker blocked in an OS call can publish a final older snapshot after
       stop was signalled. Never report that snapshot as active while stopping. */
    if (worker_thread && stop_event && WaitForSingleObject(stop_event, 0) == WAIT_OBJECT_0) {
        out->active = 0;
        snprintf(out->status, sizeof(out->status), "Audio is still stopping; retry shortly.");
    }
}
