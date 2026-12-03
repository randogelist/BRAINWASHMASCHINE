#pragma once
/*
WORKFLOW[WF00] RUNNER_ADJUSTMENTS=v0.2.0
CANDIDATE_ADDITIONS=0; CATALOGUE=326; EVALUATOR_ARITHMETIC=UNCHANGED

WF04 / PARAMETER ADJUSTMENTS
  Production helper: src/native_control_updates.hpp.
  Existing extra-mode and exposure controls normalize requested values before
  deciding to render. Exact stored-value no-ops preserve presets and cached frames.
  Signed-zero changes remain changes; no epsilon merges distinct mathematical inputs.
  Nonfinite setter input is rejected. FeffA generations126/127 step by one integer
  per normal wheel notch. Existing fractional-notch accumulation remains unchanged.
  Explicit prerender slots (audioCacheInternal) still materialize equal-valued frames.
  Atomic circle-pair commit/rollback and the final circle request remain authoritative.
  Tests: src/native_control_updates_tests.hpp; registered in native --self-test.
  This is a bounded shared setter helper, not a complete descriptor/transaction SDK.

WF05 / SERIAL DISPATCH
  src/render_workers.hpp invokes single-worker tasks directly while holding serial_.
  This avoids task erasure and waking existing helpers for work they cannot perform.
  Multiworker scheduling, exception propagation, cancellation policies and per-frame
  math are preserved. Tests cover reuse, transitions, exceptions and concurrent owners.
  Reproducible isolated benchmark: tests/render_worker_serial_benchmark.cpp.
  Scheduling nanoseconds are not render FPS or Windows measurements.

WF07 / BUILD REUSE
  Shared native compiler preparation and content/receipt helper live in build_tools/.
  Source edits are detected by contents rather than size/formatted timestamp alone.
  Compiler selection, driver/backend identity, reported version/target/native ISA and
  declared environment enter the key. An artifact receipt binds the key to output bytes.
  Each audio C source is preprocessed with its existing C11/O2 options; its exact input
  bytes and compiler/recipe identity govern reuse. No fast-math is introduced.
  Final C++ compilation remains monolithic. Native CPU/GPU self-tests and transactional
  publication remain required. A changed input during a build must prevent publication.
  LIMIT: arbitrary external C++ SDK-header/static-library-only changes are not fully
  tracked; run build.cmd to force the native rebuild after such an environment change.

WF08 / DIAGNOSTICS AND TOOLS
  frk_extra_tests.hpp retains all core fixtures and all 21 downstream suites.
  EXTRA_CORE_TEST reports the core; EXTRA_INTEGRATION_TEST is emitted after subsuites
  and reflects their combined result. Local counters do not remove shared temporary
  filenames: do not run simultaneous copies of the full persistence fixture suite.
  catalogue_benchmark.cpp derives its limits/help/progress from the live registry.
  The pinned workflow catalogue guard remains independent and still requires326.

VALIDATION_SCOPE
  See workflow/validation.log for executed portable checks and actual limitations.
  Do not promote Linux compilation or CPU parity into a Windows GPU validation claim.
  Existing historical release logs remain historical; they do not cover this revision.
*/
