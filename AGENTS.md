# Native C migration

Use native C and its standard library for host code, tests and tools. Write numerical operators with explicit scalar arithmetic and basic math functions. Keep the CPU implementation independently runnable. Use Windows APIs for platform services such as worker threads and timing.

Use AMD HIP as the GPU computing foundation. Keep the device kernel to plain data, arithmetic and indexing. Put code-object compilation, memory transfers, launch and synchronization at the host/device boundary, using the AMD C interfaces directly. Keep Python, framework wrappers and third-party numerical packages out of the computation.

Keep the evaluator in `logic/` independent of device, rendering and control state. The default build enables only `logic/`. The explicit render benchmark may compute offscreen frames. Keep slider input, display windows and audio off until requested.

Keep the sample pattern and numerical precision fixed. Use 512 × 512 in the windowed explorer. Default fullscreen puts a native square of up to 1080 × 1080 on the left and persistent controls on the right. Edge-to-edge fullscreen uses the monitor's entire physical raster. Exclude render quality and frame rate from slider and binding targets. Aim for 400 FPS (2.50 ms per completed frame). Report deadline misses at the selected settings. Preserve the requested model depth and arithmetic when optimizing.

Use the algebraic kick and its analytic derivative directly. Keep numerical integration and quadrature out of the operator and control maps. Preserve exactly representable settings across navigation and mode changes. Document rounding when a mathematical result needs a finite representation.

## Live candidate reviews

During an active Codex review, present five structurally different candidates by default, in order, one at a time. Follow the user's requested count when they choose another batch size. Choose distinct mathematical constructions for the batch. Give the user a Next button and finish on the last candidate. Reduce its operator to native scalar arithmetic and verify the full-resolution image and the 2.50 ms synchronized frame budget. Open the candidate fullscreen on Desktop 2 as soon as it is ready.

For a Codex-led launch, set `QFT_REVIEW_PROMPT=0` for the renderer child and follow that particular process and presentation ID until the renderer closes. When the batch closes, read the B-Tier texts for the visited items and ask the user for their subjective impression and next instruction in chat. Report first-to-last slider intervals when available. Wait for their direction before opening another batch. Keep this workflow attached to the active Codex conversation. Independent launches use the native post-close question.

For seeded candidates, Reseed draws a new instance while keeping the controls and transport state. Preserve each 64-bit seed in the snapshot and each reseed in the presentation history.

Keep the presentation ID and candidate revision with every saved mark. The B-Tier text records presentation state, its own marks, and slider input timing. Keep personal feedback and review data local until the user requests publication.

## Runner freezes

A request to freeze the current runner authorizes publishing a new snapshot branch on `origin`. Assign the number automatically. Read local branch names and the current branch names from `git ls-remote --heads origin`. Among names matching `^freeze_([0-9]+)$`, take the highest decimal number and add one. Start at `freeze_01` and use at least two digits.

Point the new branch at the verified runner commit. Push that single branch with a lease requiring its remote ref to be absent. If another freeze takes the number first, check the branch names again and allocate the next number. Verify the published commit ID against the local snapshot. Keep each published freeze at its original commit and continue development on the working branch.
