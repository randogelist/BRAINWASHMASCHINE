# Interactive verified-step Windows preview

Revision: zeta-interactive-preview-v1. Scope: optional native Windows diagnostic preview, using the existing C17 reference generator, the exact RGB565 transport, revision transactions, verified GPU sources and immutable publication mailbox. Source prepared; native build, execution, visual review and production admission are pending. This is not the active explorer or an active Codex review.

## 1. Ownership and the revision gate

A dedicated Windows worker owns the GPU module, stream, both canonical banks, both device source slots and their verified shadows. A separate UI thread owns the window, GDI rendering and the sole display lease. The three display banks remain allocated until the worker has retired and the window is destroyed. The producer's pending frame is not visible to the reader.

The UI remembers the metadata of the last successfully completed GDI paint and the corresponding viewport. For a command expressed against a displayed revision \(r_p\), require
\[
(r_p,t_p,b_p)=(r_c,t_c,b_c)
\]
where the right-hand side is the worker's latest committed-ready descriptor, and require no other request in flight. The gate is protected by a Windows SRWLOCK. A worker command includes the exact base revision, requested controls and the optional edit. No busy or stale edit is silently queued, replayed or reinterpreted. The UI presents a rejection notice; the worker independently checks the base revision. Only a successfully verified next frame advances the committed descriptor.

The three stages obey \(r_{\rm painted}\leq r_{\rm committed}\leq r_{\rm issued}\) once a painted revision exists. This is a statement about revisions and successful GDI paint operations, not display scanout or physical monitor visibility.

## 2. Controls

The preview starts paused at tick 0 and bend numerator +256, with a session-fixed red-channel protection mask 0xf800. Controls are keyboard-driven:
- Left / Right: step time by -8 / +8 ticks, modulo 1024.
- Up / Down: change bend numerator by +16 / -16, clamped to [-256,256].
- Space: toggle automatic stepping. A 50 ms local Windows timer requests the next step only when a verified frame is ready and painted. Slow verification slows the sequence rather than skipping or accumulating requests. This is not a real-time clock guarantee or a 400 FPS scheduler.
- Home: return to tick 0, keeping bend.
- Click within the displayed square: XOR mask 0x001f (all five blue bits) at the deterministically mapped source-grid cell. Red-channel bits are protected. The mapping is floor(relative view coordinate * 1080 / displayed side); it is a defined interaction mapping, not a claim about GDI's actual downsampling sample selection.
- U: undo the most recent committed pixel edit using its saved canonical index and mask, even after time/bend changes. This is one-level undo, not a durable journal.
- Escape / window close: stop accepting requests and retire the worker before freeing memory. A genuine driver hang is not silently terminated or reset.

The preview uses a 512 x 512 presentation square when the client has sufficient space. Smaller clients scale it down without changing the underlying 1080 x 1080 word field. A resize invalidates the painted-coordinate gate until repaint. GDI reads the exact top-down 16-bit BI_BITFIELDS RGB565 snapshot with explicit channel masks. The lease is retained through the DIB call and GDI flush. The viewport and revision metadata are recorded after successful paint. The monitor may display a converted/scaled representation; only the internal word field carries the exact transport guarantee.

## 3. Verified-step path, not production timing

The producer uses the existing checked staged-source upload, source readback, full inverse-index comparison and complete frame-word comparison before copying the verified result into the reserved display bank and committing. Every step runs the full diagnostic parity path; this is intentionally not the optimized transport-only benchmark. Runtime or unexpected parity failures stop the producer, leaving the last good display snapshot available until close. On close the worker is signaled and joined before shared memory is freed. The window does not retry/reset device failures or change services.

For each committed step, the native program logs the exact revision, tick, bend, changed source words and elapsed verified-stage-through-commit time, including diagnostic comparisons. It explicitly reports whether this elapsed verification path exceeded 2.50 ms. It excludes user-input delay, timer scheduling, GDI painting and display scanout, so even a future successful preview does not demonstrate the full interactive 400 FPS requirement. The existing transport benchmark remains independent.

## 4. Explicit Windows invocation

From an updated BRAINWASHMASCHINE checkout:

~~~powershell
.\candidates\zeta-fractal-generators\preview_zeta.cmd 01
~~~

Accepts candidate IDs 01-06 and 08-14 (default 01). The command creates a fresh work directory, builds the RGB565 reference and a separate preview executable, generates the complete depth-nine reference batch at tick 0, then opens only the selected baseline in the diagnostic preview. It retains all source exports, build diagnostics and session logs. Initial GPU source/index/frame verification is required before the first image is published. If any build, generation, initialization or verification check fails, no fallback renderer is launched. The executable's preview option is compiled only with ZETA_INTERACTIVE_PREVIEW. Ordinary headless work checks remain available without GDI linkage. No window is launched merely by publishing these files.

## 5. Evidence boundary

The source connects the existing arithmetic transport to a native window and independent producer thread; it has not been built or executed on the intended Windows/AMD host. The initial geometric raster remains the earlier deterministic one-pixel reference rather than the artistic SVG/AI image. Native preview startup, GDI painting, UI ownership interleavings, actual control handling, real visual review, earlier thirteen-geometry GPU parity and performance admission, and full interactive timing all remain unverified. The preview does not implement the production explorer's slider, candidate-mark, audio, fullscreen, five-candidate review or feedback workflow. The active catalogue, provider pin, frozen runner, caches and services are unchanged.

## 6. Separate resident-source fast-view work check

[FAST_VIEW.md](FAST_VIEW.md) specifies the no-copy view-only transition, direct readback into pinned immutable display banks and the sampled headless verification-through-publication benchmark. It is an opt-in work check; the interactive diagnostic preview still uses the original full verification path. Native execution and the production admission gates remain pending.
