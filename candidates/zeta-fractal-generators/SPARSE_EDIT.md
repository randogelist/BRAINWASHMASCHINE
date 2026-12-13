# Sparse-edit resident-source publication

Revision: zeta-sparse-edit-v1. Scope: optional headless native Windows/HIP work check extending the fixed-source view path to one nonzero canonical XOR word per edit transaction. This is a separate single-owner reference protocol; it is not the active interactive preview, a general multi-edit journal, or a completed native performance test.

## 1. One-word debt invariant

Let \(F\) be the committed canonical RGB565 field. Outside a pending request, both host canonical banks contain \(F\); one device source bank contains \(F\), and the other equals \(F\) except possibly at one retained location \(d\), where its exact last known value is \(v_d\ne F[d]\). Initially both device banks are fully uploaded and compared with \(F\), and no debt exists. View-only operations leave these fields and the debt unchanged.

An edit at displayed site \(p\) of the old committed setting \(a\) is pulled back to \(k=P_a^{-1}(p)\). Admit a nonzero mask \(m\) satisfying \(m\mathbin{\&}M=0\). The staged field is \(F'=F\oplus m e_k\), where \(e_k\) denotes a unit-supported word field. Since the spare differs from \(F\) only possibly at \(d\),
\[
\{i:B_{\rm spare}[i]\ne F'[i]\}\subseteq\{d,k\}.
\]
If \(d\ne k\), repair the debt using the absolute current canonical word and write the new word at \(k\). If \(d=k\), compare the desired word to the actual retained spare value; write only if different. If no debt exists, only the new word is written. Each written word is synchronously read back and checked. Thus the exact canonical upload payload is at most four bytes for one edit. It is not a bound on total PCIe traffic, API overhead or frame time. Under the established invariant these writes give the complete staged source, with no change to the active device source.

After verified commit, switch to the now-current device slot and record the old active word at \(k\) as the new spare debt. Mirror the changed word into the old host bank. After a controlled abort of an entirely prepared spare, keep the old active device slot and record the attempted word at \(k\) as the new debt; restore the scratch host word. Both cases reestablish the invariant. Any actual device error or unexpected mismatch stops this private work check; it does not reuse an unknown replica or assume that a partially completed repair is valid.

The reference uses the prior revision-bound view staging to validate the base revision and new map, then the private mirrored-bank stage selects the ordinary swap commit after editing exactly one word. It never uses the ordinary full-copy edit stage in this protocol. The host-bank equality is a proved inductive precondition and is checked in full at the prescribed endpoints; mixing this private protocol with arbitrary external writes or ordinary staging would invalidate it. Tokens are session-local and remain consumed on abort.

## 2. Publication and protection

A view step uses the current device source and the no-copy view transaction. An edit step uses the repaired spare source and a one-word staged host change. Both read the complete GPU output directly into a reserved pinned display bank using the previously published fused inverse kernel, synchronize, compare every output word with the independent original CPU inverse gather, and commit the exact matching publication descriptor. The producer owns all source slots, canonical banks and control state. The display mailbox retains an immutable reader lease. There is no source copy of a whole host image during the timed sweep. Source uploads and one-word source readbacks are included in measured edit intervals.

This reference is deliberately single-owner/headless and uses the fixed red-channel protection mask 0xf800. The ordinary full-source readback diagnostic and verified-step window remain available without this sparse protocol. No replacement of their validation contract is asserted. For a real interactive implementation, ownership and device failure handling must preserve this same debt invariant or discard/rebuild an invalid replica.

## 3. Prepared exact test schedule

Use the previous 36 control settings and 24 repetitions, for 864 publications at 1080 x 1080. The independent index preflight compares 41,990,400 device indices to the original CPU inverse and forward relation at the sampled settings. An old-setting fixture stages one edit at tick 128, validates the spare frame, then deliberately aborts before the sweep, leaving a known one-word debt. The fixture also exercises protected-bit rejection.

Every fourth timed transaction is an edit; the other three are views. Pair successive edits at the same canonical site and mask so the second reverses the first. Distinct consecutive pairs use different sites. The schedule starts at a site different from the aborted debt. Its analytically prescribed upload counts are:

| Operation | Count | Canonical upload payload |
|---|---:|---:|
| View-only | 648 | 0 bytes each |
| First edit of a pair (different debt site) | 108 | 4 bytes each |
| Second edit of a pair (target already in spare) | 108 | 0 bytes each |
| Total measured publications | 864 | 432 bytes total |

The one-word aborted preflight upload (2 bytes), initial two full source uploads and explicit final spare repair (2 bytes) are outside the measured sweep and not included in 432. The zero-write edit still stages, renders, compares, publishes and changes source-bank ownership; it is not skipped. The counts are an exact combinatorial consequence of this specific paired schedule, not measurements or a claim that arbitrary edits achieve the same average.

The work check computes the independent CPU expected frame before timing each step, using a separate canonical oracle updated by the prescribed canonical edit. Each timed interval includes revision staging, any necessary word upload and readback, publication reservation, table preparation/upload, dispatch, complete pinned RGB565 readback, synchronization, every-word comparison, commit and one-word host mirror repair when needed. It excludes CPU reference preparation, index preflight, initial/terminal source checks, initial generation, UI painting and display scanout. Every measured interval exceeding 2.50 ms is recorded. Any miss fails the sampled budget gate even if arithmetic checks succeed.

The initial immutable snapshot remains leased across all 864 publications. Both it and the final published snapshot are checked word-for-word and against exact metadata. The independent oracle, both host canonical fields and the active device source must recover the initial field at the end. The final spare is first checked against its exact known one-word debt and then explicitly repaired and rechecked. The full-field comparisons are not replaced by hashes or digest equality.

## 4. Native command

From the repository root in an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\bench_zeta_sparse_edit.cmd 01
~~~

Accepts candidate IDs 01-06 or 08-14 (default 01). The launcher builds the prior RGB565 reference exporter and the isolated HIP harness, generates a fresh depth-nine reference batch, then executes the mixed work check on the selected baseline. The executable also accepts --sparse-edit with no BMP argument for a deterministic patterned field, or --sparse-edit followed by a valid reference baseline BMP. All compile and native result logs remain in the fresh build directory. No window is launched.

Exit 0 = full sampled headless publication parity and every deadline passed; 1 = build, runtime, allocation or validation failure; 2 = invalid launcher invocation or required runtime missing; 3 = all sampled parity checks completed but at least one deadline was missed. No retry, fallback, polling or automatic active catalogue admission occurs.

## 5. Evidence boundary

The one-word invariant, repair bound and paired schedule are derived on paper; the native source, launcher and regression path are prepared. The scheduled transfer counts were independently checked by a finite symbolic edit/debt simulation, not by executing the C/HIP harness. Actual native compilation, device correctness, timing, UI integration and full thirteen-candidate admission remain pending. The 400 FPS target is unchanged. No provider pin, service, cache, active catalogue or frozen runner was modified.

## 6. Generalized multi-pixel brush arithmetic

[BRUSH_ARITHMETIC.md](BRUSH_ARITHMETIC.md) extends the one-word invariant to exact sparse XOR debt, duplicate/overlap cancellation, and a bounded 4096-record CPU planner with full-screen replica regressions. Native tests and device/publication integration remain pending; the prior single-word HIP path is unchanged.
