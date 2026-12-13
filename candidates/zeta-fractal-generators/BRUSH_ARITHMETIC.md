# Reversible multi-pixel brush and exact replica repair

Revision: zeta-brush-v1. Scope: a standalone C17 sparse planner and headless CPU replica model for the existing reversible RGB565 screen and transaction reference. The prior single-word HIP work check is unchanged. The new planner has not been integrated into the device or live-window paths, compiled or executed on the Windows host.

## 1. Canonicalization of brush events

Let \(G\) be the existing 1080 x 1080 finite screen torus, \(F\) the committed canonical RGB565 word field, and \(P_a\) the exact permutation at the old committed control setting. For a finite list of displayed edits \((p_j,m_j)\), the net canonical intervention is the sparse XOR field
\[
A[k]=\bigoplus_{\{j:P_a^{-1}(p_j)=k\}}m_j.
\]
Every raw mask must satisfy the protection constraint \(m_j\mathbin{\&}M=0\) before reduction; cancellation does not excuse a prohibited raw edit. Sort by canonical index, XOR-combine duplicate indices, and omit zero masks. The resulting sorted, unique nonzero records represent \(A\) exactly. Canonical input records are also supported for intentional undo. The chosen cap is 4096 raw records per transaction, hence at most 4096 nonzero canonical words. This cap is an implementation choice, not a mathematical restriction on the identity.

All displayed edits in a transaction are interpreted against the old committed revision, not the staged control setting. Every rejected stage leaves both canonical host fields unchanged. A zero net edit uses the already-current active device source and the no-copy view-only transition, even when the spare is stale.

## 2. Replica-debt algebra

At idle both host canonical banks contain \(F\), the active device source contains \(F\), and the spare contains \(B=F\oplus D\). The known debt \(D\) is retained as a sparse XOR field. Initially both device sources must be fully initialized and verified, so \(D=0\).

For a nonzero canonical intervention \(A\), the staged target is \(F'=F\oplus A\). Therefore
\[
B\oplus F'=D\oplus A,
\qquad C=\operatorname{supp}(D\oplus A).
\]
The support is the **exact** repair set, not just an upper bound or the union of the two supports. At an overlapping site, identical nonzero masks cancel; distinct masks still require a write. Merge the two sorted sparse lists and retain only unequal masks. This takes a linear merge in the list lengths after canonicalization; no scan of the entire canonical image is required to produce the plan.

Upload the absolute staged word \(F'[k]\) for each \(k\in C\), not an unchecked XOR on device memory. The minimal canonical word payload under the no-unchanged-writes model is
\[
2|C|\leq2(|\operatorname{supp}D|+|\operatorname{supp}A|)\leq16384\ \text{bytes}.
\]
The last bound is attained with two disjoint maximal supports. This excludes readback, frame traffic, transfer overhead and CPU reference preparation. Contiguous repair indices form maximal runs; exactly these runs minimize the number of transfers if writing unchanged words is forbidden. Merging across gaps may be faster in practice, but requires a separate latency model and benchmark.

For a successful edit commit, the new active device contains \(F'\); the former active device contains \(F\), hence its debt relative to \(F'\) is \(F\oplus F'=A\). For a controlled abort of an entirely prepared spare, active remains \(F\) and spare contains \(F'\), so its debt is again \(A\). Mirror or restore the touched host words only. Thus in either case the next debt is exactly the most recent nonzero fully prepared intervention, not an accumulated edit history. A view-only transition preserves the existing debt and leaves both device slots untouched.

The invariant requires that the entire repair completed successfully and that the caller verified the staged source. A partial write, missing result, unexpected mismatch or runtime error invalidates the assumed device replica; do not call the prepared-completion boundary or continue using unknown debt. Rebuild and verify the source separately before restoring the invariant. The C planner does not verify physical device contents or perform GPU fences.

## 3. Native planner

[zeta_brush.h](zeta_brush.h) adds a private single-owner wrapper around the existing revision-bound transaction reference:

- zbr_init mirrors the two host canonical banks once at initialization; device initialization is the caller's separate responsibility.
- zbr_stage validates and normalizes the entire raw list, prepares the new map and transaction token, and stages only nonzero canonical words. It retains a sorted exact repair plan of at most 8192 indices. It does not copy an entire canonical field on stage.
- zbr_next_run iterates maximal contiguous runs of repair indices. Obtain absolute target values from ztx_pending_source. The zero-net view case returns no repair runs.
- zbr_finish_prepared commits or aborts only the matching pending token and reestablishes host mirroring and the sparse debt invariant, under the explicit precondition that the caller already verified/retired the relevant source and, for commit, the frame.

The caller switches device-source ownership exactly when a nonzero edit commits, not on abort or view. The wrapper must not be mixed with ordinary ztx_stage calls or arbitrary host/source mutations. The current finish function is a headless CPU reference, not the existing locked UI mailbox commit; a later live integration must bind frame verification, mailbox publication, canonical mirror repair and slot ownership without bypassing the revision gate. The bounded metadata copies and qsort are not a measured runtime improvement.

## 4. Independent evidence and prepared native checks

A separate finite symbolic calculation enumerated all debt/intervention pairs on a four-site field with two bits per site: 256 possible debt fields and 256 possible intervention fields. It checked the exact repair support against direct word differences for all 65,536 pairs, and for all 65,280 nonzero-intervention cases checked both commit and abort debt relations (130,560 endpoint checks). This calculation concerns the abstract XOR identity, not execution of the C source or a GPU test. The on-paper proof above is independent of this finite enumeration.

[test_zeta_brush.c](test_zeta_brush.c) prepares a full-screen native CPU regression with two dense simulated device replicas and a separate canonical oracle. It compares all words and derives maximal actual repair runs independently by dense scanning, including:

| Scenario | Expected repair words | Expected runs |
|---|---:|---:|
| Unsorted displayed edit with duplicate cancellation; then abort | 3 | 2 |
| Partially overlapping subsequent edit, equal mask overlap canceled | 3 | 2 |
| Zero-net edit using current active source | 0 | 0 |
| Undo whose target is already in spare | 0 | 0 |
| First 4096-word edit with three prior debt words | 4099 | 3 |
| Disjoint 4096-word edit, then abort | 8192 | 2 |
| Repeat fully prepared aborted edit | 0 | 0 |
| Reverse that edit | 0 | 0 |
| Reverse first 4096-word edit | 8192 | 2 |

The regression also tests the independently published old-setting coordinate fixture, protection validation even when prohibited masks would cancel, stale revisions, capacity rejection, wrong tokens, full pending/committed frame equality, and exact final backing-field recovery. It uses no real GPU, GDI window, hash or timing claim.

From an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\test_zeta_brush.cmd
~~~

The launcher creates a fresh work directory, builds the standalone native C17 regression using the existing compiler selection and retains the build and execution logs. Native success requires the marker BRUSH_REGRESSIONS_PASS and zero exit. No execution receipt is present for this revision.

## 5. Remaining integration boundary

The general debt identity and finite symbolic checks are complete in their stated scope. Native compilation and full-screen CPU regression, actual multi-word HIP uploads/readbacks and publication integration, latency-aware transfer grouping, brush input handling and measured interactive frame timing remain pending. The previous native checks and the 2.50 ms admission requirement remain unchanged. No active catalogue, provider pin, service, cache or frozen runner was modified.

## 6. Prepared coalesced HIP brush work check

[BRUSH_TRANSFER.md](BRUSH_TRANSFER.md) gives the exact additive-cost interval partition, threshold iterator and a separate native HIP work check comparing gap limits 0 and 32. The original CPU planner remains available; native execution and live integration are pending.
