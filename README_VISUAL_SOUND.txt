FRAKTALFAKTUR Visual Sonification v0.3.8

UI: Play sample [F6] is now a visible button beside Sound ON/OFF [F10].
It is present in catalogue and all renderer workspaces. The sample is
protected from frame-driven note replacement for 900 ms.

v0.3.7 prior notes:

Fixes the no-audio report for v0.3.6:
- Previously the sound toggle defaulted OFF and the first image was silent.
  Visual sound now starts ON in the native catalogue UI; it produces a short
  confirmation tone after opening the Windows stereo PCM output device.
- F10 remains an ON/OFF toggle. F6 triggers a 392 Hz test tone independently
  of frame changes, including when a renderer is stationary.
- RGB visual-delta capture increased to 48 x 27 samples. Activity begins at
  normalized RMS >0.0006 (previously >0.009), with perceptual power curve.
- Unchanged images still yield exact zero volume. Significant frame changes
  yield greater volume, pitch follows color/brightness, stereo follows the
  horizontal center of visual change. Audio does not affect render math.
- The first newly observed image establishes a baseline WITHOUT cancelling
  the test tone. Audio-device buffer/write failures are surfaced in the UI.
- QFT F8 prerender, Space playback, 120-second cursor, GPU/CPU dispatch,
  max-render toggle, cache memory budget and export behavior are unmodified.

Troubleshooting:
1. Run the application: the startup confirmation is audible if an output
   device is available and the application's audio is unmuted.
2. F6 plays the same test tone. F10 toggles audio.
3. If F6 is inaudible, check Windows Volume Mixer, selected playback device,
   and the application's mute state. The app displays an error if waveOut
   device opening or subsequent buffer submission fails.
4. If F6 is audible but playback remains quiet, verify the QFT frames are
   actually changing; a static image correctly produces silence.

Validation: portable analyzer unit tests and C++ syntax tests shipped; the
actual Windows compiler/device execution is delegated to build.cmd/run.cmd.
