# Native reference renderer (prepared, not compiled)

This opt-in renderer implements all thirteen geometries (01–06 and 08–14) from [the mathematical specification](README.md). Entry 07 is the unifying generator and has no separate image. It is isolated from the active native explorer. No external numerical packages, HIP runtime, live window, audio or slider state are required.

From a Windows checkout of the repository, run this single command in PowerShell:

~~~powershell
.\candidates\zeta-fractal-generators\render_reference.cmd
~~~

An optional single argument selects depth 1 through 9. The launcher uses the repository's FRAKTAL_CC / UCRT64 / PATH compiler convention, creates a fresh build directory, stops on compile or evaluation failure and prints the output path. It does not replace existing renders. It creates thirteen SVGs on success; a failed run may retain partial outputs. All finite smoke regressions run before any SVG is written. No host execution has been observed for this revision.

## Fixed-point mathematical preparation

Let \(u=2^{-192}\). For integer \(s=2j+1>1\), put \(f_m=(m+1)^{-s}\) and \(\Delta f_m=f_m-f_{m+1}\). Euler's alternating-series transformation gives

\[
g_{k,m}=2^{-k}\Delta^k f_m,\qquad
\eta(s)=\sum_{k\geq0} g_{k,0}/2 .
\]

Indeed the integral representation of \(f_m\) as \(\Gamma(s)^{-1}\int_0^\infty t^{s-1}e^{-(m+1)t}\,dt\) shows \(0\leq\Delta^k f_m\leq1\); summing the geometric series inside the integral gives the eta function. The integral is used only in the proof, never in the implementation. Therefore the exact omitted eta tail after 176 terms is at most \(2^{-176}\).

The native C implementation uses seven 32-bit limbs to store nonnegative fixed-point values with 192 fractional bits and a spare integer limb. Initial divisions by \(m+1\), repeated \(s\) times, give \(\lfloor f_m/u\rfloor\) exactly (iterated floor division by positive integers). In the triangular recurrence \(g_{k+1,m}=(g_{k,m}-g_{k,m+1})/2\), the difference is projected onto the nonnegative axis before downward rounding. Since the exact difference is nonnegative, this projection cannot increase the error. If every entry at level \(k\) has error at most \((k+1)u\), the half-difference has error at most \((k+1)u\), and rounding adds at most \(u\). Induction gives the stated error bound at all levels. Summing the rounded half-terms contributes less than \(2^{14}u\) of error, including their final half-shift rounding.

Use the exact identity
\[
\zeta(s)=\eta(s)\sum_{q\geq0}2^{-q(s-1)} .
\]
The implementation accumulates fixed-point right shifts at multiples of \(s-1\) not exceeding 192. The geometric factor is at most \(4/3\), there are at most 97 terms, and the omitted geometric tail is less than \(2u\). Including the shift rounding, the total absolute error in the prepared zeta tail is conservatively less than \(2^{-170}\). This is an analytical bound for the specified integer algorithm, not a measured native test or a claim that the stored value is exactly the floor of zeta.

For the graded torus phase with history integer \(n<2^j\), at depth \(j\leq9\), \(n^j<2^{81}\). Repeated multiplication by \(n\) modulo \(2^{192}\) is exact on the six fractional limbs. The resulting circular phase error from zeta preparation is bounded by \(2^{-89}\) turns. Conversion to binary64 and evaluation of trigonometric functions introduce separate rounding errors. No platform-independent correctly rounded libm result or total pixel-error certification is claimed. The reduction avoids the loss of the fractional part from a direct floating-point multiplication by \(n^j\).

## Prime and normalized-resonance arithmetic

The prime variant uses the same fixed-point modular reduction with \(n=p_j\), the \(j\)-th prime. For \(j\leq9\), \(p_j^j\leq23^9<2^{41}\). The analytic phase-preparation error is less than \(2^{-129}\) turns before floating-point conversion.

For candidate 08 the chosen parameter is \(m=3\). Subtract \(2^{-s}\) exactly on the fixed-point grid from the prepared delta, then multiply by 3 exactly \(s\) times:
\[
A_{3,j}=3^{s_j}(\delta_j-2^{-s_j})=\sum_{n\geq3}(3/n)^{s_j}.
\]
The bound \(1<A_{3,j}\leq1+3/(s_j-1)\) keeps the entire normalized computation in the 224-bit storage range. Because \(3^{s_j}\leq3^{19}<2^{31}\), its analytic preparation error is less than \(2^{-139}\) before binary64 conversion. This specialization does not implement arbitrary \(m\).

