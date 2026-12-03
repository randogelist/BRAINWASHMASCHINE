PARALLEL CIRCULAR PRERENDER -- CANDIDATES 247-326

Open a supported candidate, press U, choose Circle, then C RUN and PREREND.
Prerender uses a bounded batch of independent CPU frame renderers. Completed
frames are indexed and transferred to the GPU texture cache by the UI thread
while CPU workers can continue rendering other frames. If the GPU cache cannot
be initialized, batches build the previous bounded CPU cache instead.

For circular prerender, the CPU executes every fractal iteration and
color calculation. The GPU stores and presents frames; texture uploads and
CPU rendering can overlap in the software pipeline, but actual transfer
concurrency depends on the driver. Separately, the live preview for entries
247-254 has an experimental GPU compute path; see README_NSE_B_GPU_EXPERIMENT.txt.

At most eight frame workers are used, with each worker's internal row-render
threads dividing the configured CPU thread budget. The in-flight frame target
is 128 MiB, except that one single frame can exceed it. The fallback RAM cache
can additionally use up to 256 MiB. GPU texture caching uses the existing
automatic 12 GB planning ceiling, headroom, actual adapter limit, and the
65536-frame safety cap described in README_GPU_PRERENDER.txt.

V0_3_4_RENDER_PROFILE:
F9_OR_PROFILE_BUTTON=toggle Max/Responsive for the session
NEXT_BATCH=select worker budget from the current render profile
MAX_AUTO_BUDGET=available logical CPU workers capped256
EXPLICIT_THREADS=retain the configured1..256 limit
ACTIVE_BATCH=retain its existing worker/row partition until completion or cancellation
PREPARED_CACHE=retained across a profile toggle
DETAILS=README_PERFORMANCE_SETTINGS.txt

Press UNLOCK to cancel. Scene, dimension or circle changes cancel/invalidate
the current prerender. Construction of thousands of CPU frames can take a
long time, and no speedup is guaranteed: the prior single-frame renderer
already parallelized its rows across CPU cores. Measure on the target PC.

HISTORICAL_VALIDATION=earlier portable thread,indexing and pixel-parity records
CURRENT_V0_3_4_STATUS=STATIC_REVIEW_ONLY;compilation and runtime tests not executed
NATIVE_UI_D3D_AND_PERFORMANCE=not verified for the current release
BUILD_DIAGNOSTIC=build.log
