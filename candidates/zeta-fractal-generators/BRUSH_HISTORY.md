# Bounded canonical brush history

Revision: zeta-history-v1. Scope: a 32-entry, session-local undo/redo journal for the optional verified packed-brush preview and a standalone C17 CPU regression. Native compilation and execution have not been observed. The active explorer and existing single-pixel diagnostic mode are unchanged.

## 1. Algebraic history

Let \(A_j\) be the normalized canonical XOR field of a committed nonzero stroke. Let \(F_*\) denote the conceptual backing field at the earliest retained undo boundary. With retained history length \(n\) and cursor \(h\) (\(0\le h\le n\)), the committed field and viewed image satisfy
\[
F_h=F_*\oplus\bigoplus_{j=1}^{h} A_j,\qquad
I_{a,h}=\mathcal U_a F_h .
\]
Undo applies \(A_h\) again and decreases \(h\); redo applies \(A_{h+1}\) and increases \(h\). This follows from the XOR involution. The stored coordinates are canonical, so changing time or bend does not alter any history record. Undo/redo alter the canonical field but retain the control setting requested by the current UI operation.

A new nonzero stroke after undo discards the unapplied suffix before appending its own record. No XOR reversal of the discarded suffix is necessary: it was already undone. A zero-net stroke or view-only transition leaves the history unchanged, including the redo branch. Rejected or aborted requests leave the cursor and logical history unchanged.

When the history is full and an additional stroke commits at its end, evict the oldest applied record, conceptually replace \(F_*\) by \(F_*\oplus A_1\), and shift the cursor relative to the retained sequence. This does not mutate or restore the already-applied oldest contribution; it merely removes its undo capability. The implementation uses a circular list and does not store a separate dense \(F_*\). With the previous 4096-record limit, each history entry retains at most 4096 canonical index/mask records. The 32-entry history plus one staged entry is allocated off the worker stack and is bounded by sizeof(Zjh), approximately 1.04 MiB on the intended x64 ABI. It is not persistent across sessions.

## 2. Revision-bound history commit

[zeta_history.h](zeta_history.h) validates and binds a history operation to the exact pending brush transaction token and its normalized canonical list before any device writes. An undo or redo must match the selected retained record word-for-word. The history cannot resolve while the brush transaction is still pending. After the verified source/frame path and matching mailbox commit, the sole producer reconciles the sparse source debt and resolves the history for the same token before accepting another command. The corresponding ready status includes the undo and redo counts. On a controlled abort of a fully prepared brush, resolve the journal as aborted only after the actual brush abort. Stale or repeated tokens cannot advance the cursor. Device failures still terminate the producer; no claim of crash-consistent or durable logging is made.

The journal uses the existing sparse brush protocol. Undo/redo do not require a separate dense image, and each applies a single normalized retained list of at most 4096 records. The repair set remains supp(D XOR A); the packed-pair upload and protection rules are unchanged. The mailbox still holds immutable display snapshots and every preview step retains the full diagnostic source/index/frame verification before publication.

## 3. UI

In the optional brush preview, U undoes the most recent applied retained stroke and R redoes the next retained stroke. Both commands require the exact ready and painted revision and no in-flight command. The heading displays the available undo and redo counts. View changes and radius selection preserve history. A new committed nonzero stroke after undo discards the redo branch. The existing brush radii 2/4/8 and default radius 4 are unchanged. The ordinary non-brush preview retains its prior single-level undo and does not enable redo.

From an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\preview_zeta_brush.cmd 01
~~~

This is the existing opt-in diagnostic launcher, now with bounded history. It does not open a window merely by source publication. No 400 FPS or production admission follows from running the preview.

## 4. Independent evidence and native test

The history identity was independently checked with a reduced capacity-three symbolic ring model against an explicit unbounded history and retained undo boundary, over all six-way operation sequences through length seven (335922 nonempty sequence prefixes). Operations include two XOR masks, undo, redo, view and abort. All comparisons agreed. This is a finite abstract calculation, not C or HIP execution.

[test_zeta_history.c](test_zeta_history.c) prepares a native CPU regression with independent dense canonical and device-replica models. It checks full fields, protection and replica debt after every step. Its first sequence includes overlapping displayed and canonical strokes, view changes, controlled aborts of undo/redo/new strokes, redo-branch preservation under zero-net changes, branch truncation after a new stroke, stale and duplicate token rejection, and exact original field restoration. A second sequence commits 34 strokes, checks eviction of the oldest two at capacity 32, undoes all retained strokes, verifies that the two forgotten contributions remain, and redoes all retained strokes. The test command is test_zeta_history.cmd in the same candidate directory. It requires the marker HISTORY_REGRESSIONS_PASS and zero exit for a native pass. No native test result is currently available.

## 5. Evidence boundary

The XOR history relation, ring-boundary semantics and reduced finite symbolic checks are established in their stated scopes. The C17 history, native regression and Windows brush integration have been prepared and published only. Native build, device execution, actual mouse/keyboard behavior, the existing full thirteen-geometry parity and frame-time checks, and production admission remain pending. The 32-record limit and redo key are implementation choices. No provider pin, service, cache, active catalogue or frozen runner was changed.

## 6. Prepared canonical checkpoint format

[CHECKPOINT.md](CHECKPOINT.md) derives the exact retained-history reconstruction and specifies a bounded little-endian codec for the canonical field, undo/redo history and controls. The native CPU roundtrip test is prepared; durable save/load, fresh device-session restoration and execution evidence remain pending.
