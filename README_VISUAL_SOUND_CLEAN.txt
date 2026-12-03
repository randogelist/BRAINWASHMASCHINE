FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_33
AUDIO_CLEAN_OUTPUT=ENABLED
SOURCE_BASE=v0.3.32
SCOPE=Audio output only; visual renderer, catalogue, QFT trajectories,
      GPU/CPU computation, slider mappings and audio presets unchanged.

Prevent unwanted clicks/stuttering from sharp digital audio effects and
saturated CPU/GPU rendering. All existing sound controls remain available.

AUDIO_SIGNAL_PATH:
Existing scene-delta notes -> 24 localized voices -> Effects -> Cuts
  -> 12 Hz stereo DC rejection -> 3-tap 1-sample-latency de-click FIR
  -> stereo 8 kHz Butterworth 2-pole LPF -> smooth high-level limiter
  -> 16-bit 48 kHz PCM -> WinMM waveOut.

CLEAN_LIMITER:
exact unity response below 70% normalized amplitude,
C1-continuous tanh knee above; final magnitude strictly below 0.98.

REAL_TIME:
6 x 20 ms prepared buffers (previously 4 x 20 ms);
priority=THREAD_PRIORITY_HIGHEST for the audio worker only;
idle polling=1 ms (previously 5 ms).
No locks, allocations, extra threads or frame copies added per PCM sample.
Audio latency can increase by up to 40 ms compared with the previous
four-buffer configuration. This trades latency for underrun resistance.

USER CONTROLS:
F10 toggles sound; F6 Play Sample; existing volume and all eight FX
pages retained. Clean output requires no additional controls.
Intentional extreme Bit Crush or Sample Hold remains audible as an effect,
but its out-of-band edges are reduced. Audio-device/driver noise not
originating in the renderer cannot be eliminated by this software.

VERIFICATION:
Portable C++ audio clean tests validate silence, stereo, fundamental
and harmonic preservation, suppression of ultrasonic edges, DC
rejection, smooth transitions, nonfinite handling and overload bounds.
Only the external Windows run.cmd can certify live device performance.
