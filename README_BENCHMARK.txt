CATALOGUE CPU PIXEL-KERNEL BENCHMARK

Optional command, from the extracted folder:

  run_benchmark.cmd

The first run compiles a separate native executable using the existing MSYS2
or MinGW-w64 g++ compiler, and caches it until the source or compiler changes.
The command writes catalogue-benchmark.csv and displays one row per candidate.
It does not launch the renderer. Default workload: all 326 built-in candidates,
48x32 pixels, 64 iterations, one warmup and three measured runs. Longer
measurements give more useful percentiles:

  run_benchmark.cmd --index 239 --width 256 --height 144 --iterations 64 --warmups 3 --runs 20 --threads 8 --output gauge-benchmark.csv

  run_benchmark.cmd --view my-saved-view.view --iterations 64 --warmups 3 --runs 20 --output view-benchmark.csv

--index 0 selects all entries; 1..326 selects one entry. --view selects the
matching built-in candidate and its saved camera and parameters. The benchmark
sets the iteration count from --iterations (default 64), including for a saved
view. --help lists option bounds. Results are overwritten at the selected output
path. Preserve output files when comparing builds or thread counts.

The benchmark uses the CPU double-precision per-pixel color evaluator, one
sample per pixel and the reusable CPU worker pool. It reports wall-clock median,
p95, minimum, maximum, actual thread count and a deterministic pixel hash. Scene
construction, hash calculation, output writing and exposure adjustment are
outside timed regions. It is a kernel benchmark: it does not measure GPU work,
rendering via the native D3D backend, previews, input latency, full image export,
cancellation, cold shader compilation or an actual user session. A candidate's
GUI backend and result can therefore differ. Percentiles from the short default
run are illustrative; use more repetitions and the same view, dimensions,
iteration count and machine for comparisons.
