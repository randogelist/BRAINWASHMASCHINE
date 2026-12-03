# BRAINWASHMASCHINE

The native C migration starts with the frozen QFT kick. The headless executable evaluates a seed or a stream of seeds and prints the radial drift and its derivative with respect to a common output phase. Audio, visuals and slider input are off.

| Directory | Owns | Build status |
|---|---|---|
| `logic/` | Projective kick, radial drift, analytic phase derivative, input validation and numerical tests | Active |
| `sliders/` | Control ranges, labels and mappings from one slider position to parameter values | Off |
| `visual/` | Mapping the computed drift and derivative to colours | Off |
| `audio/` | Windowing samples and calculating their spectrum | Off |

## Logic boundary

A call to `qft_critical_evaluate` takes the complex seed as two doubles, the number of kicks, the common phase in radians, and the linear and quadratic kick gains. It returns the signed drift, its phase derivative at fixed seed, and a validity flag. A pole can be represented in the reciprocal chart. A vanishing homogeneous pair has no projective direction and yields an invalid result.

The same six inputs give the same response regardless of any device, clock, palette or control state. A future slider or audio mapping can supply parameter values at this boundary. A future visual can consume the returned numbers. The gain that changes the kick belongs to logic. The gain that scales the brightness of its derivative belongs to visual. [Mathematical derivation](logic/QFT_CRITICAL_DUAL_RESPONSE.md)

## Run on Windows

Use the native MinGW-w64 C compiler. `build.cmd` looks for the installed UCRT64 compiler on C: and then for `gcc.exe` on PATH. Set `FRAKTAL_CC` to select another native GCC installation.

```bat
run.cmd
run.cmd -1.3 0.77 3 0.31 1 1
build.cmd test
```

The two run commands evaluate the same example. Output is one JSON object. The first six fields record the inputs. A defined response exits with 0, an undefined response with 1, and invalid arguments with 2. The test compares the evaluator with an independent normalized homogeneous orbit and checks the derivative by finite differences.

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

## Migration baseline

The full pre-migration catalogue is preserved on the local branch `archive/catalogue-before-native-c` at commit `bae1155`. This branch starts with an empty-tree commit followed by the four-directory layout.
