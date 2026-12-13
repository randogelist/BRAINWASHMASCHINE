# Thirteen-geometry native transport work check

Revision: zeta-batch-admission-v1. Scope: deterministic finite reference generation, native RGB565 baseline/export readback, exact AMD HIP transport parity and the sampled synchronized transport budget. This is a prepared source and work-check procedure, not a completed native run or admission to the active explorer.

## 1. Factor the coordinate and image checks

For each admissible setting \(a=(t,b)\), let \(J_a(i)\) be the original CPU inverse source index of destination index \(i\). For any source field \(f_j\), its exact transported word is
\[
(\mathcal U_a f_j)[i]=f_j[J_a(i)] .
\]
This relation factors the verification: \(J_a\) depends on the setting, not on the fractal, color or input field. Check the optimized device index against the original unfused CPU inverse over the entire lattice at every sampled setting, including the independent CPU forward/inverse consistency check. Then retain only the original CPU index relation, never the device-generated relation, as the expected gather index for all baselines. This preserves the mathematical operator and eliminates twelve redundant full coordinate sweeps.

The native HIP module, stream, device buffers and pinned staging are opened once. Each baseline is read and uploaded separately; the next baseline is not processed until the previous baseline's comparisons have finished. The CPU expected word arrays are regenerated from the cached CPU indices and that baseline's words. Every output word is still compared, so the common coordinate proof does not substitute for device image parity.

For the 36 control settings, the CPU index cache consumes 167,961,600 bytes. The expected images for one source consume 83,980,800 bytes. Two further unpinned RGB565 frames consume 4,665,600 bytes. Total for those four heap allocations: 256,608,000 bytes, independent of the number of source images. Device buffers, pinned tables and pinned readback storage are additional. Allocation failure stops the check rather than reducing the scope.

## 2. Source-bound generated raster checks

The single-command launcher compiles the existing C17 reference with its RGB565 option and the native HIP work-check executable. It creates a fresh directory, executes the reference at depth 9, tick 128 and bend numerator +256, and preserves every SVG, baseline BMP and transported BMP with the associated reference diagnostics. It does not import an artistic reference image or substitute another candidate.

The benchmark's batch mode consumes exactly the thirteen numbered baseline BMPs (01–06 and 08–14) and their matching transported BMPs at that fixed anchor setting. Every BMP is validated against the earlier exact 1080 x 1080, top-down 16-bit layout and file size. For each candidate, compare all words of the separately saved CPU-transported BMP against the original CPU inverse index gather. This is a serialization/readback and arithmetic consistency test, not an independent proof of baseline fractal raster quality. The reference renderer's own arithmetic checks run first. The exact BMP pair names are fixed by the reference export contract.

## 3. Native work-check workload

| Stage | Full-resolution workload |
|---|---:|
| Original CPU/GPU inverse-index parity | 36 settings, 41,990,400 positions |
| Exported transported BMP readback parity | 13 images, 15,163,200 words |
| Untimed warm gather parity | 468 frames |
| Timed gather parity | 11,232 frames |
| Timed pixel-word comparisons | 13,101,004,800 words |

The timed sweep visits the same twelve ticks and three bend numerators as the existing transport benchmark, 24 repetitions per setting and 13 images. Table packing, table upload, GPU dispatch, readback, stream synchronization, and host copy are included in every measured frame. The baseline image is resident during each sweep. The baseline upload, zeta preparation, baseline generation, initial rasterization, CPU expectation preparation, validation outside the timed interval, module compilation and display painting are excluded. The 2.50 ms per-frame limit is unchanged. Record every missed deadline, finish the sampled timing sweep if arithmetic remains correct, and fail the final budget gate if any deadline is missed.

The coordinate index parity is checked once per setting, not once per candidate. This is a mathematical source-independence reduction, not a relaxation of CPU/GPU comparison tolerances. It does not establish an exhaustive performance bound across all ticks, bends or input data.

## 4. Single command

From the repository root in an updated Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\admit_zeta_batch.cmd
~~~

No arguments are needed. The compiler selection and AMD HIP/COMGR DLL requirements are identical to the existing native reference and benchmark. The launcher retains build logs, reference results, all 39 exports, and the complete HIP work-check log in the new build directory. It reports per-candidate timing summaries and aggregate status. The existing single-image or patterned-field benchmark launcher remains available. The new benchmark executable also accepts a direct --batch export-directory argument for a complete compatible anchor export set; the guarded launcher constructs the set freshly rather than using unverified old images.

Exit 0 = all sampled transport checks and all sampled deadlines passed; 1 = build, allocation, execution or validation failure; 2 = invalid invocation or missing required driver DLLs; 3 = native sampled transport parity completed but at least one deadline was missed. Missing or partial logs are not a pass. No automatic retry, remote polling, fallback, hash calculation, active catalogue integration, live presentation, runner freeze or provider pin adoption occurs.

## 5. Remaining obligations

Native execution of this revision is pending. A successful observed run would establish the sampled offline reference/export and transport work check, including exact word parity and the transport-only budget. It would not certify the underlying mathematical conjectures, visually validate the initial rasters, establish the complete live renderer's frame time, or authorize a freeze. Subsequent work needs native output review, complete interactive input/display integration, frame scheduling and synchronized end-to-end benchmark evidence.
