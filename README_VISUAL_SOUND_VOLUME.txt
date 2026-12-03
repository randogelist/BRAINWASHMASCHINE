FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_10

Volume slider: 0..100%, default 100%, visible in catalogue, QFT and all renderers.
Mouse drag / click on the bar and wheel increments (5%).
Affects both the Play Sample [F6] test note and visual change sonification.
Application-local stereo PCM gain, smoothed on the audio thread. 0%=silence.
Volume moves left of an open audio side panel to remain reachable.
Volume changes do not modify renderer parameters, prerender frames, playback,
cache identities, the existing WASAPI capture or system output volume.
All prior modes and controls are preserved. Native Windows compilation and
output-device verification are delegated to run.cmd/build.cmd.

See README_VISUAL_SOUND_FX.txt for four extra sound controls.
