# Odd-zeta generators · batches two and three

**Current controls** · See [the 100-candidate gallery](GALLERY.md) for depth 16, animated parameters and the latest benchmarks. This page records the v1 camera and comparison results.

[First five](GENERATORS.md) · [Published catalogue](https://github.com/randogelist/BRAINWASHMASCHINE/blob/a1037de94691fafb6e16f71e698a78cc27dfb42e/candidates/zeta-fractal-generators/README.md) · [Native geometry](logic/qft_generators.h) · [Camera and film](visual/zg_film.h)

All 13 geometries from the catalogue now have separate local IDs. Entry 07 describes the shared construction. These tests cover finite samples at depths 1 through 9. They establish numerical agreement for those settings. They do not establish properties of the infinite sets or probability laws.

## Second review

[Five-column sheet](visual/benchmarks/zeta-generators/zg-review-2.png) · [Checks](visual/benchmarks/zeta-generators/zg-check-2.txt) · [Frame times](visual/benchmarks/zeta-generators/zg-frames-2.tsv)

Each column corresponds to one row of this table in order. The three image rows show the luminous, ink and enlarged views.

| ID | Image | Geometry at depth 9 | Peak frame time |
|---|---|---|---:|
| 02 | [Spiral](visual/benchmarks/zeta-generators/zg-02-0-hip.png) | Both children acquire the same extra angular drift at a given level. Each of six roots contributes 1,022 edges. | 1.1123 ms |
| 03 | [Concentric](visual/benchmarks/zeta-generators/zg-03-0-hip.png) | Six layers, indexed 0 to 5. Each successive layer shrinks by 1/ζ(3) and rotates by 2π(ζ(5) − 1). The renderer draws 36,792 edges. | 1.2844 ms |
| 05 | [Prime](visual/benchmarks/zeta-generators/zg-05-0-hip.png) | The jth prime raised to power j sets the phase multiplier. The ninth reduced turn rounds to 0.413058668333743. | 0.9080 ms |
| 13 | [Commutator](visual/benchmarks/zeta-generators/zg-13-0-hip.png) | A single 1,022-edge tree starts at zero. Each prefix applies the innermost affine map first. The [enlarged view](visual/benchmarks/zeta-generators/zg-13-2-hip.png) centres the positive first endpoint. | 0.9804 ms |
| 14 | [Bernoulli](visual/benchmarks/zeta-generators/zg-14-0-hip.png) | Each of the 512 sign words contributes one equally weighted point. Colour shows the first sign. Coincident points accumulate. | 1.0835 ms |

CPU and HIP matched all 46,788,480 RGB pixels. No frame exceeded 2.50 ms among 2,160 timed frames. Initializing and uploading the tables on the first frame took 125.728 ms including rendering. The private control test replayed all five saved test snapshots with zero differing pixels.

## Three additional offscreen renders

[Three-column sheet](visual/benchmarks/zeta-generators/zg-review-3.png) · [Checks](visual/benchmarks/zeta-generators/zg-check-3.txt) · [Frame times](visual/benchmarks/zeta-generators/zg-frames-3.tsv)

| ID | Image | Selected parameters | Peak frame time |
|---|---|---|---:|
| 04 | [Crystalline](visual/benchmarks/zeta-generators/zg-04-0-hip.png) | k = 1. Divide x by ζ(3) and multiply y by ζ(3). | 1.2181 ms |
| 06 | [Euler product](visual/benchmarks/zeta-generators/zg-06-0-hip.png) | Each length uses the reciprocal product through its own level, starting with 1/ζ(3). | 0.9923 ms |
| 08 | [Resonance](visual/benchmarks/zeta-generators/zg-08-0-hip.png) | m = 3. The starting term contributes one whole turn. The remaining positive tail starts at 4. | 1.0359 ms |

CPU and HIP matched all 28,073,088 RGB pixels. No frame exceeded 2.50 ms among 1,296 timed frames. The first frame including table initialization took 127.703 ms.

## Reproduction and precision

Use `check_generators.cmd cpu` for arithmetic alone, `check_generators.cmd 2` or `check_generators.cmd 3` for the corresponding image comparison and benchmark. The latter commands regenerate that batch's PNGs, timing table and log. The 1080 × 1080 comparison covers every view at rest and at an offset. Additional 512 × 512 comparisons exercise all depths with display adjustments. Each view is timed over 144 synchronized 1080 × 1080 frames after six warm-ups on an AMD Radeon RX 9070 XT. Timing includes GPU readback and host copy. Live painting and input are separate.

- The [independent geometry checks](logic/test_generator_extensions.c) compare all endpoints, continuity, crystal area, commutator displacement and the finite Bernoulli Fourier product at five frequencies. The largest coordinate discrepancy was 3.081 × 10⁻¹⁵. The largest product discrepancy was 7.035 × 10⁻¹⁶.
- [Phase reduction](logic/zg_phase_extensions.h) uses 192 fractional bits and rejects ambiguous binary64 rounding or wraparound. Before rounding, errors are bounded by 2⁻¹³⁷ turns for Prime and 2⁻¹⁴⁷ turns for Resonance. Host trigonometry uses native binary64 functions after reduction. [Independent phase tests](logic/test_zg_phase_extensions.c) measured at most 1.56 × 10⁻¹⁶ radians difference across the 18 angles.
- The six-root trees retain radius 0.55, initial length parameter 1 and ratio 0.695. The clock moves only the camera as documented in [the first review](GENERATORS.md). Bernoulli points use a separable 5 × 5 binomial footprint with weights 1, 4, 6, 4, 1 along each axis before bilinear placement and display rounding.

Rebuild the explorer with `build.cmd explorer` after closing it. For private UI tests set `QFT_TEST_ZG_ONLY` to the batch number and run `build.cmd batch-review-test`. The independent fullscreen shortcuts are `run_generators_2.cmd` and `run_generators_3.cmd`. Click the image to cycle views, press **M** to mark, **Space** to pause motion and **Next** to advance. **Finish** closes the last item. Personal review data stays local.
