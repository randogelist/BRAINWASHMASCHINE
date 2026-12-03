CURRENT RELEASE NOTE: NSE-B entries 247-256 support a separate GPU circular
cache. See README_GPU_PRERENDER.txt for its limits and configuration. The
128-frame/256-MiB descriptions below apply to the CPU cache.

FRAKTALFAKTUR AUDIO CIRCLE 246

This version adds an optional circular selected-c mode while retaining the
earlier audio-to-slider mode, all 246 catalogue entries, performance inputs
and the select-screen output-quality menu.

1. Select an RH candidate and open its Julia (starting-state) view with J.
   Selected-c Julia views of several extra Borel and A48 candidates are also
   supported. Unsupported candidates or planes display a status message.
2. Open Audio with U or the Audio button. Click the Audio/Circle page switch.
3. Press C RUN to start the circle. Press A START to start optional default-
   playback loopback. Audio capture is opt-in. With audio off or unavailable,
   the circle runs at the base frequency.
4. Adjust Circle radius, Base frequency in Hz, and Audio depth. Switch back to
   Audio to adjust bass-band weights, cutoffs, gain and smoothing. C STOP stops
   the circle. A subsequent C RUN starts a new circle at the current c.

The intended continuous path is c=center+radius*exp(i*phase), with
  frequency=base_hz * (1 + depth*(2*level-1)),   0<=level,depth<=1.
The level is the existing smoothed three-band bass control. Level 0.5 is
neutral; lower levels slow and higher levels accelerate. No audio input means
the neutral base rate. Changing speed or depth preserves center and phase.
On RUN, center is current c minus radius on the real axis: the first point is
exactly the current c. Changing radius explicitly reanchors at displayed c.
The phase uses elapsed monotonic time; intermediate renders may be skipped
when computation is busy. Dragging, slider input, help and HQ export pause the
phase clock. Each rendered image uses one fixed snapshot of c; this does not
modify the iterative map or prove a result about its dynamics.

Optional PREREND on the Circle page builds up to 128 evenly spaced phase
frames, using the existing 256 MiB cached-pixel budget. Phase stays continuous
but playback chooses the nearest discrete frame. The status displays discrete
cache. UNLOCK clears it. Radius, scene and viewport changes invalidate the
cache; speed and depth changes retain it. HQ saves the displayed sampled c.
The original scalar audio target and circle are mutually exclusive; selecting
an audio-controlled slider stops the circle. Gauge modes are excluded because
their stored c field encodes branch amplitudes, not a selected complex c.

Audio is the first channel of the default shared-mode playback mix; see
README_AUDIO_246.txt for capture details and limits. Circle controls are
session-only. Native Windows, GPU rendering, UI and live loopback still require
target-machine testing; run.cmd builds and runs bundled native self-tests.
