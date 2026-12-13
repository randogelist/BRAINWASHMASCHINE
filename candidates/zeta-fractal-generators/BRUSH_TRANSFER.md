# Optimal contiguous brush transfers and HIP publication

Revision: zeta-brush-transfer-v1. Scope: a separate source-prepared native Windows/HIP work check extending the exact sparse XOR planner to multi-word source repairs and revision-bound publication. The existing diagnostic, single-word and fixed-source modes are preserved. No Windows build, native device execution, performance result or live integration has been observed.

## 1. Exact additive transfer-cost optimum

Let \(C=\operatorname{supp}(D\oplus A)=\{c_1<\cdots<c_m\}\) be the required spare-source repair indices from the existing brush arithmetic. Consider the model where a contiguous upload/readback run of \(w\) words costs \(\alpha+\beta w\), with nonnegative fixed overhead \(\alpha\) and positive per-word cost \(\beta\). The coefficients are abstractions that may account for the paired upload and verification readback. They are not calibrated driver measurements. Overlapping transfer intervals are unnecessary in this model; an optimum can be chosen as a partition of the sorted required indices into successive groups, each transferred from its first to its last required index.

For a nonempty repair set define \(g_i=c_{i+1}-c_i-1\). Splitting between two required indices pays another \(\alpha\); joining them pays \(\beta g_i\) for the unchanged gap. The decisions are independent. Thus the exact minimum is
\[
\boxed{\mathcal C_{\min}=\alpha+\beta m+
                 \sum_{i=1}^{m-1}\min(\alpha,\beta g_i).}
\]
For \(m=0\) the cost is zero. Merge gaps satisfying \(\beta g_i\leq\alpha\); on equality merging minimizes calls among equal-cost plans. For integer gap lengths use \(L=\lfloor\alpha/\beta\rfloor\), capped at screen size. This is a linear scan after the sparse XOR merge. The \(L=0\) case recovers the earlier minimal-payload contiguous runs. Every transferred word is the absolute staged source value, including unchanged gap words: no XOR on unverified device memory, no protected-bit violation and no change in the target field. The sparse debt invariant is unchanged. The earlier 16384-byte bound is for the mandatory repair payload, not for coalesced uploads which deliberately include unchanged words.

The exact optimum is specific to the additive model: real driver queues, pinned/pageable transfers, alignment, overhead variability, synchronization and device bandwidth can produce different timing results. In particular the prepared \(L=32\) policy is a chosen comparison point, not a measured optimal hardware threshold.

A separate exhaustive calculation on all 1024 subsets of a ten-position line and thresholds 0 through 10 compared the formula against every partition into consecutive required-index groups. All 11264 cases agreed, with 324764 nonempty partition evaluations. This is finite symbolic evidence, not execution of the C/HIP harness; the above proof holds generally under its stated cost assumptions.

## 2. Device integration

[brush_transfer.h](brush_transfer.h) iterates the threshold-coalesced intervals for the exact pending token. The cursor counts required indices, not transferred words. [brush_hip_check.h](brush_hip_check.h) integrates the planner into a private single-owner native work check. It uses two verified device source banks, mirrored host canonical banks, and the existing three pinned display banks. The native HIP module and fused integer coordinate gather are unchanged.

Every proposed interval is uploaded synchronously from the absolute staged host field, read back and compared word-for-word. The previous active source is untouched during nonzero edit stage. The selected source is gathered directly into a reserved pinned display bank using the staged coordinate map; the full output is compared with an independently prepared CPU image. On commit the existing mailbox resolves the matching transaction and publishes its descriptor under its lock. Under sole producer ownership, mirror or restore only the edited host words, set the exact new spare debt, and switch the active source slot only for a committed nonzero edit. A controlled abort follows the same source-verification requirement but leaves the published revision and active source unchanged. An error stops the work check; no partially repaired or unknown source is reused.

