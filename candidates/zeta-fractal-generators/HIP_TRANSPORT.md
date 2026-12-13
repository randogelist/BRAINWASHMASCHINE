# Native HIP admission candidate: fused RGB565 transport

Revision: zeta-pixel-hip-v1. Scope: the exact word-permutation transport of [PIXEL_TRANSPORT.md](PIXEL_TRANSPORT.md). This is an isolated source-only AMD HIP implementation and work-check harness. No actual Windows compilation, device parity or frame-deadline measurement has been observed. It does not modify the active explorer.

## 1. Exact fusion of the inverse

Write \(H_f(x,y)=(C(x+f(y)),y)\) for any horizontal table \(f\), and define \(V_f\) similarly. Here \(C\) is the centered reduction modulo 1080. The defining integer permutation is
\[
P=S_k^{-1}Q^qH_hV_vH_hS_k,\qquad S_k=H_k,
\]
with exactly the rounding and three tables from the original C17 reference. Its inverse is
\[
P^{-1}=H_{-k}H_{-h}V_{-v}H_{-h}Q^{-q}H_k .
\]
For every pair of integer tables, \(H_fH_g=H_{f+g}\) because the y argument is unchanged and centered reduction preserves the residue class. Thus
\[
P^{-1}=H_{-(h+k)}V_{-v}H_{-h}Q^{-q}H_k .
\]
When \(q=0\), it reduces further:
\[
P^{-1}=H_{-(h+k)}V_{-v}H_{k-h}.
\]
The fusions add already rounded integer shifts; they do not round sums of real shifts, change the quadrant convention, or approximate the reference inverse. All prior permutation, histogram, isometry and cocycle identities remain valid without modification.

The four packed tables are
\[
A(y)=\begin{cases}k(y)-h(y)&q=0\\k(y)&q\ne0,\end{cases}
\qquad h(y),\quad v(x),\quad B(y)=h(y)+k(y).
\]
Use exactly the original native table preparation for \(k,h,v\). With the old bounds \(|k|\leq329, |h|\leq539, |v|\leq540\), both sums/differences fit signed 16-bit integers and have absolute value at most 868. Adding or subtracting any packed shift from a centered coordinate yields an integer in \([-1408,1407]\). A single addition of 1080 for an input below -540, or subtraction of 1080 for an input at least 540, therefore implements centered modulo exactly. Quarter rotations use only swaps and centered negation. The device does not need integer division for centered reduction.

For \(q\ne0\) the resulting device inverse takes four table reads; for \(q=0\) it takes three. The branch depends only on the common quadrant argument, not on pixels. The extra packed table costs 2160 bytes relative to the original three tables: total 8640 bytes, separate from the quadrant kernel argument. This is a count of the implemented arithmetic steps, not a predicted speedup.

## 2. Device contract and evidence path

[pixel_transport.hip](pixel_transport.hip) provides two standalone entry points: the full inverse-index probe and the RGB565 gather. Both call the same fused scalar inverse. A work item decodes its own destination index, computes exactly one source index, and either writes the source index as a 32-bit integer or gathers one 16-bit color word. It never writes to the source buffer. No atomics, numerical integration, floating point, interpolation or cross-thread synchronization are required. The host gives the kernel an immutable packed table for the duration of a launch. The output is stored in a separate buffer.

[pixel_hip_bench.c](pixel_hip_bench.c) reuses the repository's Windows AMD HIP 7 / COMGR 3 C-ABI compiler interface, using a distinct module and no active renderer changes. The compiler helper loads its ordinary repository header inputs; launch from the repository root, even though the new device code itself does not include them. The host follows the existing HIP R0600 x64 device selection and ABI projection; actual installed runtime compatibility is a pending native check.

The check has two separate phases:
- At 36 settings (12 ticks including endpoints and quadrant seams, three bend numerators -256, 0, +256), compare every one of the 1,166,400 GPU inverse indices against the original unfused CPU inverse. Also compare the CPU forward map at that index to the destination. This checks 41,990,400 positions and can detect incorrect coordinates even when source colors repeat. For each setting, run one untimed gather and compare every output word against the original CPU reference.
- Cycle through all 36 settings for 24 repetitions, producing 864 timed full-resolution gathers. Each measurement begins before packing the current tables, includes host preparation, table upload, device launch, RGB565 readback, stream synchronization, and host copy out of pinned staging. Compare every output word to the precomputed CPU result after the timed interval. Report each timing and deadline miss, total/mean/max, and separate parity and timing statuses. Timer failures, runtime errors and mismatches fail closed. Any missed 2.50 ms deadline makes the final work-check exit nonzero (3) even if all outputs are exact. No retry or fallback is automatic.

Source input is either a deterministic patterned RGB565 field or one supplied, previously generated baseline BMP from the native reference exporter. The baseline image is uploaded once before the sweep and stays resident; the timing does not include baseline zeta geometry generation or rasterization, module compilation, untimed CPU reference preparation, full-frame comparison, or window painting. A pass here would establish the sampled **transport** budget, not the complete interactive renderer budget, and not a universal bound on all possible settings or hardware.

## 3. One-command native test

From an updated BRAINWASHMASCHINE Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\bench_rgb565_hip.cmd
~~~

An optional path to one existing RGB565 baseline BMP is accepted; the loader requires the preceding reference's exact top-down 1080x1080, 16-bit BI_BITFIELDS layout and complete payload. With no argument, the patterned input is used. Neither mode modifies the source BMP. The launcher creates a fresh build directory, retains compilation and work-check logs, and reports the result. It uses the repository's existing compiler selection and installed AMD driver DLLs. Missing dependencies are an explicit failure, not a fallback. No window is launched.

Exit classifications: 0 = full sampled transport parity and deadline success; 1 = compilation/runtime/validation failure; 2 = invalid invocation or missing required runtime; 3 = at least one deadline miss despite completing all sampled word comparisons. The full log is retained for native evidence inspection; no hash, digest or remote polling is performed.

## 4. Status and remaining admission gates

The fusion and bound are exact on-paper derivations. The device code, native work-check source and launcher are prepared; actual HIP compilation, symbol resolution, exhaustive index probe execution, pixel parity and timing results are all pending. The 2.50 ms target remains unchanged. No performance number, freeze branch, provider-pin adoption, Lean verification, production admission or modification of the existing explorer follows from source publication. After verified native transport results, validate the thirteen real baselines and integrate a separately measured complete interactive path.

## 5. Full thirteen-geometry work check

[BATCH_ADMISSION.md](BATCH_ADMISSION.md) extends the standalone harness to all thirteen actual generated reference rasters, reusing the checked original CPU inverse index relation and the single HIP module. The opt-in `admit_zeta_batch.cmd` builds and executes both reference export and the native transport work check; the source is prepared and native execution remains pending. The prior 864-frame single-source mode remains available.
