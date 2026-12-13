# Reversible intervention and protected-component control

Revision: zeta-control-v1. Scope: a standalone C17 control reference for the existing exact RGB565 pixel permutation. This is a new, optional control model; no changes to fractal geometry, existing HIP transport, renderer admission checks, or active catalogue. No native execution has yet been observed.

## 1. Canonical state and displayed state

Write \(G=(\mathbb Z/1080\mathbb Z)^2\), \(N=|G|=1,166,400\) and \(\mathcal H=(\mathbb F_2^{16})^G\). Addition in \(\mathcal H\) is bitwise XOR, not RGB arithmetic over the real numbers. Use the already defined exact coordinate permutation \(P_a\) for setting \(a=(t,b)\), and let \(\mathcal U_a f=f\circ P_a^{-1}\). Maintain a canonical backing field \(F\) and display \(I_a=\mathcal U_a F\). A control-setting change changes only the map and its parameters; the backing field is not resampled or rewritten.

The exact transition of an already transported field is
\[
I_c=\mathcal U_c\mathcal U_a^{-1}I_a,\qquad
I_c(p)=I_a(P_a(P_c^{-1}(p))).
\]
The canonical render path and the incremental path are mathematically identical. The reference implements both for a full-field comparison.

## 2. External interventions and covariance

For a canonical bit field \(A\in\mathcal H\), let \(X_A(F)=F\oplus A\). This is an involution and \(X_AX_B=X_{A\oplus B}\). Because a coordinate permutation distributes over pointwise XOR,
\[
\mathcal U_a X_A\mathcal U_a^{-1}=X_{\mathcal U_a A}.
\]
Thus a displayed single-pixel edit with mask \(m\) at \(p\) corresponds exactly to toggling the same mask at canonical coordinate \(P_a^{-1}(p)\). Store that canonical coordinate and mask, not the current screen location. Reapplying that record undoes its effect even at a different clock/bend. Independent edits commute over XOR, including overlapping edits; reapplying a record removes its contribution, not later contributions. A duplicate replay is another toggle, not an idempotent request. A caller that needs chronological undo/redo or exactly-once events must supply its own journal and request discipline.

For a succession of displayed XOR fields \(D_j\) at settings \(a_j\), the exact endpoint at final setting \(c\) is
\[
I_c=\mathcal U_c\left(F_0\oplus\bigoplus_j\mathcal U_{a_j}^{-1}D_j\right).
\]
This follows by induction from the covariance identity. It makes intervening control changes independent of the order in which the accumulated canonical XOR contributions are summed. The setting at which an intervention is expressed must still be retained until its canonical pullback is computed.

## 3. Protected-component reachability theorem

Choose one session-fixed 16-bit protection mask \(M\), the same at every pixel. Let \(\pi_M\) be bitwise AND with \(M\). Admit only canonical intervention fields in
\[
K_M=\{A:\pi_M(A)=0\}.
\]
Then \(\pi_M(F)\) remains exactly unchanged for all edits. Since \(\pi_M\mathcal U_a=\mathcal U_a\pi_M\), the protected displayed component is transported by the original exact permutation.

For a current canonical field \(F\), setting \(a\) and arbitrary desired screen field \(J\), the following equivalence is exact:
\[
\boxed{J\text{ is reachable at }a\text{ by admitted XOR interventions}
\iff
\pi_M(J)=\mathcal U_a\pi_M(F).}
\]
Necessity follows from protection and covariance. For sufficiency choose the explicit canonical intervention
\[
A=F\oplus\mathcal U_a^{-1}J.
\]
It lies in \(K_M\) by the displayed equality, and \(\mathcal U_a(F\oplus A)=J\). This intervention is unique as a net XOR field for fixed \(F,a,J\). It is its own inverse. Thus the controllable patterns are exactly all compatible assignments of the unprotected bits, not just patterns obtainable from the thirteen fractal geometries or from the coordinate permutation alone.

