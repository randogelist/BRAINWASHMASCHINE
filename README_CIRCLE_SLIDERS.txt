CURRENT RELEASE NOTE: NSE-B entries 247-256 support a separate GPU circular
cache. See README_GPU_PRERENDER.txt for its limits and configuration. The
128-frame/256-MiB descriptions below apply to the CPU cache.

FRAKTALFAKTUR -- CIRCULAR SLIDER MAPS

The existing selected-c circle remains available. On a supported candidate,
press U to open Audio, switch to the Circle page, press C RUN, and then
PREREND. It builds up to 128 phase frames within a 256 MiB pixel budget; once
ready, the nearest stored phase is displayed. UNLOCK clears the cache.

The Circle page also has MODE: SLIDER CIRCLE. It selects an automatic pair
of currently enabled continuous sliders; the actual X and Y names are shown.
Ctrl+Shift-click a slider to choose X, then another to choose Y. Close the
Audio overlay first if it covers the sliders. Discrete or disabled controls
cannot be selected. To enter the old physical selected-c mode again, click
the mode button back to MODE: SELECTED c.

The new mode runs a circle in normalized [0,1] x [0,1] slider coordinates.
It can look like an ellipse in the physical parameter units when slider
spans differ. C RUN begins exactly at the current pair; if the radius does
not fit, lower the Slider radius, or explicitly click CENTER to move both
sliders to the midpoints of their ranges. Exact corner points cannot belong
to a nonzero in-bounds circle without moving the center or point. Motion is
never silently clipped. Radius changes stop the slider circle; press C RUN
to re-anchor. Frequency and depth edits preserve its path.

Audio affects speed as in README_AUDIO_CIRCLE.txt. With the circle running,
press PREREND; phase samples use the same fixed slider mapping as live mode.
Audio playback selects the nearest stored phase. During construction HQ is
blocked; after construction HQ captures the currently displayed parameter
state. Scene, axis, range, plane and resize changes invalidate the cache.
Some controls can be visually inactive in particular maps or parameter
states. An optical axis such as hue or contrast changes presentation, not
fractal dynamics. Singularities and numerical cutoffs may appear.

CANDIDATE_CIRCLE_AUDIT contains 246 per-candidate rows in four batch reports.
These distinguish complex parameters, seeds or aliases, mixed controls,
optical-only choices and entries without two continuous axes. The automatic
pair is based on enabled continuous controls and is not a guarantee of the
strongest or even universally visible response.

The settings are session-only. Native Windows compilation, GUI/audio/GPU
operation and real pre-render execution are not verified here; run.cmd
builds and runs bundled self-tests on the target machine.
