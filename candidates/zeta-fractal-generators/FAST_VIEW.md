# Resident-source verified fast-view publication

Revision: zeta-fast-view-v1. Scope: a separate native Windows HIP work check for setting-only transitions of one fixed RGB565 zeta baseline. It does not replace the full verified-step interactive preview, alter its edit semantics, or claim production admission. No native build or measured performance has yet been observed.

## 1. Factor the field and the viewing map

For a fixed canonical field \(F\), changing only the clock and curvature gives
\[
F'=F,\qquad I_{a'}=\mathcal U_{a'}F.
\]
The canonical backing field is unchanged. The previous transaction reference copies the whole field into a staging bank even for an empty edit list. The separate explicit view-only stage instead prepares only a new control map, validates the old revision, and issues a new pending token. The committed and scratch canonical pointers remain distinct and unchanged. Commit advances the view metadata and revision, not the backing field; abort discards the pending view. Pending-frame rendering uses the active canonical source with the staged control map, and the changed-word enumerator returns zero when its base is current.

The ordinary transaction stage retains its copy-and-edit semantics, including empty edit lists. A view-only pending source must be obtained via ztx_pending_source; the staged descriptor's canonical pointer still names the scratch bank. The ordinary two-device-slot diagnostic stage explicitly rejects view-only requests. This distinction prevents interpreting scratch as a valid pending source.

For the resident-source fast path the device source is uploaded once, checked by complete readback, and thereafter used only as the immutable gather source. Full source readback at the end checks that it remains equal to the initial host field. There are zero canonical field writes/uploads and zero canonical host-copy bytes during the measured view sweep. This does not imply zero frame data transfer or zero control-table preparation. The next edit must take the separate revision-bound edit path and establish a new resident source.

## 2. Direct pinned output and immutable publication

The three display banks are allocated with the existing HIP pinned-host allocation API. Select the reserved bank that is neither current nor reader-leased, using the existing revision-bound mailbox. The staged control map is prepared once. Pack the already rounded integer tables into the exact fused kernel layout, upload them, launch the unchanged gather kernel, and read the complete output directly into the reserved pinned display bank.

The sequence is:
\[
\mathrm{stage}\ \to\ \mathrm{reserve}\ \to\ \mathrm{gather/readback}
\ \to\ \mathrm{fence}\ \to\ \mathrm{compare}\ \to\ \mathrm{commit}.
\]
The stream synchronization retires the device write before host comparison and publication. There is no separate full-frame copy from pinned staging into the display bank. A reserved bank is not a reader-visible snapshot until the exact pending token commits. Any runtime or validation error terminates this work check without publishing the failing pending frame. If final stream retirement fails, the process exits without explicitly releasing potentially in-flight pinned banks.

The three-bank reader lease and producer-ownership assumptions are unchanged. This harness is headless and single-owner: it holds leases to test immutable lifetimes, rather than running a concurrent GDI reader. Pinned-host allocation availability, synchronization behavior and actual device support must be checked on the intended Windows/AMD host.

## 3. Preserve full comparison without recomputing the reference in each timed interval

Before timing, at all 36 sampled settings, the actual fast submission path runs the complete device inverse-index probe. Compare every GPU index to the original CPU inverse and its forward consistency check. Then independently compute the expected word image using the original CPU inverse and immutable source, never GPU-generated indices. Verify one warm gather at every setting.

The prepared work check subsequently cycles through these same 36 settings for 24 repetitions. It compares all 1,166,400 output words with the precomputed exact CPU result before every publication. The per-step index probe is factored into the preflight; this does not assert that unsampled settings have been verified or that a nondeterministic coordinate defect masked by repeated pixel colors would be detected by every subsequent word comparison.

| Workload | Count |
|---|---:|
| Full inverse-index preflight | 41,990,400 positions |
| Warm gathers | 36 frames |
| Measured publications | 864 frames |
| Timed RGB565 word comparisons | 1,007,769,600 words |
| Precomputed CPU expectation payload | 83,980,800 bytes |
| Three pinned display banks | 6,998,400 bytes |

The measured interval includes view staging, reservation, table packing/upload, dispatch, full RGB565 readback, stream synchronization, complete word comparison and revision-bound commit. It excludes baseline generation, initial source upload, index preflight, expected-frame preparation, initial warmups, headless lease-check work, window painting, input scheduling and physical display scanout. Every interval over 2.50 ms is recorded; any miss fails the sampled budget gate even if all parity checks pass.

The original view source, scratch sentinels, and canonical pointers are checked unchanged after the measured sweep. A lease holds the initial snapshot across the first 432 publications, then holds the midpoint snapshot across the remaining 432. Both retained frames and the final latest snapshot are checked word-for-word and against exact metadata. Additional untimed checks exercise abort, zero dirty runs, and a subsequent ordinary one-word edit stage/abort. This is a fixed-source sampled benchmark, not an interactive edit benchmark.

## 4. Native execution

From an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\bench_zeta_fast_view.cmd 01
~~~

The guarded launcher builds the reference exporter and a separate native HIP work-check executable. It generates a fresh depth-nine reference batch at tick zero and benchmarks the selected baseline (01 by default; 01–06 and 08–14 are accepted). It preserves source images, build diagnostics and the complete native timing log. The executable also supports a standalone --fast-view mode using the deterministic patterned field, or --fast-view with an existing valid reference baseline BMP.

Exit 0 = full sampled headless publication parity and every timed deadline passed; 1 = build, allocation, runtime or validation failure; 2 = invalid launcher invocation or missing required driver DLLs; 3 = all measured parity checks completed but at least one deadline was missed. No retry, fallback, digest calculation or automatic production admission occurs.

## 5. Evidence boundary

The no-copy view transition, direct reserved-bank handoff and timing workload are specified and source-prepared. The mathematical coordinate map, RGB565 format, protection mask and original diagnostic edit path are unchanged. No native compile, actual device run, frame-time result, actual window presentation, provider-pin adoption, active catalogue integration or runner freeze is claimed. The previous thirteen-geometry batch, transaction checks and interactive verified-step preview remain separate pending evidence gates. A future measured fast-view pass would demonstrate the sampled headless fixed-source publication budget only, not sustained interactive or monitor refresh performance.

## 6. Mixed sparse-edit extension

[SPARSE_EDIT.md](SPARSE_EDIT.md) derives the one-word spare-replica debt invariant and prepares a separate mixed single-word edit/view work check. It retains the full CPU output comparison and bounds per-edit canonical upload payload by four bytes; native execution is pending. The fixed-source fast-view check and diagnostic preview remain available.