## Independent regression fixtures

For \(s=19\), define the integer \(B=\sum_{n=2}^{1024}\lfloor 2^{240}/n^{19}\rfloor\). Then
\[
B/2^{240}\leq\delta_9\leq (B+1024)/2^{240}+1024^{-18}/18.
\]
Use integer powers and interval reduction for the phase \(\{n^9\delta_9\}\). The following reference values were independently calculated by exact integer division and the displayed rational interval, not by executing the renderer or reusing its Euler recurrence. None of these intervals crosses an integer boundary.

| \(n\) | Reduced phase (rounded binary64 reference) | Interval width, upper bound |
|---:|---:|---:|
| 511 | 0.47763421895603120 | \(8.7\times10^{-32}\) |
| 23 | 0.41305866833374300 | \(6.6\times10^{-44}\) |
| 257 | 0.42831678025290115 | \(1.8\times10^{-34}\) |

The independent finite smoke regressions compare these values within \(2\times10^{-15}\), check Fourier rotation away from the sample grid, compare the first two Möbius prefix maps to direct nested evaluation, check local affine commutator displacement, and compare the emitted Bernoulli point measure's characteristic function to the finite cosine product at one test frequency. Coordinate/identity comparisons use \(2\times10^{-12}\) absolute tolerance. These are finite regression checks, not a complete native numerical audit. All checks are prepared in C and have not yet been executed on the Windows host.

## Rendering choices

- Depth: 9 by default (allowed range 1–9).
- 01, 02, 03, 04, 05, 06, 08, 10, 12: six roots of radius 0.55, nominal initial edge length 1, contraction 0.695. The 06 lengths are modified by the exact reciprocal zeta factors.
- 02: common depth-dependent spiral drift. 03: five concentric rotated layers indexed 0–4. 04: area-preserving transform with k=1. 05: first nine primes. 06: Euler-product length law. 08: normalized resonance with m=3.
- 09: radius 7, 32 intervals per highest retained Fourier period, closure of the finite polyline explicitly enforced. At depth 9 there are 49,152 segments.
- 11: ordered matrix composition, six rotations about the common origin.
- 12: fixed-size real-symmetric Jacobi diagonalization. Absolute reconstruction, orthogonality and trace diagnostics must lie within the declared tolerances. An approximate negative eigenvalue below the magnitude threshold is reported and set to zero solely for display, followed by normalization; a larger negative eigenvalue fails the run. The exact Hankel operator and its strictly positive eigenvalues are unchanged. Relative accuracy of very small eigenvalues is not certified.
- 13: one unrotated affine-prefix tree with \(2^{d+1}-2\) segments, or 1,022 at depth 9. 14: \(2^d\) equally weighted point contributions, or 512 at depth 9; repeated endpoints retain multiplicity and are drawn as overlapping translucent circles.
- 03: \(5\cdot6(2^{d+1}-2)\) segments, or 30,660 at depth 9. All remaining tree candidates each emit \(6(2^{d+1}-2)\) segments, or 6,132 at depth 9.
- Separate per-candidate square auto-fit, 1080 x 1080 SVG viewBox, decimal-rounded coordinates, deterministic depth palette. These are new rendering defaults, not recovered original parameters. The SVG is a vector preview, not a verified native raster or a pixel match to the earlier artistic images.

## Evidence boundary

The integer algorithm and elementary identities have been specified on paper; the C source was prepared by static inspection. Startup checks and spectral residual diagnostics are included in source, not executed results. Still required: native compilation, independent numerical regression (including high-history phases), spectral accuracy audit, exact geometry/image tests, CPU/HIP equivalence and synchronized 2.50 ms frame measurement. No active catalogue integration, Lean verification, runner freeze, or performance claim.

## Optional time evolution

The reference also supports a reversible nonlinear time mode for every geometry. See [TIME_EVOLUTION.md](TIME_EVOLUTION.md) for the rational clock, invariant, cocycle law, four-piece cubic edge representation and the explicit interpolation error bound. The original static invocation is preserved. Time mode accepts a depth, tick and optional signed dyadic bend numerator. This is source preparation only; no native execution or performance evidence has been produced.

## Optional exact RGB565 transport

[PIXEL_TRANSPORT.md](PIXEL_TRANSPORT.md) specifies the discrete 1080 x 1080 torus lift, exact word-permutation isometry, arbitrary-setting cocycle, independent integer fixtures, optional BMP exporter and its unexecuted native admission checks. Use `render_rgb565.cmd` for the separate raster/transport reference batch; the original SVG-only launcher is unchanged.
