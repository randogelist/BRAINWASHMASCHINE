# Native reference renderer (prepared, not compiled)

This opt-in renderer implements candidates 01, 09, 10, 11 and 12 from [the mathematical specification](README.md). It is isolated from the active native explorer. No external numerical packages, HIP runtime, live window, audio or slider state are required.

From a Windows checkout of the repository, run this single command in PowerShell:

~~~powershell
.\candidates\zeta-fractal-generators\render_reference.cmd
~~~

An optional single argument selects depth 1 through 9. The launcher uses the repository's FRAKTAL_CC / UCRT64 / PATH compiler convention, creates a fresh build directory, stops on compile or evaluation failure and prints the output path. It does not replace existing renders. It creates five SVGs only if all stages succeed; a failed run may retain partial outputs. No host execution has been observed for this revision.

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

## Rendering choices

- Depth: 9 by default (allowed range 1–9).
- 01, 10, 12: six roots of radius 0.55, initial edge length 1, contraction 0.695.
- 09: radius 7, 32 intervals per highest retained Fourier period, closure of the finite polyline explicitly enforced. At depth 9 there are 49,152 segments.
- 11: ordered matrix composition, six rotations about the common origin.
- 12: fixed-size real-symmetric Jacobi diagonalization. Absolute reconstruction, orthogonality and trace diagnostics must lie within the declared tolerances. An approximate negative eigenvalue below the magnitude threshold is reported and set to zero solely for display, followed by normalization; a larger negative eigenvalue fails the run. The exact Hankel operator and its strictly positive eigenvalues are unchanged. Relative accuracy of very small eigenvalues is not certified.
- Other four candidates each emit \(6(2^{d+1}-2)\) segments; 6,132 at depth 9.
- Separate per-candidate square auto-fit, 1080 x 1080 SVG viewBox, decimal-rounded coordinates, deterministic depth palette. These are new rendering defaults, not recovered original parameters. The SVG is a vector preview, not a verified native raster or a pixel match to the earlier artistic images.

## Evidence boundary

The integer algorithm and elementary identities have been specified on paper; the C source was prepared by static inspection. Startup checks and spectral residual diagnostics are included in source, not executed results. Still required: native compilation, independent numerical regression (including high-history phases), spectral accuracy audit, exact geometry/image tests, CPU/HIP equivalence and synchronized 2.50 ms frame measurement. No active catalogue integration, Lean verification, runner freeze, or performance claim.
