FRAKTALFAKTUR QFT v0.3.13 — Local Spatial Sonification

Open Sound FX > Spatial (fourth tab).
- Local Focus (0..100%): boost changes concentrated in a small visual cell.
  The global RMS remains a floor: uniform whole-image motion cannot become quieter.
- Stereo Split (0..100%): separate left/right local visual activity into
  independently synthesized stereo tones rather than panning one global note.
- Height Pitch (0..100%): higher active image cells yield higher local tones;
  lower cells yield lower tones (up to +/- one octave at the extremes).
- Local Hits (0..100%): emphasize sudden local bursts, suppress steady activity.

Modest defaults (30/50/40/35) enable spatial detail immediately.
Set all four to zero for identical v0.3.12 analysis and mono-to-stereo output.
Spatially unchanged frames stay silent. Sound OFF, sample button and volume
remain independent; the Play Sample control verifies the output path only.
The 8 x 3 motion grid is computed from the existing 48 x 27 image signature.
No new renderer passes, GPU readback, QFT state changes, prerender jobs,
cache fingerprints or timeline changes are introduced.

Validation: portable image analysis tests included in src/visual_sonification_tests.hpp.
Run run.cmd on Windows to execute cached native compilation, self tests and
hardware checks. Portable tests are not a substitute for the Windows speaker.
