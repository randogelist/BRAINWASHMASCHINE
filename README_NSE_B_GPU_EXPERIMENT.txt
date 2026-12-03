NSE-B EXPERIMENTAL GPU PREVIEW -- CANDIDATES 247-256

Entries 247-254: after selection, the application builds a separate shader
for the selected candidate locally in a background compiler thread. CPU
rendering continues while compilation runs. Previously compiled bytecode can
be reused by the existing shader cache. The application shows the actual
CPU or Direct3D backend below the canvas.

The experimental shaders evaluate the fractal map in GPU float32 precision.
Before accepting each frame, the runner checks 81 selected pixels against
CPU double precision. It rejects a frame if more than 2% of these samples
differ by more than 8 values in any 8-bit channel, and re-renders on CPU.
This is a sampled diagnostic, NOT a proof that other pixels match. Fractal
boundaries and sensitive orbits may differ even when the test passes.
Deep zoom, unsupported devices, compilation or dispatch failures, and
rejected samples use CPU fallback. The last rejected scene is cached and a
short retry cooldown limits repeated GPU work; changing scene permits a later
retry after the cooldown.

Entries 255-256 (shifted Newton and Halley) stay CPU-only. Float32 emulation
showed substantial convergence differences at the 1e-9 residual threshold.
Their experimental shader sources are present but are not compiled or used.
All NSE-B HQ exports and circular prerender frame computation remain CPU
double precision; circular prerender can still store frames on the GPU.

run.cmd launches the normal catalogue. The existing performance settings
can force CPU. For an optional explicit device diagnostic, run
run_nse_gpu_benchmark.cmd. It writes nse_gpu_benchmark.csv with 8 candidates,
two planes each, backend, compile/CPU/GPU timing, and CPU-vs-GPU pixel error.
The diagnostic labels 255-256 CPU_SAFE_UNSUPPORTED and reports fallback or
excessive errors; this is not a mathematical certificate. GPU timing includes
full production rendering and readback, not only device compute time.

No actual Windows compiler, HLSL compiler, GPU device, driver, or GUI was
available in the development environment. Native shader compilation, actual
GPU dispatch, visual fidelity, responsiveness and speed must be tested on
the target PC. On a failure, send build.log or nse_gpu_benchmark.csv.