If \(m\) bits of \(M\) are set, there are exactly \(2^{(16-m)N}\) distinct reachable fields at any fixed setting. For the illustrative red-channel mask 0xf800, \(m=5\), and the number is \(2^{12,830,400}\). With no protected bits every RGB565 field is reachable. With all bits protected only the transported initial field is reachable at a fixed setting. Protection is user-selectable at initialization; red-only protection is a test choice, not a required color policy.

The unique minimum number of nonzero single-pixel XOR edits needed is the number of canonical pixels with \(A(p)\ne0\): every differing pixel requires at least one such edit, and toggling its complete mask suffices. No assertion is made about transitivity of the original coordinate-permutation family alone.

## 4. Native reference and memory contract

[zeta_control.h](zeta_control.h) is a header-only C17 reference built on the existing original integer transport. It exposes:
- initialization with a caller-owned canonical buffer, fixed protection mask and initial setting;
- setting changes, rendering and canonical location lookup;
- reversible single-location edits and canonical event replay;
- preparing a complete canonical XOR field to reach a specified compatible display target;
- validating every mask before applying the field, so rejection does not partially mutate the canonical state;
- an independent incremental frame transition for comparison.

Every field buffer has exactly N uint16_t entries. The reference assumes stable, nonoverlapping caller-owned buffers and a single owner; it is not thread-safe, not a journal, and not a concurrent GPU publication protocol. Control setters do not mutate a rejected state. A rejected target leaves the supplied delta unmodified; a rejected delta leaves the canonical field unchanged. The caller must retain a delta to undo it. A delta computed for a target is canonical; applying it after intervening changes to the backing field toggles that contribution rather than necessarily reaching the original target. A change of viewing setting alone does not affect the canonical delta.

A dense retained XOR field costs 2,332,800 bytes, just one frame payload. A sparse edit can instead retain a canonical index (fits 21 bits since \(N<2^{21}\)) and a 16-bit mask; the C struct's memory padding is implementation-dependent. The controller does not serialize or hash records. No performance guarantee follows from these storage counts.

## 5. Native checks (prepared)

[test_zeta_control.c](test_zeta_control.c) uses six full-resolution buffers and the fixed red-channel protection example. It checks:
- valid/invalid control changes and preservation of the unchanged view after rejection;
- one independent previously established forward-coordinate fixture and a complete displayed single-edit comparison;
- rejection of protected and out-of-range edits;
- undo of the canonical event after changing time and curvature;
- equivalence of incremental and canonical full-frame transport;
- rejection of a protected-bit target at the last pixel without any partial delta writes;
- rejection of an invalid delta without any partial canonical writes;
- exact reachability of a compatible dense target, preservation of every protected word component, and full-field undo after arbitrary setting changes including the neutral loop endpoint.

The standalone launcher from the repository root in an updated Windows checkout is:

~~~powershell
.\candidates\zeta-fractal-generators\test_zeta_control.cmd
~~~

It uses the existing native GCC selection, creates a fresh work directory, retains compile and execution logs, and reports success only after the executable exits zero. It needs no GPU or window. This does not substitute for the pending full thirteen-baseline native HIP work check. No local Lean, native host execution, active renderer integration, live presentation, timing result, provider-pin adoption or runner freeze is claimed.

## 6. Next integration boundary

The above isometry is an exact word-level model. XOR translations preserve bitwise Hamming distances when applied jointly, but do not in general preserve the ordinary complex-valued pixel inner product or full color histogram; only the transport permutation has that linear-unitary guarantee. The protected component remains unchanged in canonical coordinates and is permuted on display. For an interactive renderer, canonical edits must be applied at a controlled frame boundary, with changed canonical words uploaded to the resident device buffer before the next gather. This upload path, atomic publication relative to concurrent frames, actual input handlers and end-to-end timing are not implemented here. Existing GPU admission evidence remains pending independently of this reference.

## 7. Prepared frame transactions

[TRANSACTIONS.md](TRANSACTIONS.md) specifies revision-bound staging, old-setting coordinate pullback, session-local commit/abort fencing and an exact changed-word upload plan. The standalone C17 reference and regressions are prepared; actual GPU synchronization, UI publication and native execution remain pending.
