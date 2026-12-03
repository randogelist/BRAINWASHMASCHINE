FRAKTALFAKTUR QFT v0.3.16 — SOUND FX / EFFECTS

Sound FX -> Effects (seventh tab)

Ping Echo     0–100% : 240-ms stereo ping-pong echo, bounded feedback.
Wide Chorus   0–100% : subtly detuned 0.71-Hz two-channel modulated delay.
Warm Drive    0–100% : saturating harmonic overdrive, output bounded.
Rhythm Pulse  0–100% : animated 3–12-Hz tremolo, depth up to 82%.

All four effect sliders default to 0%: v0.3.15 audio is reproduced.
Set a dial above 0%, then press Play sample [F6], or Play QFT dynamics.
The existing Volume / Output / Input / Dynamics / Spatial / Local 24 /
Detail, F10 audio toggle, 120-second time cursor and prerender remain.
Effects respond during playback without new renders or device restarts.

IMPLEMENTATION: optional post-FX in the existing 48-kHz native Windows
waveOut synthesis thread; two fixed bounded stereo delay lines; no new
thread, GPU job, UI state dependency, frame or prerender cache mutation.
Controls smooth live on the audio thread. The first image remains a
silent baseline; unchanged imagery does not generate new notes. Repeats
and release tails remain finite until the synth returns to silence.

VALIDATION: portable native C++ tests, including 14 effect checks, passed.
The Windows-audio code path was syntax checked against a minimal WinMM
interface stub, NOT tested against real hardware. The native Windows
compiler and sound device must be validated by run.cmd.
