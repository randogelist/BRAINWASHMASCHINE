FRAKTALFAKTUR QFT v0.3.14 — Microlocal 24-voice sonification

Sound FX -> Local 24 (fifth tab)
- Cell Voices: 0 = existing v0.3.13 output; 100% = 24 independent voices
  across 8 horizontal positions and 3 vertical bands (default 65%).
- Hotspot Bias: emphasizes highly active narrow image regions while
  suppressing diffuse low-energy cells (default 40%).
- Edge Spark: brief bright accents on rising changes of localized image
  contours. Motion is required; static edges have no sound (default 45%).
- Pitch Spread: differentiates local row/column voices by frequency
  while preserving existing master Pitch and Spatial Height Pitch (55%).

Existing Spatial -> Stereo Split must be nonzero for microlocal voices.
All-zero Local 24 restores the previous spatial engine without changing
visual results; unchanged images always have zero new excitation.
The source image signature remains 48x27, partitioned into 8x3 cells.
The new synthesizer follows only the 24 per-cell changes derived from
frames actually shown; image rendering, cached frames, and timestamps
are unchanged. Stereo PCM uses the existing native waveOut device.

Hardware test on Windows: run.cmd (cached native compiler + self-tests).
PORTABLE TESTS != WINDOWS SPEAKER VALIDATION.
