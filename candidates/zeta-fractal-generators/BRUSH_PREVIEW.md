# Interactive reversible brush preview

Revision: zeta-brush-preview-v1. Scope: a separate opt-in mode of the existing verified-step native Windows preview. Connects deterministic mouse stroke coverage, sparse canonical brush transactions and the optional packed-pair HIP repair path. Native compilation, execution, visual review and performance remain unverified. No active explorer/catalogue integration or actual window launch follows from this source publication.

## 1. Discrete stroke arithmetic

A stroke is an ordered sequence of received pointer samples in the fixed painted viewport of revision r. Map each sample to an integer row/column in the 1080 x 1080 screen using the existing floor(relative coordinate * 1080 / viewport dimension) rule. Between adjacent samples use the deterministic integer Bresenham center path, including endpoints. At each center include the closed discrete disk of radius rho:
\[
S_{\Gamma,\rho}=\bigcup_{p\in\Gamma}\{p+(u,v):u^2+v^2\leq\rho^2\}\cap G_{\rm screen}.
\]
Coverage clips at the displayed square's edges and does not wrap across them. The dynamical permutation itself retains its original torus convention. Distinct sample paths can produce distinct coverages; neither real-time pointer sampling independence nor continuous-curve raster equivalence is claimed.

The stroke is a set union rather than repeated XOR of samples. The C17 rasterizer retains a 145800-byte coverage bitset and a list of unique displayed pixel records. A revisited pixel is not added twice. Each covered pixel is toggled once by the fixed mask 0x001f (five blue bits), preserving the session-fixed red mask 0xf800. Separate committed strokes still combine by XOR. The old revision's permutation gives the canonical intervention
\[
A[k]=m\,1_{\{P_{a_r}(k)\in S_{\Gamma,\rho}\}}.
\]
At any later setting the exact same retained canonical field reverses its contribution by XOR. No original screen coordinate is reinterpreted at a later time.

[zeta_stroke.h](zeta_stroke.h) implements disk union, segment extension, fixed capacity and cancellation. The 4096-record limit from the sparse brush planner remains unchanged. Overflow rejects the entire stroke; it never submits a partial brush. This is a deliberate bounded diagnostic design, not an unrestricted painting engine. For an interior horizontal segment of L unit steps, the disk-union size is the number of integer sites of the initial disk plus L(2rho+1). The test fixtures include the interior disk counts 13, 49, 197 for radii 2, 4, 8, the radius-two corner count 6, and the length-ten radius-two interior segment count 63.

## 2. UI ownership and gesture semantics

The separate --brush-preview mode uses the existing 512 x 512 maximum windowed presentation, the full 1080 x 1080 RGB565 backing image, and its three immutable display banks. The display/UI thread records stroke data; the producer owns all canonical state and native HIP resources.

A stroke may start only if a completed GDI paint has the latest committed-ready revision and control metadata. Record that metadata and viewport, stop automatic play, and capture the mouse. Drag samples extend the coverage. A mouse release inside the unchanged viewport submits the complete unique set in one revision-bound command. A changed viewport, leaving the image, losing capture, cancellation, capacity overflow or stale revision rejects the entire stroke; no partial writes or deferred replay. During capture other controls are blocked, except Escape cancels. No speculative pixels are painted during the drag. The resulting image appears only after the verified transaction publishes.

The UI accepts these controls in brush mode:

- Left/Right: step clock by 8 ticks; Up/Down: change curvature numerator by 16, clamped to the original bounds.
- Space: play/pause the existing diagnostic stepping loop; drawing pauses playback.
- Home: neutral time.
- 1/2/3: choose radius 2/4/8 in the source screen grid. Default radius 4.
- Left mouse click or drag and release: commit one brush stroke.
- U / R: undo / redo retained committed brushes using normalized canonical records, even after view changes. The session-local history retains up to 32 entries; new committed strokes discard the redo branch. See [BRUSH_HISTORY.md](BRUSH_HISTORY.md).
- Escape: cancel a recording stroke; otherwise close the preview.

