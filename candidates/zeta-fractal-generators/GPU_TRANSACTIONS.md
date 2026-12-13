# GPU slot revision consistency and transaction work check

Revision: zeta-gpu-transaction-v1. Scope: a synchronous, headless AMD HIP work check layered on the existing exact RGB565 transport and C17 transaction reference. No active explorer integration, actual device execution, performance result or asynchronous UI publication is claimed by this source-only stage.

## 1. Verified replicas, not guessed revisions

Write \(F_r\) for the active canonical field, \(F'\) for the staged canonical field, and \(B_j\) for the contents of the destination device slot. Each known slot has a separately retained host shadow of its last fully read-back-verified canonical words. Its token identifies the field last verified there; the token need not be the current committed revision. For example, an aborted transaction may leave a known spare field.

The correct changed-word set for a verified destination is
\[
C_j=\{i:B_j[i]\ne F'[i]\}.
\]
It is independent of the difference \(F_r\oplus F'\) unless \(B_j=F_r\). In the no-unchanged-writes model the minimal payload is \(2|C_j|\) bytes, in the maximal contiguous runs of \(C_j\), by the same argument as the CPU transaction derivation. If a slot is invalid or unknown, the reference requires a full \(2,332,800\)-byte refresh. Before writing, invalidate the old slot evidence; after writing, read the whole slot back and compare every word against \(F'\). Only this exact comparison restores a known host shadow. No checksum or digest is used.

A setting-only transaction can require a nonzero upload if the spare contains an older field. Conversely, an aborted but verified spare can be repaired from its known contents without uploading the full screen. This corrects the unsafe assumption that both banks are automatically current after a descriptor swap.

## 2. Source verification is not frame verification

The reference uses the same native HIP module, stream, fused inverse-index and gather kernels as the earlier transport check. The second device source buffer is allocated separately. It is never the active source during stage. For each completed candidate, require the following distinct observations:

1. All source transfers complete and a full device-to-host readback matches the staged canonical field.
2. The full device inverse-index probe matches the original CPU inverse at the exact staged tick and bend.
3. The full gathered RGB565 frame matches the independently rendered CPU expected field.
4. The verified source token and frame-ready flag match the unique current pending transaction, including binding the frame check to the pending control descriptor.

Only then may the single owner commit the CPU transaction and switch the active source slot. A source comparison alone cannot authorize commit. A stale, duplicate or aborted token cannot authorize commit. The tests execute on one stream and synchronize all launches/readbacks before switching; no concurrent reader of either slot is part of this harness. Actual HIP runtime or kernel errors fail the check and stop further work; a deliberately injected wrong word is a controlled mismatch with a successful readback, not a simulated driver failure. If source verification fails on that injection, the spare is invalidated and the active field is checked unchanged. Subsequent refresh is an explicit next test, not an automatic runtime retry.

The full source comparison, full coordinate comparison and full rendered frame comparison are validation costs, not the optimized interactive frame path. Source transfer payload counts exclude these readbacks, control table uploads and frame traffic. The reference does not measure a 2.50 ms transaction budget.

## 3. Native test sequence

[gpu_transaction_check.h](gpu_transaction_check.h) adds an opt-in mode to the existing isolated HIP harness. With a deterministic patterned RGB565 canonical field and red-channel protection, the following test sequence is prepared. The numbers are prescribed expected outcomes, not measurements.

| Token | Operation | Expected destination upload | Expected result |
|---:|---|---:|---|
| 0 | Initialize unknown active slot | 2,332,800 bytes | Source and initial frame verified |
| 1 | Edit at old displayed coordinates and change settings | 2,332,800 bytes | Commit; source-only commit attempt rejected |
| 2 | Setting-only change using older spare | 2 bytes | Commit after repairing one stale word |
| 3 | Stage one additional canonical edit | 2 bytes | Verify staged field/frame, then abort; active token remains 2 |
| 4 | Repair the aborted spare and deliberately corrupt a staged word | 2 bytes before the injection | Detect wrong word, reject commit, abort and invalidate spare |
| 5 | Undo first canonical edit at neutral loop endpoint | 2,332,800 bytes | Full refresh; commit and exact initial backing field recovery |

The token-4 corruption itself is one separate two-byte diagnostic write and is excluded from the repair payload column. All successful frame checks compare the complete 1,166,400-position index field and all RGB565 words. Active-state rechecks are included after abort and mismatch, and after the final recovery. The existing patterned/single-BMP/batch benchmark modes remain available without alteration of their arithmetic.

## 4. Native execution boundary

From an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\test_zeta_gpu_transactions.cmd
~~~

This builds the existing native HIP harness with the opt-in transaction mode, using the established compiler selection and AMD HIP 7 / COMGR 3 DLLs. It launches only the headless transaction work check and retains compilation and execution logs in a fresh build directory. The success marker is GPU_TRANSACTION_WORK_CHECK_PASS, conditional on a successful zero exit and matching native log. Missing dependencies, actual runtime errors, mismatches outside the intentional fault case and failed checks stop the process. No fallback or automatic retry.

The remaining dependency is an actual native execution receipt. Full thirteen-geometry transport admission and frame timing remain separate pending checks. Interactive ownership, durable event records, GPU/UI frame publication, asynchronous fences and full-renderer timing still need independent implementation and validation. No provider pin, active catalogue, services, cache or frozen runner was changed.

## 5. Immutable frame publication

[PUBLICATION.md](PUBLICATION.md) specifies the three-bank Windows snapshot mailbox, revision-bound read/write leases and atomic publication of a verified frame descriptor. The separate native CPU two-owner regression and synchronous headless GPU publication mode are prepared. Native execution, actual concurrent GPU/UI integration and performance evidence remain pending.
