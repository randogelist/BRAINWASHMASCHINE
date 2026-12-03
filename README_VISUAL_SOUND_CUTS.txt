FRAKTALFAKTUR QFT v0.3.17 — SHARPER CUTS

Sound FX -> Cuts (eighth tab). Four independent 0–100% controls:

Fast Gate    — local stereo envelope hysteresis, fast close, finite smoothing.
Edge Snap    — local high-pass accent for crisp transient / moving edges.
Bit Crush    — progressive 14-to-4-bit quantization on both channels.
Sample Hold  — progressive sample decimation up to 32 samples at 48 kHz.

All four start at zero: v0.3.16 PCM output is preserved exactly.
Open Sound FX, select Cuts, adjust a slider, then press Play sample [F6]
or play QFT dynamics. They respond during playback; no re-render.

Sound FX now contains eight tabs: Output, Input, Dyn, Spatial, Local,
Detail, Effects, Cuts. The shortened tab captions do not change the
underlying existing parameters. All other renderer settings remain.

PERFORMANCE / SAFETY
 - All processing runs on the existing native 48 kHz waveOut thread.
 - One lightweight per-sample processor, bounded and allocation-free.
 - No new thread, camera change, render jobs, frame-cache or prerender
   dependency; no additional GPU work.
 - The stereo gate follows the signal envelope, not sine zero crossings.
 - Gate attack/release is smoothed to limit hard digital clicks.
 - Outputs are PCM bounded at full effect; neutral settings bypass.
 - No audio without the original sound source or diagnostic test tone.

VERIFICATION
 - 104 previous portable C++ regression checks and 15 new cut checks pass.
 - 5 UI routing / bounds checks pass, using extracted native C++ methods.
 - Windows waveOut entrypoints syntax checked with an interface stub.
 - Windows native compile and hardware playback are NOT performed here.
 - The native Windows build, selftests and runner are supplied in run.cmd.
