#pragma once
/*
WORKFLOW[WF00] FRAKTALFAKTUR / RUNNER_WORKFLOW / CLOWN_441_v1_0_0

ENTRY_POINT: read this file before modifying the runner.
CURRENT_STATE:
  - 441 entries: prior391 and CLOWNFIESTA round3 50.
    New displays392..441, drivers391..440, family25, generations374..423.
    Contracts workflow/cf3_contracts.hpp; sources cf3_a,b,c,d and cf3_fifty.
    Prior 391 entries remain as follows:
    Previous displays362..391; drivers361..390; generations344..373; family25.
    Contracts: workflow/cf2_contracts.hpp; sources src/cf2_a.hpp, cf2_b.hpp,
    cf2_c.hpp, cf2_thirty.hpp. Read specs for exact roles and defaults.
    A_DAGGER_FIVE displays357..361; drivers356..360; family25;
    generations339..343; IDs extra_356..extra_360.
  - Historical base release CLOWNFIESTA_356_v1_0_0 introduced displays327..356,
    drivers326..355, family25/generations309..338. Those30 maps remain unchanged.
  - The v0.1.0 guidance and v0.2.0 control, worker-dispatch, diagnostics and build
    improvements remain. adjustments_v0_2_0.hpp records that historical326 revision.
  - Preserved A_DAGGER_FIVE contracts: workflow/a_dagger_five_contracts.hpp and
    README_A_DAGGER_FIVE.txt; exact source: src/a_dagger_five.hpp.
  - Preserved CLOWNFIESTA30 contracts: workflow/clown_contracts.hpp; exact sources:
    src/clown_a.hpp, src/clown_b.hpp, src/clown_c.hpp, src/clown_thirty.hpp.
  - workflow_check.cmd is a separate native catalogue-compatibility gate.
  - candidate.template.hpp.in is deliberately inactive and incomplete.
  - Descriptor-generated controls, generalized atomic transactions, C++ module-level
    incremental builds and generalized GPU backends remain TARGETS, not live APIs.
  - Legacy evaluator arithmetic, primary control layout, preview scheduling and
    shader-cache/precision gates remain. The appended115 use CPU double; existing GPU
    resident-frame playback remains available. No new live GPU compute is admitted.
    Do not describe target APIs as implemented.

NAVIGATION: search source for WORKFLOW[WFxx]; symbols, not line numbers, are anchors.
  WF01 identity / catalogue: src/catalogue.hpp, src/frk_extra_catalogue.hpp,
       src/frk_extra_math.hpp
  WF02 parameter/default/view contract: src/a48_spec.hpp, src/amp_core.hpp,
       src/clown_thirty.hpp, src/a_dagger_five.hpp, src/cf2_thirty.hpp,
       workflow/cf2_contracts.hpp, workflow/cf3_contracts.hpp, src/cf3_fifty.hpp,
       workflow/clown_contracts.hpp, workflow/a_dagger_five_contracts.hpp
  WF03 mathematical evaluator / preparation: src/frk_extra_math.hpp, src/amp_core.hpp,
       src/clown_a.hpp, src/clown_b.hpp, src/clown_c.hpp, src/a_dagger_five.hpp
  WF04 controls / audio / circular axes: src/amp_native.cpp
  WF05 trajectory / cache / resource ownership: src/amp_native.cpp,
       src/prerender_batch.hpp, src/gpu_cache_plan.hpp,
       src/gpu_frame_presenter.hpp, src/exposure_frame_cache.hpp
  WF06 GPU capability / precision / compilation: src/amp_gpu.hpp,
       src/shader_cache.hpp, src/gpu_frame_presenter.hpp
  WF07 build / publish: build.cmd, run.cmd, workflow_check.cmd
       build_tools/prepare.cmd, build_tools/audio.cmd, build_tools/cache.cpp
  WF08 admission / validation: workflow/check.cpp, src/frk_extra_tests.hpp,
       src/amp_native.cpp, src/catalogue_benchmark.cpp

WORK_ORDER: establish baseline -> state contract -> implement one boundary ->
            validate -> package with precise evidence.

0. BASELINE AND SCOPE
   Run workflow_check.cmd from the extracted package. Save its named failures.
   For workflow/control/build work, the exact441 gate must continue to pass.
   The frozen326 TSV retains ID, order, title, family and generation byte-for-byte.
   The release gate additionally pins the next115 IDs/order/family/generation;
   their titles must be valid but are not pinned by the legacy TSV.
   For a later task explicitly adding candidates, --allow-append permits a total
   >=441 while preserving these contracts. It does not establish mathematical
   correctness, default compatibility, valid parameter routing or GPU support.
   Never rewrite legacy_catalogue.tsv to silence a failure. An intentional legacy
   compatibility change needs its own migration, evidence and baseline revision.
   Preserve a clean pre-change package for arithmetic / view / image comparisons.

1. WF01 / DECLARE IDENTITY BEFORE REGISTRATION
   Record stable candidate ID, legacy display/driver/family/generation mapping,
   mathematical revision and parameter-schema revision. A display index is not a
   universal ID; driver, generation and one-based display numbers differ here.
   Current registration still spans multiple legacy tables and dispatch ranges.
   Use their WF01 anchors; a new file alone does not register a working candidate.
   Preserved CFk mapping, k=1..30: display326+k; driver325+k; family25;
   generation308+k; stable ID extra_<driver>.
   A_DAGGER_FIVE k=1..5: display356+k; driver355+k; family25;
   generation338+k; stable ID extra_<driver>. broad_count includes the preceding
   thirty modes, CLOWNFIESTA30, A_DAGGER_FIVE5 and round2 30.
   Round2 k=1..30: display361+k, driver360+k, family25, generation343+k.
   Round3 k=1..50: display391+k, driver390+k, family25, generation373+k.
   Framework migration target: one descriptor feeds catalogue/default/validation
   adapters. Introduce adapters over existing fields first; migrate one family at
   a time. Preserve existing evaluator bodies while changing their registration.

2. WF02 / DECLARE EVERY PARAMETER SEMANTICALLY
   Required fields: stable key; role; real/integer/enum/complex-component type;
   default; hard domain; UI range; encoding/decoding; quantization; wheel step;
   formatting; primary slot; plane visibility; audio and circle eligibility;
   preparation/orbit/paint/trajectory/compile dependencies.
   Hard domain and slider range can differ. Existing view loads may accept values
   beyond slider ranges. Do not silently clamp old saved views to new UI bounds.
   State.c, alpha, seed and spectralD have family-specific meanings. Preserve
   adapters rather than interpreting a storage field name as its mathematical role.
   Declare plane semantics: pixel -> seed or parameter; selected value -> role;
   all companion-state initial conditions; camera and preset behavior.
   CLOWNFIESTA domains/roles are recorded in clown_contracts.hpp. CF13 is dynamic
   only; CF09 m is integer. Native controls quantize m; saved views reject fractions;
   the direct preparation API range-checks and lrounds once. Do not silently turn
   this established distinction into a new invalid-input policy.
   A_DAGGER_FIVE uses lambda and lambda_star in [0,.5], with delta=lambda-lambda_star.
   These are normal-form parameters, not relaxation controls. Gamma is the selected
   complex c in the dynamic plane and the pixel in the parameter plane; the latter
   uses z0=.37+.19i. Exact domains and fixed constants are in its contract document.
   Preserve versions 1..18 of existing views and their validation. A named-param
   format requires a new version and explicit legacy conversion, not reinterpretation.

3. WF03 / IMPLEMENT THE SCOPED MATHEMATICS
   Record the exact update, initialization, domain, branch convention, pole policy,
   bailout, convergence/residual thresholds and returned classification.
   Distinguish algebraic identity, proposed finite map and numerical fractal screen.
   A successful render or parity hash does not prove fractality or an NSE theorem.
   Memory/parity/sheet models need complete deterministic initial state. Do not
   force nonholomorphic maps into analytic-derivative assumptions or direct fields
   into an escape loop. Preserve established stop-test and arithmetic ordering.
   Precompute scene constants before pixel loops. Keep model/state types concrete
   inside the loop. Future dispatch belongs at tile/batch boundaries; no virtual
   step, dictionary lookup, allocation or string dispatch per iteration.
   Existing optimized evaluate/evaluatePrepared bodies may be wrapped unchanged.
   CLOWNFIESTA preparation caches only the selected group's constants. CF16/26/27 memory
   and CF30 parity reset for every pixel/evaluation; independent trajectory frames
   do not inherit prior orbits. Accepted final-budget steps also receive escape
   checks. Nonfinite bailout handling and companion-state checks are explicit.
   The A_DAGGER_FIVE inertial map resets companion coordinate w0=0 per pixel and validates the
   complete state on return. Its Joukowski map excludes z=0 even after algebraic
   rational cancellation. Preserve these explicit domain/state contracts.

4. WF04 / ROUTE ADJUSTMENTS CONSISTENTLY
   Current seams: sliders -> enabled -> value/label -> setValue -> wheel;
   defaults/presets/view validation; audio target; circular target and paired axes.
   All of these must agree until descriptor adapters actually replace them.
   Preserve primary layout, gestures, current circle starting point, deadband,
   submission cadence and preview scheduler. Put extra controls in an advanced area.
   Existing extra-mode/exposure setters now share native_control_updates.hpp for
   finite validation, transform/quantization and signed-zero-aware canonical equality.
   FeffA order wheel steps are corrected. General transaction target remains:
   decode -> validate -> quantize -> coupled validation ->
   compare canonical values -> atomic commit -> one classified request.
   Ordinary canonical no-ops do not request rendering. Explicit audioCacheInternal
   prerender slots still require a frame even at the unchanged base value; preserve
   that exception. Paired circle coordinates commit
   together or roll back. Integer targets need discrete audio policy and correct
   wheel steps; continuous circles require declared continuous axes and valid paths.
   Preserve manual clamp vs strict-load behavior and circle re-anchoring/cancellation.
   New strength names/ranges use shared CLOWNFIESTA helpers. CF09 integer display
   and whole-number wheel steps remain; unused auxiliary controls are disabled.
   The former A_DAGGER gamma label remains scoped to its ten legacy modes.

5. WF05 / DEFINE CACHE DEPENDENCIES AND TRAJECTORY STATE
   Candidate identity/revision, numerical backend, precision, initialization,
   mathematical params, branch/pole/stop policy, camera/plane, sampling and baked
   paint affect cache identity as applicable. Serialize fields explicitly, not raw
   struct padding. Preserve signed zero where branch semantics distinguish it.
   Undeclared dependencies invalidate conservatively; cancellation epochs are not
   persistent semantic cache identities. Never admit stale frames by revision alone.
   Target sampler: sampleTrajectory(baseSnapshot, index, count) -> immutable snapshot.
   Current code uses shared-state capture; do not bypass its rollback/guards until
   the replacement is validated. Cross-frame history requires reset/checkpoint state;
   per-pixel memory with fixed initialization can still be independently prerendered.
   Audio speed changes may reuse a fixed path; path/axes/domain changes cannot.
   Final BGRA includes paint. Palette/exposure reuse needs sufficient stored data
   or an explicit repaint stage; the existing exposure cache is a narrower contract.
   Single-worker pool stages now directly invoke work under the existing owner lock,
   leaving retained helper threads asleep. Preserve exceptions and pool reuse.
   Retain bounded queues, worker-local renderers, cancellation-before-join, UI upload
   limits and CPU thread partitioning. 12 GB is a ceiling, not guaranteed allocation;
   adapter budget, headroom and allocation failure remain authoritative.
   Appended35 circular trajectories use the existing broad-family dispatch, CPU-double
   frame generation and GPU-resident presentation capability checks. Backend state
   resets and mathematical path inputs are part of the frame-cache contract.

6. WF06 / ADMIT EACH GPU BACKEND SEPARATELY
   GPU frame residency is not GPU fractal computation. Current circular prerender
   computes CPU double frames. Selected NSE-B live shaders have explicit FP32 gates;
   registration alone must not override those gates or advertise GPU computation.
   Preserve asynchronous preparation, context ownership, full shader-cache identity,
   D3D validation and CPU fallback. Report actual backend and unavailable vs failure.
   GPU admission needs independent CPU reference checks, singularity/threshold cases
   and a stated tolerance. Cross-device or cross-precision bit hashes are not assumed.
   A direct compute->resident-frame path requires compatible device/resource ownership;
   current live compute/readback and presentation devices are distinct paths.

7. WF07 / REUSE BUILD PARTS WITHOUT CHANGING NUMERICS
   The launcher reuses a validated complete executable under project-content and
   compiler-selection/component/version/ISA/environment keys. Audio C objects use
   exact preprocessed-input keys plus one compiler-only snapshot per build; a C++-
   only edit does not invalidate audio objects. Changed C++ still rebuilds the
   monolithic runner. SHA-256 receipts also verify published executable/object bytes.
   The helper bootstraps only when its source/compiler snapshots or reported
   toolchain information change; unchanged launches do not compile it repeatedly.
   External C++ SDK-header or static/import-library-only updates are outside the
   automatic key scope: force build.cmd. Do not claim full external dependency tracking.
   The standalone workflow checker is NOT an incremental runner build.
   Future partition: stable engine/audio objects + candidate-family objects + registry.
   Inline orbit kernels within their module. Track dependency files and toolchain,
   target/ISA, flags, macros, system-header identity and dependency contents.
   Keep native Windows g++, C++17, existing compiler override and one run.cmd entry.
   Preserve floating-point flags; do not introduce fast-math as an incidental refactor.
   Compile with bounded parallelism. Retain temporary executable -> CPU/GPU checks ->
   publish + success receipt. Failed compilation/tests must not launch a stale runner.
   Before/after tracked-input keys must match before publication. Existing GPU test
   exit2 means unavailable with CPU fallback; other nonzero test results fail.
   Benchmark tools should reuse the same math modules once this build boundary exists.

8. WF08 / RECORD EVIDENCE AT ITS ACTUAL SCOPE
   workflow_check.cmd: exact441 and the legacy/new identity scope above only.
   build.cmd: native compilation and existing mathematical/backend self-tests.
   Existing named suites: arithmetic, controls, exposure, audio, circle, batch and GPU.
   Add independent mathematical fixtures for new math, not an oracle copied from the
   implementation. Check boundary/pole/branch cases and full memory initialization.
   The extra integration suite retains25 downstream suites, including
   clown_a_tests, clown_b_tests, clown_c_tests and clown_controls_tests. New
   a_dagger_five_tests and a_dagger_five_controls_tests produce 27;
   cf2_a_tests, cf2_b_tests, cf2_c_tests, cf2_control_tests make total31.
   cf3_a_tests, cf3_b_tests, cf3_c_tests, cf3_d_tests and cf3_control_tests
   raise the downstream total to36.
   EXTRA_CORE_TEST reports core checks; EXTRA_INTEGRATION_TEST follows all suites
   and reflects the combined result. Keep individual named failure records.
   Appended115 default-portrait checks use amp::defaults -> amp::scene -> amp::world with
   the actual camera, prepared params, iteration budget and bailout. The compact
   test still requires usable pixels and multiple colors; flat output is a failure.
   Existing legacy326 portrait fixtures remain unchanged.
   For descriptor migration: defaults, presets, legacy views, integer wheel behavior,
   canonical no-ops, atomic pairs, serial/pool parity and cache invalidation.
   For runtime changes: input->preview latency, cancellation, preparation, steady
   render, upload/playback and RAM/VRAM. The existing benchmark times prepared CPU
   kernels, so it cannot alone establish improved interaction latency.
   Compare exact hashes only under the same numerical/toolchain contract; separately
   report tolerance-based GPU checks. Use per-check failure names, not only aggregate
   PASS/FAIL. Report unrun native Windows and GPU validation explicitly.
   Portable tests and the historical comment audit are not Windows runtime tests.
   The full persistence fixtures still use shared temporary filenames. Do not run
   simultaneous copies of frk_extra_tests until that ownership is redesigned.

FUTURE ADDITION RECIPE (ONLY WHEN ADDITIONS ARE THE ASSIGNED TASK)
   Copy candidate.template.hpp.in -> implement an actual candidate module and tests.
   Complete every ADMISSION_REQUIRED field before registration.
   Follow current WF01..WF08 seams, or a genuinely implemented descriptor adapter.
   Run workflow_check.cmd --allow-append, build.cmd and the relevant runtime checks.
   Preserve the frozen326 prefix and all441 existing identity positions; supply
   the new entry count and exact validation scope. Add new release contracts without
   rewriting the old baseline. This workflow has not eliminated legacy registration
   edits or implemented the future descriptor framework.
*/
