# Zeta gallery · 100 adjustable candidates

[Start the explorer](run_gallery.cmd) · [Browse depth 16](gallery/depth-16/index.html) · [See the numbered sheet](gallery/depth-16/overview.png) · [Compare depth 9](gallery/index.html)

The 100 presets use 13 geometries from the [published catalogue](candidates/zeta-fractal-generators/README.md). Entry 07 is the shared construction. Each number identifies the same preset in the two indexes and the explorer. The two sets of stills show the luminous view with the loop radius at zero. Each image links to its counterpart at the other depth.

The live gallery opens at **depth 16** with a **16-second loop** and a radius of **0.38**. Watch the four object controls. The number before the arrow is your setting and the number after it is the value used for the displayed frame. Dragging a slider moves the centre of its path. The camera stays fixed while time changes the geometry.

## Using the explorer

| Control | Action |
|---|---|
| Depth | Select any integer from 1 through 16. The gallery keeps this choice when switching candidates. |
| D | Switch between depth 9 and depth 16. |
| Space | Pause on the current shape or resume the loop. |
| Loop radius | Set the amount of movement. Zero gives exactly the slider settings. |
| Loop frequency | Set the speed in cycles per second. The default is 0.0625 Hz. |
| Loop angle | Shift the phase of the loop. |
| Page Up / Page Down | Previous or next candidate. |
| G, number, Enter | Jump directly to a number from 1 through 100. |
| Click the image | Cycle luminous, paper and enlarged views. |
| M | Save the visible result locally with both sets of parameters, revision and presentation ID. |
| R | Restore the preset geometry and depth 16 in the gallery. View, exposure, hue and transport stay as they are. |
| Finish | Close on item 100. Closing the window earlier also preserves saved marks. |

Navigation loads the next preset's four object settings. Save an edit with **M** before leaving. The on-screen mark count belongs to a construction and includes its other presets. Each visit has its own record in `reviews`. The two files for each mark live in `snapshots` under the construction's name.

## The four object controls

The controls below depth change world coordinates. Their labels and ranges update when the construction changes. **Branch bias** adds an angle in radians before choosing the positive or negative turn. **Length ratio** determines how quickly branches shorten. A root radius changes the distance of the six starting points from zero. The other controls follow each formula.

| Construction | Effect |
|---|---|
| Torus | The zeta gain multiplies the small angle contribution from the odd-zeta tail. |
| Spiral | Spiral drift scales the common turn added to both children. |
| Concentric | Layer twist changes rotation between copies. Layer ratio changes their relative sizes. Six copies remain present. |
| Crystalline | Crystal stretch multiplies y and divides x by the same amount, preserving area. |
| Prime, graded and resonance | Phase shifts the argument inside the sine. Turn amplitude scales the result. Certified phase reduction precedes the shift. |
| Euler product | Product power raises the cumulative reciprocal product to the indicated exponent. Zero restores the geometric length law. |
| Fourier wreath | Wave step adds a phase proportional to harmonic index, starting at zero. Decay, amplitude and base radius control the radial series. |
| Möbius | Contraction, disk shift, turn gain and bias adjust the ordered disk maps. The allowed bounds keep the derivative norm below one. |
| Hankel | Spectral gain scales the trace-normalized eigenangles before adding angular bias. Depth chooses the matrix order. |
| Commutator | First shift gain changes the outer translation. Each later translation is multiplied by shift progression raised to its zero-based index. Contraction and branch bias change the linear part. |
| Bernoulli | Step twist turns successive terms, weight ratio changes their decay, zeta phase gain scales the reduced zeta angle, and first weight separates the two groups. Each sign word still has equal probability. |

The separate family launchers `run_generators.cmd`, `run_generators_2.cmd` and `run_generators_3.cmd` start at depth 9 with the published construction settings. Exposure and hue affect colour only. The gallery uses exposure 1.65 for Fourier, 1.72 for Hankel, 1.24 for Bernoulli and 1 elsewhere.

## Motion and depth

The [parameter calculation](logic/zg_parameters.h) starts from the four slider values every frame. For the two clock coordinates `u` and `v`, the four displacements are `0.115 u`, `0.077 v`, `0.235 (0.6 u + 0.8 v)` and `0.145 (0.6 v − 0.8 u)` times the respective slider ranges. Each half of a path shortens near the corresponding bound. The loop leaves depth, hue and exposure alone. The detail camera anchors to the slider centres. A change to the centres can move this anchor.

