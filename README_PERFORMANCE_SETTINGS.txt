FRAKTALFAKTUR -- PERFORMANCE INPUTS
RELEASE=QFT_STRUCTURE_NATIVE_v0_3_28

Run edit_performance.cmd, or open performance.cfg in a text editor. Change the
value to the right of =, save, then restart run.cmd. F9 or the visible profile
button changes the active session only. The file is parsed as data and is never
executed as a command.

INPUTS
  backend            auto | cpu                       global
  threads            auto | 1..256                    CPU worker ceiling
  max_render         off | on                         Responsive | Max
  refine             default | fast | direct          refinement passes
  interaction        coarse | coalesced | latest      interaction policy
  preview_device     auto | cpu | gpu                 RH preview only
  rh_backend         auto | cpu | gpu                 RH rendering only
  gpu_schedule       legacy | adaptive                RH GPU only
  gpu_batch_ms       >0 and <=100                     RH GPU only
  gpu_wait           responsive | legacy-sleep        RH GPU only
  gpu_wait_ms        0.25..0.50                       RH GPU only
  gpu_min_pixels     32..65536                        RH GPU only
  gpu_batch_pixels   0 or 32..65536                   RH GPU; 0 = auto
  stable_curvature   on | off                         RH GPU only
  rh_colour_cache    on | off                         RH GPU only

PACKAGED_PROFILE
  backend=auto
  threads=auto
  max_render=on
  gpu_schedule=adaptive
  gpu_batch_ms=8
  gpu_min_pixels=2048

MAX_PROFILE
  CPU_DISCOVERY=all active logical processors across Windows processor groups
  AUTO_CPU_BUDGET=min(256,active logical processors)
  EXPLICIT_CPU_BUDGET=threads=1..256 remains authoritative
  PROCESS_POLICY=ABOVE_NORMAL; no HIGH or REALTIME priority
  THREAD_PLACEMENT=ideal-processor hints; no hard affinity
  LIVE_PASSES=one full-resolution stride-1 frame
  GPU_DISPATCH=128-row batches for generic D3D11 fields
  BACKGROUND_PREPARATION=RH and isolated QFT GPU admission may execute concurrently
  QFT_TRAJECTORIES=full useful CPU budget; bounded by independent particle chunks
  PRERENDER=up to32 outer frame jobs, bounded to256MiB in-flight image storage
  INNER_BATCH_THREADS=partition the same total CPU budget; no deliberate oversubscription

RESPONSIVE_PROFILE
  Existing progressive previews, smaller GPU strips, eight-worker QFT trajectory
  cap, and existing automatic family-specific CPU budgets are retained.

NUMERICAL_CONTRACT
  Max changes scheduling only. Mathematical parameters, binary64 CPU formulas,
  D3D11 shader arithmetic, precision gates, sampled parity gates, cancellation,
  stale-frame rejection, export dimensions, and cache identities remain intact.
  CPU and GPU pixels are not mixed inside one completed frame.

The startup log prints the effective values. Precedence is built-in defaults,
then performance.cfg, then FRAKTAL_THREADS, then explicit command-line options.
Use --threads-auto, --max-render, --responsive-render, --auto-backend, or --cpu
for direct overrides. F9 does not rewrite performance.cfg or saved views.

For an alternate file: run.cmd --settings "C:\path\my-performance.cfg"
To omit the file: run.cmd --no-settings
Unknown keys, duplicates, malformed values, and thread values outside 1..256
produce a file-and-line diagnostic. Bundled build self-tests do not inherit the
editable performance file.

A renderer can expose less parallel work than the machine contains. CPU-only
QFT-GR views use all useful CPU workers in Max; GPU-admitted views use the GPU
while CPU-side preparation, control, readback, and required precision repair
remain available. Resource saturation is therefore workload-dependent.
