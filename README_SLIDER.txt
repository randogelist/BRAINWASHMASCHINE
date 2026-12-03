FRAKTALFAKTUR -- SLIDER 246

Every candidate has one additional full-width Image exposure slider.
Range: 0.25 to 2.00. Default: 1.00 (unchanged image bytes).

Exposure is an image-display control: each final 8-bit color channel is
multiplied by the selected value and clipped to 0-255. It operates after
the fractal computation; it does not change the candidate's mathematics.
Black remains black and bright channels can saturate. It applies to the
interactive display, CPU and GPU paths, saved bitmaps and HQ exports.

Exposure is stored in saved views and retained when presets change. Earlier
view formats load with neutral exposure. The new view format stores exposure
and the prior family-specific view format; older runner versions may not be
able to open newly saved views. A slider change can trigger a new render.

All previous candidate controls and shortcuts remain available. See
README_CONTROLS.txt for the gauge and A-profile controls and keyboard actions.
The source archive contains C++ code; no Python is needed to build or run it.
