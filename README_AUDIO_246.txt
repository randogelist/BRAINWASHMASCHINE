FRAKTALFAKTUR AUDIO 246 -- NATIVE WINDOWS

The audio-reactive controls adapt the earlier AUDIO_RIGHT_v8 project to the
246-candidate renderer. Audio capture is OFF until START is pressed. It reads
the first channel of the default shared-mode playback mix using WASAPI loopback;
it does not change the playback route or capture a microphone.

1. Select a candidate and open it. Click Audio or press U for the audio panel.
2. Shift-click any enabled fractal slider to choose it as the audio target.
   Close the overlay first if it covers the slider. Shift-click the same slider
   again, or use CLEAR, to remove the target.
3. Open Audio and press START. Play audio on the default Windows playback
   device. STOP disables capture; RETRY requests a device reconnect.
4. The three frequency controls weight the peak amplitudes in bass bands
   20 Hz to Cut 1, Cut 1 to Cut 2, and Cut 2 to 250 Hz. The default splits
   are 60 and 120 Hz. Gain, attack, release and smoothing adjust the response;
   Map min and Map max restrict the targeted slider's own range.

The FFT uses a Hann window and finite frequency bins. Narrow bands can have
no bins. The band values are signal-derived controls, not isolated musical
instruments, separated applications, calibrated loudness or beat detection.
Exclusive/protected playback or sound sent to a different device may not be
visible. The current open endpoint is retried after capture errors; use RETRY
when the default playback device changes. Live rendering speed depends on the
selected candidate and machine.

For smoother repeated animation, select the target and map range, then press
PREREND. The runner builds full-size frames over that range; UNLOCK cancels
or clears them. Audio playback uses the nearest completed cached frame after
the build completes. The cache holds at most 128 frames with a 256 MiB pixel
budget; other rendering memory is additional. The display shares cached frame
pixels; one displayed frame may remain allocated after the cache is cleared.
Frames are invalidated by scene, parameter, camera, size, target or map-range
changes; a CPU/GPU backend change cancels a build. HQ export is blocked while
building, then captures its own snapshot. Building can take substantial time.
The output-quality menu and prior 246 candidates remain available.

Native build: run.cmd discovers an installed MSYS2 UCRT64 or MinGW-w64 x64
compiler, compiles the audio C sources, links the C++ renderer, and runs its
bundled mathematical/audio and GPU tests before launch. No Python runtime is
required. A pending audio worker can remain briefly while a blocked Windows
audio operation returns; restart is refused until the worker has stopped.

Portable DSP and cache tests are included; Windows build, live loopback,
device recovery, GUI interaction and GPU behavior require target-machine
validation. Audio modulation is a visualization control, not physical NSE.
