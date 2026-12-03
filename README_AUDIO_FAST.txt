FRAKTALFAKTUR AUDIO FAST 246

This version keeps the same opt-in default-playback loopback, three bass
bands and selectable fractal slider as AUDIO 246. It prepares the Hann window
and FFT stage constants once per audio worker, processes captured samples in
blocks, and calculates dB magnitudes only for the required 0-250 Hz bins.
If no new samples arrive, the last valid spectrum is reused; attack, release
and smoothing still advance according to actual elapsed time. Signal resets,
device reconnect and sample-rate changes invalidate the spectrum.

The worker nominally polls every 15 ms; the audio interface checks every
25 ms. Live, uncached audio-driven render requests have a minimum 60 ms
interval and still wait for the current render and user interaction. Actual
timings depend on Windows scheduling, the capture device and rendering cost.
The fixed 4096-sample analysis window remains unchanged; its span is about
85 ms at 48 kHz and about 93 ms at 44.1 kHz. It is not a latency guarantee.

Pre-rendered audio playback shares completed immutable frame pixels with the
display instead of copying a full image on every selection. State/revision
checks and scene invalidation still apply. The 256 MiB limit covers cached
pixel buffers; after a cache clear, the current displayed frame can stay alive.

Native Windows build and live WASAPI, device/UI and GPU performance have not
been measured in the preparation environment. run.cmd performs native builds
and self-tests. The optional run_audio_benchmark.cmd measures a standalone
CPU DSP kernel only; it does not measure capture or end-to-end image latency.
Example: run_audio_benchmark.cmd --iterations 2000 --sample-rate 48000
