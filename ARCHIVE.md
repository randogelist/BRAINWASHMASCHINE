# Five fractals from the conversation archive

Run **run_archive.cmd**. The batch uses the native BRAINWASHMASCHINE explorer, its local marks and review records, and the AMD HIP backend. This folder contains a separate copy of the runner sources. The backup stays in its original location, and the executable has no dependency on it.

**Mark** or **M** saves the painted frame with its exact controls. Click the image to cycle portrait, endpoint phase and orbit traps. Use **Next** to change candidate, then **Finish** on the fifth. The initial setting is depth 16 on a 16-second loop. The color controls are Ink strength, Hue rotation and Image exposure. Field of view changes the extent and Map coupling changes a model coefficient. Space pauses playback when focus is on the canvas.

## Provenance and reductions

The references below give the conversation file suffix and zero-based index in its JSON array. Only mathematical ideas were carried over. Parameters, the time paths, the camera and the coloring are choices for this review. The constructions are visual experiments.

| Order | Source | Map |
|---|---|---|
| 1. Echo Memory | 016, 19, Spectral Excision with Memory | With d = z − z₀ and initial m = 0, update (z,m) simultaneously to (z² + a + (b + cd)m, (m + d)/2). This adapts the archive's displacement memory and mixed harmonic to a quadratic map. |
| 2. GolPhi Lace | 023, 41, Explain These Fractals Algebraically | z ↦ a + b Φ₄(3z − 4,1). The four alternating poles become ±1 and ±1/3. Φ₄ is the first four terms of the series. |
| 3. GP Newton Garden | 025, 21, Fractal Generators Comparison | Relaxed Newton step z ↦ z − cG/G′ for G = (1 − z)(1 + az + bz⁴), the first stage of the GP polynomial recursion. |
| 4. Potts Diamond | 026, 27, Fractal Mathematics Search | s = z²/(q + 2z), z ↦ s(s + 2). The diamond recursion is evaluated with complex q following the loop. |
| 5. Cayley Defect | 027, 82, Elliptic Fractal Dynamics | z ↦ z² + c + 4baz/(a + z)². The pole, gain and constant evolve together. |

See logic/qft_archive.h for coefficients and the scalar CPU evaluator, visual/archive_device.h for the HIP entry points, and visual/archive_ink.h for the colors. The line and ring traps use y + 0.18x = 0.08 and radius 0.8. Each frame restarts the finite orbit at the pixel seed with the current time-dependent coefficients. Echo memory runs within each orbit.

## Finite arithmetic

Orbits use binary64 with explicit fused multiply-adds. The HIP reciprocal is refined twice using the product residual. The CPU uses division. Only palette and packed RGB conversion use binary32 and integer channels. The Newton polynomial is divided through by b once, which leaves G/G′ unchanged. The GolPhi kernel evaluates one member of each antipodal pair for positive depth because the rational map is even. The other member shares its whole orbit from step one onward.

A denominator with squared modulus below 10⁻⁴⁰ receives a large finite quotient of 10¹². GolPhi maps an excursion past 10⁸ to a, its value at infinity. GP stops on a displacement squared below 10⁻⁹ or modulus above 10⁸. The other three maps stop above modulus 10. These are finite display rules, with no inference about infinite-time convergence.

## Validation

Build with build.cmd explorer. Run check_archive.cmd to compile the native checks and repeat the synchronized full-resolution test. The test checks scalar identities, parameter extremes, an entire opening frame per map and sampled pixels in other views. The 1080 × 1080 GPU timing includes readback and host copy. Window painting and the monitor refresh rate fall outside that budget.

The initial optimized run on the RX 9070 XT matched the CPU for all five opening frames. One of 2,160 timed frames exceeded 2.50 ms, a 2.5079 ms GP trap frame. [Recorded timings](visual/benchmarks/archive-fractals-400fps/initial.txt) use zero-based candidate and view indices. The check writes a contact sheet to `build/archive.bmp` with four phases in rows and candidates ordered left to right. New marks are under snapshots and per-visit records under reviews. The freeze contains no personal review data.
