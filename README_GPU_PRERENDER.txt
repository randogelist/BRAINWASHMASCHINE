FRAKTALFAKTUR GPU CIRCULAR PRERENDER -- 326 CANDIDATES

Entries 247-326 (the NSE-B, crossed-shear and broad complex maps) may prerender their circular
trajectory into GPU-resident frames. Audio capture, analysis, circle phase,
slider logic and generation of the frames stay on CPU. The GPU stores the
finished frames and presents the selected texture. This is not GPU fractal
computation, and the full trajectory can take considerable CPU time to build.

HOW TO USE
1. Run run.cmd and select a supported candidate, catalogue entries 247-326.
2. Press U, switch to the Circle page, and choose the c or slider-circle mode.
3. Press C RUN, then PREREND. Optional A START enables audio speed modulation.
4. Wait for the construction progress to finish. UNLOCK releases the cache.
   Frequency and audio depth can change without rebuilding. Changes to the
   scene or path invalidate the cached frames.

CONFIGURATION (set before calling run.cmd)
  FRAKTAL_GPU_CACHE_GB      decimal GB budget; default 12; maximum 12; 0 disables
  FRAKTAL_GPU_CACHE_FRAMES  optional frame-count cap; default automatic;
                            maximum 65536

For example, in Windows CMD:
  set "FRAKTAL_GPU_CACHE_GB=12"
  set "FRAKTAL_GPU_CACHE_FRAMES="
  call run.cmd

PREREND automatically plans as many frames as the budget, available memory,
resolution, headroom, and 65536-frame safety cap allow. This may mean thousands
of CPU-rendered frames and a long construction time; use UNLOCK to cancel.
An explicitly set FRAKTAL_GPU_CACHE_FRAMES can limit that count.

12 GB means 12,000,000,000 bytes. This is a planning ceiling, not an instruction
to reserve it all. The planner retains headroom for presentation resources and
adapter availability. If Windows cannot report an adapter budget, it uses a
conservative 256 MiB bound. Driver allocations and actual hardware residency
are not under exact application control. The achievable slot count depends on
the canvas resolution, memory alignment, driver overhead and allocation success. Texture
pixels are not duplicated as a 12 GB system-RAM frame cache; state metadata
remains on the CPU and a displayed frame can be read back for a screenshot.

GPU cache initialization failure uses the prior CPU cache (up to 128 frames,
256 MiB). Failure during upload or GPU playback cancels the GPU cache and
returns to live CPU rendering; press PREREND again to build another cache.
All other candidates continue to use the prior CPU prerender cache.

Playback selects the nearest precomputed circle phase. GPU-cache playback
requests a nominal 16 ms control timer; actual updates depend on Windows,
display refresh and machine load. More cached samples do not guarantee each
will be displayed, especially at higher rotational frequencies.

The actual Windows compiler, GPU device, D3D/GDI composition, live audio and
native UI have not been tested in the Linux verification environment. If the
Windows build fails, send build.log. The new maps remain numerical exploratory
portraits; they do not establish an NSE theorem or counterexample.
