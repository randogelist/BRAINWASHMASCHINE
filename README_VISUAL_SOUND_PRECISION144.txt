FRAKTALFAKTUR QFT v0.3.15 - FINE-LOCAL SOUND / PRECISION 144

Sound FX -> Detail (sixth page)

1. Subcell Focus: analyzes 144 three-by-three image-signature subcells
   (16 columns, 9 rows). More narrowly localized visual changes can
   excite their corresponding existing 24 audio voices without adding
   more oscillators or rendering new frames.
2. Flow Pitch: locally estimated signed image displacement modulates
   pitch, independently in each of the 24 voices. Optical-flow estimates
   use a regularized 2x2 luminance-gradient solve with confidence gating.
3. Sharp Attack: increases the fast onset component of a truly changing
   region, especially when its contours change. Not a static edge tone.
4. Flow Stereo: estimated horizontal image movement gently steers each
   24-cell audio voice in addition to its existing position-based pan.

The 48x27 frame signature, PCM device, renderer, GPU, time cursor,
prerender, QFT field math and CPU/GPU ownership remain unchanged.
The 144 analysis bins are not 144 oscillators: there remain 24 voices.

Default controls = 65%, 60%, 55%, 55%. Move all four Detail controls
back to zero to recover the v0.3.14 image-to-note mapping. Set Spatial
-> Stereo Split and Local 24 -> Cell Voices nonzero to activate the
fine-local engine. Existing sound volume, sample, output and other tabs
are unchanged. The acoustic output is local and experimental; it is
not a physical identification of QFT frequency or actual particle flow.

An unchanged frame has zero new excitation. Muting every visual input
channel gives silence. First presented frame is a silent baseline.
No rendering job is requested by slider adjustments.

Native run: run.cmd (Windows C++ build/test and cached receipt).
Native speaker, graphics, and driver behavior require external testing.