A pointer event maps to the defined full-grid interaction cell, not a claim about the actual GDI downsample selection or physical monitor scanout. Radius controls do not change renderer quality or frame rate.

## 3. Verified packed producer

[zeta_brush_window.h](zeta_brush_window.h) provides a dedicated worker for brush mode. [zeta_verified_window.h](zeta_verified_window.h) binds the existing Windows window and command gate to this worker only when explicitly selected; the original single-pixel preview mode still uses its existing producer. The UI never reads the producer's transaction or device-source descriptors.

The brush worker initializes both device source banks and verifies the entire backing field, uses the mirrored host banks and sparse XOR debt, and applies the packed pair repair for nonempty repairs. Every requested view or brush step performs full source readback, full independent CPU/GPU coordinate-index comparison and complete frame-word comparison before publication. The GPU frame is read into the producer's existing pinned staging buffer; after retirement it is copied to the reserved ordinary host display bank and compared again. This deliberate diagnostic copy keeps the UI-owned display banks independent from GPU resources during worker shutdown. It is not the direct pinned-output timed benchmark.

Commit uses the exact reserved token, and only the single producer reconciles touched host words and source-bank ownership before marking the next request ready. Canonical undo/redo retains the bounded history of normalized committed edit lists, never the displayed input coordinates. Runtime or unexpected parity failure stops the worker and leaves the last published display snapshot intact. There is no automatic fallback or retry. All device work must retire before resources can be reused; a genuinely unretired driver is not silently reset.

The worker logs revision, controls, net edit words, required repair words, packed records, upload bytes and elapsed verified-stage-through-commit time for each step. These times include diagnostic checks and exclude UI painting and display scanout. The real 2.50 ms admission requirement remains pending; this diagnostic mode does not imply a performance pass.

## 4. Native source and prepared tests

The separate CPU regression [test_zeta_stroke.c](test_zeta_stroke.c) checks the disk counts, horizontal and diagonal segments, revisits, clipping, cancellation, overflow, uniqueness of the bitset/list, exact pullback and full backing-field restoration after changing settings. It is a prepared test, not a native execution result. The corresponding independent native test launcher is test_zeta_stroke.cmd.

From the updated BRAINWASHMASCHINE Windows checkout the interactive brush preview is explicitly invoked by:

~~~powershell
.\candidates\zeta-fractal-generators\preview_zeta_brush.cmd 01
~~~

Accepts candidate IDs 01-06 or 08-14 (default 01). The command builds the existing native reference exporter and opt-in preview executable, generates a fresh depth-nine reference batch at neutral time, and opens the selected baseline only through the verified packed-brush path. Build logs, generated images and session diagnostics are retained in a fresh directory. It does not open a window merely by source publication. No audio, slider workflow, fullscreen candidate review, feedback collection or active catalogue change is added.

## 5. Evidence boundary

The stroke union, canonical XOR undo, previously derived sparse replica-debt identity and packed-pair repair law establish the mathematical model. The new implementation and native regressions are source-prepared and statically inspected only. Actual native compilation, execution, mouse/GDI behavior, GPU repair validation, full-resolution interactive timing and the earlier thirteen-geometry admission checks remain pending. A future successful preview session does not itself constitute a 400 FPS pass. No provider pin, service, cache, active catalogue or frozen runner was changed.

## 6. Bounded canonical history

[BRUSH_HISTORY.md](BRUSH_HISTORY.md) specifies revision-bound 32-entry undo/redo, branch truncation, non-mutating aborts and ring eviction. The independent CPU regression and native brush preview integration are prepared; actual execution is pending.

## 7. Checkpoint save and restore

[CHECKPOINT_FILES.md](CHECKPOINT_FILES.md) extends the optional preview with S to save a verified idle state and an explicit .zck path argument to the existing launcher for fresh-session restoration. It preserves prior files and starts a newly verified device session; native execution remains pending.
