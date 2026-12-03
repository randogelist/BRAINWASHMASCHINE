# BRAINWASHMASCHINE

The native C migration starts with the frozen QFT kick. The default executable evaluates a seed or a stream of seeds and prints the radial drift and its derivative with respect to a common output phase. The slider inspector runs separately on request.

| Directory | Owns | Build status |
|---|---|---|
| `logic/` | Projective kick and derivative, root solvers, escape maps, gasket and elliptic operators, numerical tests | Active |
| `sliders/` | Logarithmic octave selection, linear fine control and parameter bindings | Standalone Windows inspector and headless tests |
| `visual/` | Three views for each of the nine base operators, live traces and GPU timing | Optional Windows explorer and CPU / AMD HIP benchmark |
| `audio/` | Windowing samples and calculating their spectrum | Off |

## Logic boundary

The controls use one normalized coordinate per parameter. Dyadic mode explores orders of magnitude and Linear uses the selected octave as its range. Display mode determines resolution. Sampling and arithmetic precision are fixed. The performance target is 400 FPS, or 2.50 ms per synchronized frame. [Slider design](sliders/DESIGN.md)

A call to `qft_critical_evaluate` takes the complex seed as two doubles, the number of kicks, the common phase in radians, and the linear and quadratic kick gains. It returns the signed drift, its phase derivative at fixed seed, and a validity flag. A pole can be represented in the reciprocal chart. A vanishing homogeneous pair has no projective direction and yields an invalid result.

The same six inputs give the same response regardless of any device, clock, palette or control state. The visual explorer supplies the operator parameters from its sliders and colours the returned drift and derivative. Linear and quadratic gain change the kick. Dual colour gain scales the displayed derivative. [Mathematical derivation](logic/QFT_CRITICAL_DUAL_RESPONSE.md)

## Run on Windows

Use the native MinGW-w64 C compiler. `build.cmd` looks for the installed UCRT64 compiler on C: and then for `gcc.exe` on PATH. Set `FRAKTAL_CC` to select another native GCC installation.

```bat
run.cmd
run.cmd -1.3 0.77 3 0.31 1 1
build.cmd test
```

The two run commands evaluate the same example. Output is one JSON object. The first six fields record the inputs. A defined response exits with 0, an undefined response with 1, and invalid arguments with 2. The test compares the evaluator with an independent normalized homogeneous orbit and checks the derivative by finite differences.

## Inspect the sliders

Open `run_sliders.cmd` to launch the native Windows panel. The launcher builds it on first use. To rebuild after source changes, close the panel and run `build.cmd sliders`. Values live in the panel for the current session. Audio and the QFT renderer stay off.

Each row contains a rail and a switch. **Blue** spans the full normalized dyadic range `[0,1)`. **Red** expands the selected octave for linear editing. The thumb shows the position within the active range. Switching preserves the parameter value. At physical zero, red opens a band around zero.

Click the rail to jump to a position. Dragging a thumb moves it one pixel per horizontal mouse pixel in both modes. Hold **Shift** when starting a drag for finer control. Each logical pixel then moves one part in 1,048,576 of the active range, the same as one **Left** or **Right** arrow press. Depth moves continuously on screen and rounds to a whole kick at the operator.

## Explore the visual response

Open `run_explorer.cmd` to see the image beside the sliders. The first run builds the native application. To rebuild after source changes, run `build.cmd explorer`. The explorer uses the installed AMD HIP 7 runtime and COMGR compiler.

Press **F11** for fullscreen on the current monitor, or start with `run_explorer.cmd --fullscreen`. The native square image sits on the left. The nine dial buttons and ten slider rows stay visible on the right while you click the image or drag a slider. On a 1920 × 1080 monitor the image is 1080 × 1080 and the control panel occupies the remaining 840 pixels. On larger displays the square stays at 1080 physical pixels. It shrinks on smaller displays to leave space for the controls. **Ctrl+Tab** switches between this layout and an edge-to-edge image. **Esc** or **F11** restores the previous window.

The nine round buttons above the sliders select the base fractal. Click a number, or Tab to it and press Space. Switching bases preserves the view index, slider positions and loop phase.

Click the image to cycle through three views of the selected base. For **1**, **Contours** traces levels of radial drift and emphasizes its zero crossing. **Drift** shows the sign and magnitude of the radial change. **Phase response** shows how that drift changes with output phase for a fixed seed.

