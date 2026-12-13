# Revision-bound frame transactions

Revision: zeta-transaction-v1. Scope: standalone single-owner C17 reference for the existing reversible RGB565 controller. This is source preparation and an on-paper transition contract, not an installed concurrent GPU or UI transaction system. The native transport admission checks remain separate and pending.

## 1. Transaction law

A committed state is \((r,F,a)\), where \(r\) is a session-local nonnegative revision, \(F\) is the canonical word field and \(a=(t,b)\) selects the exact coordinate permutation. The displayed field is \(I=\mathcal U_aF\).

For an intervention \(D\) specified in the displayed coordinates of revision \(r\), and a requested new setting \(a'\), the candidate next state is
\[
F'=F\oplus\mathcal U_a^{-1}D,\qquad I'=\mathcal U_{a'}F'.
\]
For a sequence of single-location displayed XOR edits \((p_j,m_j)\), the canonical field \(A=\mathcal U_a^{-1}D\) has at each site \(x\) the XOR of all \(m_j\) with \(P_a^{-1}(p_j)=x\). The lookup uses the committed old setting even when the new setting differs. A transaction may instead supply already-canonical edit indices (e.g. intentional undo). Repeated edits within one transaction are deliberately XOR-combined. Protection requires \(m_j\mathbin{\&}M=0\) for each admitted edit, so the protected backing component remains unchanged.

For an old displayed location \(p\), the same canonical site is displayed at \(P_{a'}P_a^{-1}(p)\) after commit. This identity distinguishes coordinate transport of a pending edit from incorrectly reusing its old display index in the new frame.

## 2. State and publication contract

The reference retains two caller-owned canonical banks, with 4,665,600 bytes of word payload altogether. The active bank is committed; the second is scratch. The reference also holds active and staged control maps, the last committed revision, a monotonic issued-token counter, and at most one pending token.

Initialization sets revision and issued counter to zero. Stage requires a matching expected committed revision, no pending request, valid controls, a valid edit coordinate space and no more than one screen's worth of edit records. All records must satisfy range and protection constraints before either bank is changed. The staged bank is then copied from the committed bank, and its canonical XOR edits are applied. A new nonzero token is issued only on successful staging. The staged field and setting are immutable to the caller until commit or abort.

Commit accepts only the unique current pending token and swaps the active/staged descriptors, advances the committed revision to that token, and clears pending. Abort consumes the token without swapping the committed bank or changing its revision. Aborted tokens are never reused in the same session, so a delayed acknowledgment of an aborted attempt cannot commit a later request. The token counter fails closed on exhaustion rather than wrapping.

All rejected operations leave the committed state unchanged. A rejected stage also leaves scratch unchanged. A staged edit remains invisible to the committed render path. Each accepted commit token can mutate committed state at most once in its session. These are single-owner reference semantics: the token is not a cryptographic credential, a persistent exactly-once event ID, a cross-process fence, or evidence that a GPU produced the correct frame. Reissuing an intentional XOR with a fresh current revision is a new transaction. Native application code must serialize ownership, and must not reuse memory until all readers of that bank retire. Crash recovery and durable event logging are outside this revision.

The intended future GPU publication boundary is: stage against the revision of the displayed frame, prepare and complete the staged device transfer/gather, validate the matching frame receipt, then atomically publish the frame and associated revision on the UI owner thread. Failure must discard the staged presentation while preserving the previous committed presentation. The C reference supplies staging and matching-token commit/abort operations; it does not implement GPU fences, receipts, painting or asynchronous ownership.

## 3. Exact sparse upload plan

For canonical row-major indices \(i=0,\ldots,N-1\), define
\[
C=\{i:F'[i]\ne F[i]\}=\{i:A[i]\ne0\}.
\]
Thus canceling XOR edits cause no changed-word transfer. Let \(K=|C|\), and split \(C\) into maximal nonempty contiguous runs. An exact write plan which touches no unchanged words needs at least \(K\) word writes. If each transfer writes one contiguous nonempty interval and cannot include unchanged words, it needs at least one transfer per run, because a single such transfer cannot bridge a gap. Taking exactly these runs attains both lower bounds. The minimal changed-word payload is \(2K\) bytes, and the number of transfers is the number of maximal runs \(R\). For \(K>0\), \(R\leq\min(K,N-K+1)\); for \(K=0\), \(R=0\).

These optimality claims are for the specified no-unchanged-writes model, not for latency or general hardware bandwidth. Merging nearby runs and including unchanged words can reduce overhead on a real device; that policy requires measurement. A settings-only transaction needs no canonical word changes, although control table and presentation updates are still necessary.

[zeta_transaction.h](zeta_transaction.h) provides a monotonic cursor over maximal changed runs. Start at zero and continue with the returned cursor. Each run identifies canonical source words in the staged bank. To use these writes safely, the receiving device slot must be known to contain the committed canonical field at the base revision. A stale or aborted staging slot must first be restored or fully refreshed. Double buffering alone does not establish that precondition: after a swap the old device slot may hold a previous revision. A real device controller must repair/refresh it and retire in-flight readers before reuse. No source-word transfer is required for a setting-only update only when that slot is already current. The CPU reference still performs a full bank copy during stage and scans the banks to enumerate runs; the changed-word payload bound does not imply a matching host-time bound.

## 4. Prepared regression path

[test_zeta_transaction.c](test_zeta_transaction.c) checks:

- complete validation before scratch mutation, including invalid last edit, protected mask, stale base revision and invalid controls;
- old-setting displayed-coordinate pullback using the independent previously published fixture at tick 128, followed by a different staged setting;
- separation of committed and staged full-resolution frame outputs;
- rejection of duplicate, mismatched and stale commit/abort tokens;
- abort, fresh-token issuance, and canonical undo across settings;
- the exact changed-run plan for adjacent edits, canceling duplicates and a final-index edit;
- reconstruction of the staged field from a simulated current device shadow using only changed runs;
- protected-bit invariance, settings-only zero-run behavior and counter exhaustion.

Run from an updated Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\test_zeta_transaction.cmd
~~~

The launcher uses the existing native GCC selection, creates a fresh work directory, retains compile and execution logs, and reports success only after an observed zero exit from the executable. It requires no GPU or window. This test source has been prepared and published; no native execution or successful result has yet been observed.

## 5. Evidence boundary

The coordinate law, protected-mask preservation, session-local token discipline under serialized ownership and changed-run optimality have on-paper derivations. The CPU reference and tests are source-only. Outstanding obligations include native CPU compilation and regressions, the earlier thirteen-geometry HIP admission run, actual device slot revision/fence handling, interactive renderer integration and synchronized full-frame timing. No provider pin, active catalogue, native worker assignment, cache or frozen runner was changed. No hash or polling was performed.

## 6. Prepared GPU transaction work check

[GPU_TRANSACTIONS.md](GPU_TRANSACTIONS.md) extends this reference with separately verified device-slot shadows, exact stale-spare repair, source and frame verification gates, and a synchronous headless HIP fault-injection test. Native execution and UI integration remain pending.