Depth 16 draws 786,420 segments in a six-root binary tree, 4,718,520 segments for the six concentric copies, 65,536 equal-weight Bernoulli points or 6,291,456 edges in a Fourier wreath. The highest Fourier harmonic keeps 32 intervals per cycle. The [drawing code](visual/zg_film.h) attenuates fine strokes as their density increases. For wreaths above depth 9 it accumulates 12 fractional bits in 64-bit counters, then rounds the completed pixel to the nearest ink unit with ties upward. This keeps small contributions from disappearing when a curve spans millions of short edges.

The luminous and paper views add 1.5% to the camera radius per level above depth 9. The 10.5% margin at depth 16 fits every centred preset. Large parameter excursions can still extend beyond the frame. The enlarged view intentionally crops the image.

## Verification

- [CPU tests](visual/benchmarks/zeta-generators/zg-v3-cpu.log) compared every neutral endpoint through depth 16. All 52 controls changed normalized distances at depth 9. All 208 range corners gave finite geometry. The arithmetic tests covered 131,070 graded turns, 31 moments and 136 Hankel eigenvalues and angles.
- [Motion tests](visual/test_zg_depth.c) exercised 256 clock phases for all 100 presets and each of their 16 boundary combinations. A zero radius restored the exact centre each time.
- [Depth 16 stills](gallery/depth-16/verification.tsv) matched all 116,640,000 RGB pixels in the CPU reference. All 100 PNGs have distinct SHA-256 hashes. The visibility check counts pixels with at least one colour channel at 64 or above out of 255. The smallest count was 11,020.
- [Moving geometry](visual/benchmarks/zeta-generators/zg-deep-check.txt) matched the CPU reference at 65,936,832 pixels. This included all three 1080 × 1080 views for each construction at depth 16, plus 512 × 512 samples at depths 10–15.
- The private desktop test navigated 1 → 2 → 1 → 73 → 100, switched depth, edited a setting, saved a mark, reset and finished. All 25 test snapshots across revisions 1–3 replayed exactly. All 39 neutral depth-9 PNGs remained byte-identical.

## Frame times

The following measurements used a Radeon RX 9070 XT, the native 1080 × 1080 render and a synchronized 2.50 ms budget. Depth 16 keeps all the requested geometry when frames take longer.

| Test | Frames over budget | Measured frames |
|---|---:|---:|
| [Depth 16, 100 luminous presets, radius 0.38](gallery/depth-16/frames.tsv) | 1,378 | 2,400 |
| [Depth 16, three views per construction](visual/benchmarks/zeta-generators/zg-deep-frames.tsv) | 453 | 936 |
| [Depth 16, second 100-preset sweep](visual/benchmarks/zeta-generators/zg-deep-sweep.tsv) | 600 | 1,200 |
| Depth 9, varying controls and loop in [group 1](visual/benchmarks/zeta-generators/zg-v3-check.txt), [group 2](visual/benchmarks/zeta-generators/zg-v3-check-2.txt) and [group 3](visual/benchmarks/zeta-generators/zg-v3-check-3.txt) | 2 | 5,616 |

The first sweep measured 24 frames per preset after three warm-ups. The median was 2.80 ms, the 95th percentile was 11.39 ms and the slowest frame took 28.50 ms.

## Reproducing the checks

Use the project's C17 and AMD HIP toolchain. Close the explorer before rebuilding it.

| Command | Purpose |
|---|---|
| `build.cmd explorer` | Rebuild the live explorer. |
| `check_generators.cmd cpu` | Run the arithmetic and geometry tests. |
| `check_depth.cmd` | Compare animated CPU and GPU frames and time all three views. |
| `check_depth.cmd sweep` | Time all 100 presets through a cycle. |
| `check_gallery.cmd deep` | Regenerate the depth-16 images, both indexes and the depth-16 verification logs. |
| `check_gallery.cmd` | Regenerate the depth-9 images, index and logs. |
| `check_gallery.cmd gui` | Exercise the compiled explorer on a private Windows desktop. |

The render checks return code 9 for a missed time budget even when all pixel comparisons pass. Code 8 indicates a comparison or uniqueness failure. The gallery check returns 10 if a still has fewer than 400 visible pixels.
