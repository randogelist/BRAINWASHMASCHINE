# Packed-pair GPU brush repair

Revision: zeta-packed-brush-v1. Scope: source-prepared, headless AMD HIP extension of the existing multi-pixel brush transaction benchmark. This adds an optional third policy; the original two-policy invocation and verified interactive preview retain their existing scope. No native build, execution, latency or admission result has been observed.

## 1. Exact paired repair

Let \(C=\operatorname{supp}(D\oplus A)\) be the exact required repair set for the spare device field \(B=F\oplus D\) and staged field \(F'=F\oplus A\). Divide the \(N=1,166,400\) canonical RGB565 words into \(N/2=583,200\) disjoint aligned pairs. Define
\[
J=\{\lfloor k/2\rfloor:k\in C\}.
\]
For every \(j\in J\) transmit the unsigned 64-bit record
\[
R_j=2^{32}j+2^{16}F'[2j+1]+F'[2j].
\]
The pair index needs 20 bits; the two word values need 32 bits. The chosen native 64-bit format uses 52 significant bits and has 12 unused high bits. Pack the two words by integer shifts, independent of host struct padding. The field size is even and every pair index is checked within range.

Deduplicate adjacent repair indices belonging to the same pair. A single GPU work item owns the two words of each distinct pair and writes their absolute target values. Thus all written pairs are disjoint. An unchanged neighboring word is deliberately included only with its correct absolute value, including any protected bits. For a pair absent from \(J\), neither of its words requires repair. Therefore the updated spare equals \(F'\) at every canonical word. The original sparse debt invariant, including the commit and fully-prepared-abort update \(D'=A\), is preserved.

If \(m=|C|\), \(p=|J|\), then for nonempty \(C\)
\[
\lceil m/2\rceil\leq p\leq m,\qquad
\text{record upload bytes}=8p.
\]
There are \(2p\) physically written RGB565 words, with \(2p-m\) unchanged neighbors included. A separate GPU probe reconstructs each full record from the actual pair index and actual two source words, so its verification readback is also \(8p\) bytes. Compare those complete returned records with the retained original host list, not just with a device copy of the input. This also detects record-index mismatches within the returned list. The probe runs in a separate launch after the patch on the same stream. A complete rendered word-field comparison remains mandatory before publication.

For the existing 4096-record brush capacity, \(m\leq8192\), so \(p\leq8192\) and the maximum packed list size is 65,536 bytes. The paired verification readback has the same bound. These are command-list payload bounds, not bandwidth, total traffic, or latency bounds. A zero-repair view or edit requires no patch/probe launches or repair transfers. In particular a zero-write edit still executes its normal revision commit and source-bank switch.

A separate reduced eight-word calculation enumerated all 65,536 combinations of binary one-bit debt and intervention support, applied the absolute paired records, and checked full target equality and the reconstructed probe record equality. All cases passed (196,608 records). This is finite arithmetic-model evidence, not execution of the native C17 or HIP code.

## 2. Device protocol

[packed_brush.h](packed_brush.h) prepares the sorted unique pair records using the exact pending token, staged canonical field and sorted repair indices. [pixel_transport.hip](pixel_transport.hip) defines the optional zpt_pair_patch and zpt_pair_probe kernels. The existing transport/index kernels are unchanged. Only the optional packed-policy work check resolves these additional symbols and allocates its pinned host and device record buffers.

For a nonempty repair:
1. Pack the pending records, upload the list once to the device.
2. Launch one patch kernel, one distinct pair-probe kernel, and read the complete probe list back once on the same stream.
3. Synchronize and compare the entire returned list to the host list.
4. Gather the full image directly into a reserved pinned display bank using the existing coordinate kernel. Synchronize, compare the complete output against the independent CPU reference, then commit the matching mailbox revision or execute the controlled abort.

The active source bank is untouched until the validated commit. No unchecked XOR is applied to device memory. A source transfer or parity failure stops the check, rather than reusing an uncertain replica. As in the preceding work check, full source readbacks are done at preflight and final checks; timed steps verify all transferred pairs and every rendered word. This is not a general protection against arbitrary hardware corruption. The work check does not create a window.

## 3. Identical three-policy comparison

The optional --brush-packed mode uses the same 36 settings, 24 repetitions, paired 64-site brush sequence, capacity preflight and retained display lease as --brush. It independently resets the canonical fields, device replicas, source debt and mailbox before each of three sweeps. The original --brush option continues to execute only the first two sweeps. The three-policy mode reports all three independently; none is silently selected as the production default.

The exact scheduled counts per 864-frame sweep are:

| Quantity | Exact sparse | Coalesced 32 | Packed pair |
|---|---:|---:|---:|
| Required repair words | 17856 | 17856 | 17856 |
| Physically written words | 17856 | 41936 | 31616 |
| Repair batches | 13761 | 1721 | 108 |
| Repair upload bytes | 35712 | 83872 | 126464 |
| Repair verification readback bytes | 35712 | 83872 | 126464 |
| Additional patch/probe launches | 0 | 0 | 216 |

The packed path transmits 15,808 records and executes 108 nonempty repair batches. Each repair batch has one host-to-device upload and one device-to-host verification readback, so the repair-only transfer-call counts are 27,522, 3,442, and 216 respectively. Initial source uploads, coordinate/index preflight, capacity tests, final checks, table uploads and full frame readbacks are not included. The packed upload payload includes address metadata; it is deliberately not called the minimum canonical-word payload. These counts were calculated independently from the finite scheduled edit/debt sequence and are asserted by the prepared native harness. No timing improvement is inferred merely from those counts.

The capacity preflight also verifies the complete device source after every attempted brush, including the two disjoint capacity-sized aborts, zero-write repeat and zero-write undo. The packed path groups contiguous capacity supports into aligned pairs, using 2048 and 4096 records in the two nonempty preflight repairs. The three measured sweeps together specify 2,592 publications and 3,023,308,800 full-frame pixel comparisons. This is workload, not completed execution.

Measured intervals retain the same boundary: staging, repair/verification traffic, patch/probe launches if applicable, reservation, table upload, gather, full pinned RGB565 readback, synchronization, every-word comparison, commit and host mirror reconciliation. Expected CPU image preparation, startup, preflight, final checks, UI drawing, scheduling and monitor scanout are excluded. Both arithmetic and deadline gates remain explicit. Exit 3 means all selected parity sweeps completed but a sampled interval exceeded 2.50 ms; it is not a pass.

## 4. Native execution

From an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\bench_zeta_brush_packed.cmd 01
~~~

Accepts candidate IDs 01-06 or 08-14 (default 01). The guarded launcher builds the reference exporter and isolated HIP harness, generates a fresh depth-nine reference batch, then executes the three-policy work check on the selected baseline. The executable also accepts --brush-packed with a valid reference BMP or without a BMP for its deterministic patterned source. Missing dependencies, build failures, unexpected comparison failures and runtime errors stop the check without fallback. Native logs and generated images remain in a fresh build directory.

## 5. Evidence boundary

The packed record identity, disjoint ownership argument, abstract finite checks and scheduled counts are established in their stated scopes. Native source preparation and publication do not demonstrate HIP compilation, device correctness, real transfer latency, an optimal policy, interactive behavior, or 400 FPS. No active catalogue, provider pin, service, cache or frozen runner was changed. The previous native tests and full thirteen-candidate admission requirements remain pending.

## 6. Optional interactive brush preview

[BRUSH_PREVIEW.md](BRUSH_PREVIEW.md) connects deterministic clipped stroke coverage, exact canonical undo and the packed pair repair path to the separate verified-step Windows preview. The source and native test launchers are prepared; actual execution and production admission remain pending.
