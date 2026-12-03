FRAKTALFAKTUR QFT STRUCTURE NATIVE v0.3.28
FULL-SYSTEM UTILIZATION AMENDMENT

SCOPE
- Scheduling and resource discovery only.
- No finite-map, QFT, GR-inspired diagnostic, audio mapping, palette, export,
  persistence, or cache-identity formula is changed.

CPU
- Windows processor-group-aware active logical-processor discovery.
- Automatic Max worker budget min(256, active logical processors).
- Explicit limits 1..256 remain authoritative.
- Persistent render pools use bounded chunk claims and ideal-processor hints.
- Max applies ABOVE_NORMAL process/thread policy; HIGH and REALTIME are excluded.
- Quantum, spherical, spin, BKQR, RH repair, QFT field, and generic CPU paths
  accept the expanded budget where independent work exists.
- QFT trajectory evolution retains its historical <=8 Responsive policy and
  scales to the full useful chunk count in Max.

GPU
- Generic Max compute frames use 128-row D3D11 dispatch batches instead of
  Responsive 16-row strips, reducing host flushes without shader changes.
- During background startup, the independent RH and QFT GPU admission stacks
  may compile and validate concurrently on separate D3D11 devices.
- Existing device availability, float32 precision admission, parity rejection,
  CPU binary64 fallback, and device-removal handling remain authoritative.

PRERENDER
- Max mode permits up to 32 independent outer frame jobs.
- In-flight bitmap storage is bounded at 256 MiB.
- Inner renderer worker counts partition the same detected CPU budget; the
  scheduler does not intentionally multiply outer and inner budgets.

DEFAULT
- The packaged performance.cfg selects Max, automatic backend and threads,
  adaptive RH GPU scheduling, 8 ms target batches, and 2048 minimum pixels.
- F9 restores Responsive immediately for subsequent jobs.

NON-CLAIMS
- Full utilization is not guaranteed for small frames, serial formulas,
  memory-bound phases, CPU-only candidates, GPU-rejected states, or display
  synchronization intervals.
- One frame is never assembled from mixed CPU/GPU mathematical pixels.