The work check uses the established full coordinate preflight, checks entire source fields on the untimed full-capacity preflight, and checks both source banks at the end of each sweep. Timed edits check every written interval and every output word. This is not a substitute for an independent per-step full source readback or a claim that arbitrary device memory faults cannot occur. There is no live UI, asynchronous producer or durable brush journal in this revision.

## 3. Paired policy work check

The full inverse-index preflight covers the established 36 control settings and 41990400 positions. For each policy, two disjoint 4096-word brush supports are staged and aborted; the second is repeated and then undone. The required repair counts are 4096, 8192, 0, 0, and the complete staged source is verified at each step. This explicitly exercises the capacity maximum, controlled abort, repeat and zero-write undo before timing.

Each policy restarts from the same original field and preflight debt. The measured sweep visits the same 36 settings 24 times, yielding 864 publications per policy, including 216 paired brush edit steps and 648 view-only steps. Each edit has 64 nonzero canonical sites in eight separated clusters, plus two raw displayed records whose masks cancel. Every second paired edit restores the preceding intervention; sites of successive pairs are disjoint. The initial display lease remains pinned throughout each sweep. The native check compares the final canonical field with its initial value, verifies both device sources against their expected current/debt fields, and verifies the retained and final display snapshots.

Exact schedule totals, independently calculated before any native execution:

| Quantity per 864-frame sweep | Gap limit 0 | Gap limit 32 |
|---|---:|---:|
| Required changed words | 17856 | 17856 |
| Transferred words | 17856 | 41936 |
| Canonical upload payload (bytes) | 35712 | 83872 |
| Contiguous upload/readback runs | 13761 | 1721 |
| Additive model cost in word units at alpha/beta=32 | 458208 | 97008 |

The model cost is transferred words plus 32 times the number of runs. The coalesced policy includes extra unchanged words but reduces the prescribed number of runs by approximately 87.5 percent. The two measured sweeps together contain 1728 frame publications and 2015539200 full-frame pixel comparisons. These are prescribed workload counts, not measured GPU results. Initial source uploads, full-capacity preflight, and final source checks are excluded from the table.

The benchmark times staging, interval transfers and readbacks, mailbox reservation, control-table preparation/upload, dispatch, complete pinned frame readback, synchronization, every-word comparison, commit and mirror reconciliation. Independent CPU reference preparation, preflight, final checks, window painting, scheduling and display scanout are excluded. Both policies report all sampled intervals over 2.50 ms; any miss in either sweep yields exit 3 after all parity checks complete. No policy is silently selected as the production default.

## 4. Native execution

From an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\bench_zeta_brush_hip.cmd 01
~~~

Accepts candidate IDs 01-06 or 08-14 (default 01). The launcher builds the existing RGB565 reference exporter and isolated HIP harness, generates a fresh depth-nine reference batch, then invokes the paired brush work check on the selected baseline. The executable also accepts --brush with no BMP argument for a patterned field, or --brush followed by a valid reference BMP. The existing compiler and AMD HIP/COMGR DLL requirements are unchanged. Build and result logs remain in the fresh output directory. No window is launched.

Exit 0 = full sampled headless publication parity and every deadline passed for both policies; 1 = build, runtime, allocation or validation failure; 2 = invalid launcher invocation or required runtime missing; 3 = all sampled parity checks completed but at least one deadline was missed. The expected parity marker is BRUSH_HIP_PARITY_PASS; it is not an observed result. No retries, fallback, polling or automatic active catalogue admission occur.

## 5. Remaining obligations

The cost-model optimum, debt preservation and exact schedule counts are derived. Source preparation does not establish native correctness, a measured threshold, performance, actual concurrent brush input handling or end-to-end interactive timing. All earlier native execution and thirteen-geometry admission requirements remain pending. The 400 FPS target remains unchanged. No provider pin, active catalogue, service, cache or frozen runner was modified.

## 6. Optional indexed GPU repair policy

[PACKED_BRUSH.md](PACKED_BRUSH.md) derives the aligned-pair record format and prepares a third policy using one record-list upload, two ordered repair/probe launches, and one verification readback per nonempty repair. The original two-policy command remains available. Native execution and actual latency comparisons are pending.