For **2**, each pixel follows repeated Halley corrections for a cubic polynomial. **Root basins** colors the first root reached within a radius of 1/16. At neutral hue the three colors are coral, teal and violet. Gray seeds have yet to reach a root at the selected depth. **Halley correction** shows the size of the last applied step. **Capture time** shows how many steps each captured seed needed, from light for early capture to blue for late capture. [Cubic and capture rule](logic/QFT_CRITICAL_DUAL_RESPONSE.md#candidate-2--cubic-halley-basins)

For **3**, the same cubic is evaluated at a squared and shifted coordinate. **Six-root basins** shows the two roots above each cubic root. At nonzero loop radius the colors of the central pair follow them as they trade places over one lap and return over two. Click once for **Cubic root pairs**, which colors each pair alike, and again for **Sextic capture time**. Setting the loop radius to zero merges the central pair into a double root. [Sextic operator and root exchange](logic/QFT_CRITICAL_DUAL_RESPONSE.md#candidate-3--the-six-root-lift)

| Dial | Operator | Views in click order |
|---|---|---|
| **4** | Quadratic Julia | Escape time, exit quadrant, closest approach to the unit circle |
| **5** | McMullen pole map | Escape time through the sixfold pattern, exit quadrant, closest approach to the unit circle |
| **6** | Phoenix map with one-step memory | Escape time, exit quadrant, closest approach to the unit circle |
| **7** | Triangular gasket | Depth at which a gap opens, sequence of visited corners, distance to a triangle or subdivision boundary |
| **8** | Elliptic doubling | Nearest branch value after doubling, proximity to that branch value, closest return to the starting point |
| **9** | Cayley tree of three circle inversions | Tree edges and vertices, tiles by reduced word, inversion circles |

For **8**, start at depth 1 to see the four branch regions. Raise depth one step at a time to see how repeated doubling folds those regions across the image. For **9**, depth 1 draws three edges from the root. Higher depths reveal the two forward branches available at each subsequent vertex. [Maps, slider bindings and view definitions](logic/CANDIDATES_04_09.md)

The upper seven rows control depth, phase, linear gain, quadratic gain, colour gain, hue and exposure. In **2**, phase rotates the seed plane, linear gain shifts the first root horizontally, quadratic gain changes the separation of the other two, and colour gain adjusts the shading. Complex time moves the first root along the loop. Changes render on a worker thread. The 512 × 512 windowed image and 1080 × 1080 fullscreen square both cover −3 to +3 on each axis. The edge-to-edge view extends the longer axis at the same pixel pitch. A 1920 × 1080 edge-to-edge image therefore covers 10⅔ × 6 units.

The lower three rows control **frequency**, **radius** and **angle** in that order. Open `run_explorer.cmd --loop` for an eight-second traversal of a radius-0.5 circle centred at complex time 1. The ordinary launcher starts with zero radius. Positive frequency runs counterclockwise, negative frequency reverses the traversal, and angle changes the starting point. Press **Space** with a rail or the picture focused to pause or resume. Press **Home** with the picture focused to return to the selected starting angle. The static or paused explorer renders on edit. [Complex-time operator plan](logic/COMPLEX_TIME_LOOPS.md)

### Trace real edits

The explorer writes one local TSV file per session in `build/`. Each slider input records its row, gesture, editing mode, previous and new normalized values, and previous and new effective operator or palette values. Each row includes the active base-fractal number. The session also records dial presses and view changes. Request IDs link edits to GPU completion and the first GDI paint. A rounded depth adjustment or a mode switch can produce an input without a frame. A drag can replace intermediate requests before the worker picks them up. Set `QFT_PREVIEW_METRICS=0` before launching to disable the trace and the extra GPU timing events.

Run the session report for the most recently updated recording, or pass a specific TSV filename after `trace-report`. It groups timings and misses by control, gesture and view. Input-to-paint starts in the application's edit handler and ends after the first GDI paint and flush. Desktop composition and physical display scanout follow that measurement.

Each trace row records the target width, height and fullscreen state. A change of viewport starts a new generation. The worker retires frames from an older generation before they can be painted at the new size.

```bat
build.cmd trace-report
```

### Isolate a slider's cost

```bat
build.cmd control-bench > build\control-sweep.tsv
```

Run `build.cmd control-bench --halley` to compare bases **2** and **1** at the same slider settings, time and view index. It samples unit duration and four points on the time loop at depths 3 and 16, reporting frame times, deadline misses and GPU dispatch and readback timings.

Run `build.cmd control-bench --sextic` for the same paired measurement of base **3** against base **2**. On the RX 9070 XT the sextic completed all 1,440 uninstrumented frames within 2.50 ms. Median render and readback across the 15 settings took 0.67–0.69 ms at depth 3 and 0.89–0.91 ms at depth 16. [Sextic reference measurements](visual/benchmarks/rx9070xt-lifted-sextic.tsv)

Run `build.cmd control-bench --candidates` to benchmark bases **4–8** at depths 3 and 16. It tests each view at five frozen complex-time samples, pairing each frame with the same operator and view at neutral time. On the RX 9070 XT, all 7,200 timed candidate frames met the 2.50 ms budget including synchronized readback and host copy. Elliptic doubling had the highest case median, 2.05 ms at depth 16. GPU dispatch took 1.79 ms in the corresponding instrumented run. [Full candidate measurements](visual/benchmarks/rx9070xt-candidates-04-08.tsv)

Run `build.cmd control-bench --cayley` for the same sweep on **9**. Across all three views, case medians ranged from 0.60 to 0.63 ms. All 1,440 timed Cayley frames met the 2.50 ms budget. The highest median occurred in **Inversion circles** at depth 16. [Full Cayley measurements](visual/benchmarks/rx9070xt-cayley.tsv)

Run `build.cmd control-bench --fullscreen` for the fullscreen square and `build.cmd control-bench --fullscreen-wide` for the edge-to-edge image. Both use the primary display and measure the first view of each operator at depths 3 and 16, pairing complex time 1.5 with time 1. GDI painting and display scanout follow the measured interval.

On the RX 9070 XT, the 1080 × 1080 square took a median 1.99 ms for Julia escape and 1.97 ms for the Cayley tree at depth 16, including GPU readback and host copy. Both met the 2.50 ms budget in all 48 samples at time 1.5. Across all nine bases and both depths, 533 of 864 samples met the budget. [Square fullscreen measurements](visual/benchmarks/rx9070xt-1080x1080.tsv)

At 1920 × 1080 edge-to-edge, the depth-16 Julia and Cayley medians were 3.15 and 3.12 ms including readback on the RX 9070 XT. Run `build.cmd viewport-test` to verify that landscape and portrait renders reproduce the central square at exactly the same sampling pitch. [Edge-to-edge measurements](visual/benchmarks/rx9070xt-1920x1080.tsv)

On the RX 9070 XT, the Halley renderer met the 2.50 ms budget in all 1,440 uninstrumented 512 × 512 samples. Median render and readback across the 15 settings ranged from 0.68 to 0.70 ms at depth 3 and from 0.78 to 0.80 ms at depth 16. Pixels stop iterating at first capture. [Halley reference measurements](visual/benchmarks/rx9070xt-cubic-halley.tsv)

The earlier radial-feedback experiment remains available for comparison with `build.cmd control-bench --forced`. [Radial-feedback reference measurements](visual/benchmarks/rx9070xt-forced-admission.tsv)

The sweep changes one slider at a time through the same encoder as the UI. It alternates each setting with the catalogue defaults in the same view. All 90 cases use 512 × 512 seeds. Each case has 48 warmed pairs for the full render time and 24 further pairs for the individual stages. Submission, waiting and the final host memory copy occupy successive CPU intervals. GPU dispatch and readback occur during that host work. The timing target is 2.50 ms.

On the RX 9070 XT, the contour view rose from 0.75 ms at depth 3 to 2.37 ms at depth 16. The GPU kernel grew from 0.52 to 2.12 ms in the profiled samples. Across all three views, depth 16 missed 6 of 144 render deadlines in the reference run. Depths 0, 3 and 8 each met all 144. With depth fixed at 3, the largest absolute paired median change from any of the other six field controls was 0.015 ms. Invalid device event spans are omitted from their individual stage statistics. The sweep records the valid sample count. [Reference sweep](visual/benchmarks/rx9070xt-controls.tsv)

Run `build.cmd control-bench --loop` to compare a frozen step with four quarter turns of a radius-0.5 circle across all three views. In the depth-3 reference run the twelve nonzero-radius cases had median render-and-readback times of 0.81–0.82 ms. All 576 frames met the deadline. The live trace records clock samples separately from slider gestures, with cumulative rendered, painted, missed and skipped counts. Set `QFT_PREVIEW_CLOCK_TRACE=all` to capture every animation tick. [Complex-time reference sweep](visual/benchmarks/rx9070xt-time-loop.tsv)

## Batch arithmetic

For seeds sharing depth, phase and both gains, pass one real/imaginary pair per line. This PowerShell example uses depth 3, phase 0.31 radians and unit gains.

```powershell
@('-1.3 0.77', '0 1', '1 0') | .\run.cmd --batch 3 0.31 1 1
```

The CLI returns one JSON object per seed in order. It reads up to 256 seeds at a time. An undefined seed yields a row with `valid:false`; the remaining seeds are evaluated and the process exits with 1. A malformed line stops processing with exit code 2 and its line number on stderr.

In C, call `qft_critical_evaluate_batch` with contiguous, non-overlapping input and output arrays. For each call the evaluator validates the common parameters and computes the phase rotation once. It advances a tile of 32 independent orbits through all kicks before loading the next tile. On the x64 build, the active tile occupies 1,280 bytes of scratch space regardless of total grid size. [Batch API](logic/qft_batch.h)

## Internal benchmarks

```bat
build.cmd bench
build.cmd bench 1
build.cmd bench 32 > build\timings.tsv
```

The benchmark runs the numerical tests first. It then warms and times both the scalar loop and the batch evaluator with identical row-major inputs and output stores. It uses cell centres in the square from −3 to +3 on each axis, phase 0.31 and unit gains. The 32×16 and 512×512 grids exercise 20 KiB and 10 MiB of input and output buffers respectively. Depths 0, 3 and 16 expose initial evaluation cost and the cost of longer orbits.

Each timing row gives the median and range of nine single-threaded samples, in nanoseconds per seed, plus throughput in millions of seeds per second. The timer is Windows `QueryPerformanceCounter`. Repeated sweeps amortize timer overhead and the two paths alternate their order. Allocation, input generation, numerical checks, parsing and output formatting take place outside the timed interval. Speedup is the median of the paired scalar-to-batch time ratios.

An untimed pass counts completed kicks, kicks ending in the reciprocal chart and chart changes per grid. Each timed sample's output is checked against that pass. These counts describe the arithmetic workload. Cache misses would require hardware performance counters.

Pass a power of two from 1 through 256 to try a different tile size. Tile 1 retains the shared rotation and removes interleaving across seeds. Compare it with the default on the same machine and workload. The reference run used a Ryzen 9 9950X3D, Windows x64, native GCC 16.2.0 and `-O2`. [Reference timings](logic/benchmarks/9950x3d.tsv)

For the 512×512 grid at depth 16, the tile sweep measured 218 ns/seed with one orbit and 134–141 ns/seed with blocks of 8, 16, 32, 64 or 128. We selected 32 for its small working set and performance in that group. The subsequent default run measured 136 ns/seed, with a paired speedup of 1.82× over scalar execution.

## CPU logic and GPU rendering

The CPU owns the simulation state. At startup it compiles the HIP kernel for the selected AMD device and loads the resulting code object. For each frame it sends the grid dimensions, kick count and phase rotation. Each GPU work item evaluates one seed and writes two RGB values to memory. CPU and GPU use the same double-precision orbit and derivative arithmetic. The GPU uses single precision for the final colours.

The host is C17. The optional benchmark calls the AMD HIP 7 runtime and COMGR 3 compiler C interfaces provided by the Windows driver. The ordinary CPU executable needs only the C runtime. The device source uses a HIP kernel entry point, thread indices, basic arithmetic and a base-2 exponential for the palette. The RX 9070 XT is AMD target `gfx1201`. [AMD Windows GPU support](https://rocm.docs.amd.com/projects/install-on-windows/en/latest/reference/system-requirements.html)

The host computes the next phase from 1,024 CPU probe seeds. For this benchmark the update in radians is `phase + 0.03 + 0.02 × mean(dual / (1 + abs(dual)))`. This is a timing workload for the handoff, separate from the analytic control laws in the derivation. A four-frame sequence starts at 0.31 radians with unit kick gains.

```bat
build.cmd render-bench
build.cmd render-bench 1
```

The optional number sets the worker count for the CPU rendering baseline. The default uses up to 16 workers. The benchmark runs three schedules for the same phase sequence.

| Schedule | Work within one synchronized frame |
|---|---|
| `cpu` | CPU workers render the full frame. The controlling CPU thread evaluates the probes. |
| `gpu_serial` | The CPU submits the operator, waits for the full RGB buffer in host memory, then evaluates the probes. |
| `gpu_overlap` | The CPU submits the operator and evaluates the probes while the GPU runs. It joins the GPU and completes readback before advancing the frame. |

Initialization, compilation and module loading precede the timed frames. The output reports compilation and loading times separately. Frame times include submission, control arithmetic, synchronization and readback. HIP events supply a separate driver-reported dispatch interval that can overlap host work. After each frame the benchmark compares every colour channel with a CPU reference, accepting a difference of one 8-bit level. It also checks the full phase sequence. After warm-up, nine rounds rotate the three schedules. Each reported frame time is the median of the four-frame round averages. The frames stay in memory.

On the Ryzen 9 9950X3D and Radeon RX 9070 XT, the 512×512 grid at depth 16 took 5.52 ms per frame on 16 CPU workers, 3.12 ms with a serial GPU handoff and 2.92 ms with CPU control work overlapped. On the smaller 129×97 grid at depth 3 the CPU finished first, at 0.26 ms compared with 0.32 ms for the overlapped GPU schedule. [Measured timings](visual/benchmarks/rx9070xt.tsv)

## Migration baseline

The full pre-migration catalogue is preserved on the local branch `archive/catalogue-before-native-c` at commit `bae1155`. This branch starts with an empty-tree commit followed by the four-directory layout.
