FRAKTALFAKTUR -- RESPONSIVE 246

V0_3_4_PROFILE_DEFAULT=Responsive;the behavior below remains the default
F9_OR_VISIBLE_PROFILE_BUTTON=toggle session Max/Responsive
MAX=full-resolution live jobs;available logical CPU workers capped256;explicit thread limit retained
PROFILE_TRANSITION=current job retains its captured profile;subsequent jobs use the selected profile
PREPARED_CACHES=retained;active circular batch keeps its partition until the next batch
STARTUP_PROFILE=performance.cfg max_render=off|on or --responsive-render|--max-render
PROFILE_DETAILS=README_PERFORMANCE_SETTINGS.txt

The interaction scheduler coalesces repeated drag, slider and wheel inputs
across the catalogue. A completed previous frame may remain visible during
refinement; selecting points, saving bitmaps and reading frame statistics
require a preview or full frame matching the current state. The settled full
resolution render is submitted after interaction ends. The status line shows
input-to-first-paint time when a matching frame has been displayed.

The interactive CPU and GPU renderer instances may retain up to three
unexposed frames within a 64 MiB cache per renderer. Compatible exposure-only
changes recolor the cached pixels rather than rerendering the candidate. The
cache compares state, camera, output dimensions, quality, backend and relevant
execution settings. High-quality exports use their own state snapshot and
dimensions. Multisample exports bypass the cache; a 1x1 HQ export can use it
only when the complete cache key matches.

The family-25 candidate parameters, A-profile cutoff and gauge amplitudes are
prepared once per scene rather than decoded for every sample. Mathematical
candidate definitions and exposure default remain unchanged. Previous saved
views remain supported. The native CPU/GPU device policy is retained.

Optional performance measurement: run_benchmark.cmd. See README_BENCHMARK.txt
for command options and scope: this is a CPU pixel-kernel benchmark, not a
measurement of GPU throughput or GUI input latency. The existing
run_engine.cmd provides a separate RH-focused engine probe.

Native Windows compilation, Direct3D execution and the visual interaction
have not been verified in the preparation environment. Your run.cmd performs
the native build and bundled self-tests on the target machine.
