# Odd-zeta generators · first five

**Current controls** · [The 100-candidate gallery](GALLERY.md) describes the revised sliders. This page records the first, v1 review. New sessions use object controls and the original neutral geometry.

[Review sheet](visual/benchmarks/zeta-generators/zg-review.png) · [Published arithmetic](https://github.com/randogelist/BRAINWASHMASCHINE/blob/a1037de94691fafb6e16f71e698a78cc27dfb42e/candidates/zeta-fractal-generators/README.md) · [Per-frame timings](visual/benchmarks/zeta-generators/zg-frames.tsv) · [Comparison log](visual/benchmarks/zeta-generators/zg-check.txt)

This isolated Windows runner is based on the local Zeta review working files, including its uncommitted changes. The specification comes from main at a1037de9. The original checkout, reviews, marks and freeze branches remain separate.

## Review

Open `run_generators.cmd` to launch a new independent session. The five operators use the selector `--zeta-generators`. Click the image to cycle through luminous, ink and enlarged views. **M** saves a local mark, **Space** pauses transport and **Next** advances to a reset state. **Finish** closes the last candidate. The original `--zeta` batch remains available.

Depth is 1–9, initially 9. The geometry is static. The default 16-second display loop rotates by 0.42 times the real clock offset in radians and scales camera half-width by 1 + 0.145 times the imaginary offset. Set loop radius to zero for the neutral frame. Phase adds a rotation. Viewport scale multiplies the half-width by 0.45 + 0.55 times the slider value. Ink strength and colour intensity affect display only.

| ID | Model | Neutral view | Mean | p95 | Peak |
|---|---|---|---:|---:|---:|
| 01 | [Torus tree](visual/benchmarks/zeta-generators/zg-01-0-hip.png) | Six roots at radius 0.55, initial length 1, ratio 0.695 | 0.745 | 0.865 | 1.635 |
| 09 | [Fourier wreath](visual/benchmarks/zeta-generators/zg-09-0-hip.png) | Signed radial series at 49,152 fixed samples, closed | 0.763 | 0.892 | 1.642 |
| 10 | [Graded torus](visual/benchmarks/zeta-generators/zg-10-0-hip.png) | One turn per binary prefix, including the newly appended bit | 0.739 | 0.870 | 1.625 |
| 11 | [Möbius tree](visual/benchmarks/zeta-generators/zg-11-0-hip.png) | Six rotated copies. Ink view shows one tree. Innermost map applied first | 0.843 | 1.112 | 1.269 |
| 12 | [Hankel tree](visual/benchmarks/zeta-generators/zg-12-0-hip.png) | Decreasing trace-normalized eigenangles. Small turns nearly coincide | 0.855 | 1.064 | 1.574 |

Times are milliseconds across 432 synchronized 1080 × 1080 frames per model on a Radeon RX 9070 XT, with six warm-up frames per view. This includes host preparation, HIP work, readback and host copy. Painting and UI are separate. The recorded sweep had 0 misses in 2,160 timed frames at 2.50 ms. The first cold frame with initialization took 111.49 ms. Cold startup and live interaction can exceed the steady-state budget.

## Numerical checks

- [Independent C17 geometry tests](logic/test_generators.c) check all depths, ordered Möbius composition, rotation, continuity and closure. The maximum extra midpoint displacement on the doubled Fourier grid was 0.04344 px at neutral 1080 resolution.
- [Phase preparation](logic/zg_phase.h) uses 192 fractional bits and checks both interval endpoints for unambiguous rounding. All 1,022 prefixes and 17 positive tails passed. [Hankel preparation](logic/zg_hankel.h) uses a symmetric Jacobi solve with 224 fractional bits. All 45 angles agree with the 320-bit audit. At N = 9 the least eigenvalue is approximately 9.27414 × 10⁻²⁹. No eigenvalue clipping is applied.
- The host uploads the immutable tables once per GPU instance. CPU and HIP evaluate the same scalar geometry using binary64 and accumulate two integer ink channels. A primitive samples at 1.65 times its maximum projected axis length plus rounding. A pixel can receive at most five line samples from a given edge, plus endpoint splats. The maximum ink setting and 49,152-edge limit keep the 32-bit accumulators within range.
- CPU and GPU matched all 46,788,480 RGB pixels, covering all views both at rest and at an offset at 1080, plus all nine depths at 512. The private UI test checked navigation and marks. All five saved test snapshots replayed exactly.

## Rebuild

Use `check_generators.cmd cpu` for arithmetic only, `check_generators.cmd` for the complete offscreen test, and `build.cmd explorer` for the Windows runner. The GPU check regenerates images and timing logs in build. It returns 8 for mismatches and 9 for a timing miss. Set `QFT_TEST_ZG_ONLY=1` for the generator-only `build.cmd batch-review-test`. Rebuild after closing the interactive executable.

[Batches two and three](GENERATORS_2.md) cover the other eight geometries. The implementation and evidence are local.
