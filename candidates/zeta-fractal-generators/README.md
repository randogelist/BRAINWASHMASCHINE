# Zeta fractal generators

Revision: zeta-fractal-generators-v1  
Date: 2026-12-13  
Classification: mathematical candidate specification; not admitted to the active renderer.

This catalogue preserves the reconstructed odd-zeta branching construction and the thirteen numbered follow-up entries from the discussion (entry 07 is a unifying generator, not a distinct geometry). Entry 01 is the recovered mathematical rule, not an archived pixel-exact reconstruction. Entries 02–14 are explicit proposed extensions. All claims below are unconditional elementary identities for the defined objects. None depends on RH, BKQRH or OZI. The graded torus supplies a structural connection to OZI, not an implication of its conjectural distribution claims.

The artistic reference images are not numerical evaluations and do not constitute computational evidence. No native build, HIP comparison, performance benchmark, Lean verification or runner freeze is claimed.

## Common notation and rendering contract

Let \(j\geq1\), \(s_j=2j+1\), \(\delta_j=\zeta(s_j)-1=\sum_{n\geq2}n^{-s_j}\), \(\lambda=0.695\), and \(\theta_j=\pi/7+(\pi/5)\delta_j\). Write \(e^{ia}=\cos a+i\sin a\). Set \(\phi_r=2\pi r/6\) for \(r=0,\ldots,5\), and choose positive root radius \(R\) and initial length \(\ell_0\). The original discussion did not fix the exact original values of \(R,\ell_0\), palette or raster transform; a reproducible initial implementation may select \(R=0.55,\ell_0=1\) and record those choices as rendering defaults, not recovered facts.

For tree entries, draw the edge from each prefix endpoint to each one-symbol extension, not simply a line between consecutively enumerated leaves. Use deterministic traversal, root phase and fixed sample grid. Default depth \(d=9\): \(6(2^{d+1}-2)=6132\) segments and \(6\,2^d=3072\) leaves, counting multiplicity. Distinct mathematical endpoints may coincide. For entries which are point sets or curves use their own declared rendering semantics.

## 01 — ZETA_TORUS_FRACTAL (recovered baseline)

For \(\sigma\in\{-1,+1\}^d\),

\[
z_\sigma^{(r)}=Re^{i\phi_r}+\ell_0\sum_{j=1}^d
\lambda^{j-1}e^{i(\phi_r+\sum_{q=1}^j\sigma_q\theta_q)}.
\]

Equivalent native recurrence: start \((z,\alpha,L)=(Re^{i\phi_r},\phi_r,\ell_0)\), and for each sign emit the child
\[
\alpha'=\alpha+\sigma_j\theta_j,\qquad z'=z+Le^{i\alpha'},\qquad L'=\lambda L.
\]
Use real/imaginary scalar coordinates. Rotation by \(\pi/3\) permutes the six roots exactly. Uniform endpoint truncation error is at most \(\ell_0\lambda^d/(1-\lambda)\).

## 02 — ZETA_SPIRAL_FRACTAL

Set
\[
\omega_j=\frac{\pi}{11}2^{s_j}\delta_j.
\]
In 01 replace the angular step by \(\sigma_j\theta_j+\omega_j\). The common drift is asymptotically \(\pi/11\) because
\[
2^s(\zeta(s)-1)=1+\sum_{n=3}^{\infty}(2/n)^s\longrightarrow1.
\]
The remainder is between zero and \(2/(s-1)\) by the decreasing-function integral bound. Render as prefix edges.

## 03 — ZETA_CONCENTRIC_FRACTAL

Let \(\mathcal F_\zeta\) be the baseline tree (finite depth, or its closure at infinite depth). Set \(\mu=1/\zeta(3)\) and \(\alpha=2\pi(\zeta(5)-1)\). Define
\[
\mathcal F=\bigcup_{m\geq0}\mu^m e^{im\alpha}\mathcal F_\zeta .
\]
For a compact infinite-layer version include the limiting point 0 (equivalently take closure). For finite \(M\), draw layers \(0,\ldots,M\). If the baseline lies in a disk of radius \(B\), omitted layers lie within \(\mu^{M+1}B\) of 0. No new arithmetic conjecture.

## 04 — ZETA_CRYSTALLINE_FRACTAL

For a fixed integer \(k\geq1\), set \(u=\zeta(2k+1)\) and
\[
T_k(x+iy)=x/u+iuy,\qquad \mathcal F_{\mathrm{crystal},k}=T_k(\mathcal F_\zeta).
\]
The real-linear determinant is \((1/u)u=1\). This preserves planar Lebesgue area; it does not assert that the baseline has positive area. Apply the transform to every endpoint and edge.

## 05 — ZETA_PRIME_FRACTAL

Let \(p_j\) be the \(j\)-th prime. Replace the angle in 01 by
\[
\theta_j^{\rm prime}=\frac{\pi}{7}+\frac{\pi}{5}\sin(2\pi p_j^j\zeta(s_j)).
\]
Since \(p_j^j\) is an integer, the phase can equivalently use \(p_j^j\delta_j\) reduced modulo one. A direct binary64 evaluation can lose its fractional part; accurate native phase reduction is an open implementation obligation.

## 06 — ZETA_EULER_PRODUCT_FRACTAL

Replace the lengths in 01 by
\[
L_j=\ell_0\lambda^{j-1}\prod_{q=1}^{j}\zeta(s_q)^{-1}
=\ell_0\lambda^{j-1}\prod_{q=1}^{j}\prod_{p\ \mathrm{prime}}(1-p^{-s_q}).
\]
The Euler products converge absolutely for these exponents. Since each factor is positive and at most one, \(0<L_j\leq\ell_0\lambda^{j-1}\). The original tail bound remains valid. Recurrence: \(L_1=\ell_0/\zeta(3)\), \(L_{j+1}=\lambda L_j/\zeta(s_{j+1})\).

## 07 — MASTER_GENERATOR (unifying identity)

\[
\mathcal Z_d^{(r)}(\sigma)=T\left[Re^{i\phi_r}+
\sum_{j=1}^{d} L_j
e^{i(\phi_r+\sum_{q=1}^j(\sigma_q\theta_q+\omega_q))}\right].
\]
The branch angle, common drift, length law, root phase and final deformation are independent controls. Assume \(\sum_j|L_j|<\infty\), all angle increments are real and \(T\) is continuous on the containing closed disk. The partial sums converge uniformly over the compact infinite binary sequence space by the tail estimate \(\sum_{j>d}|L_j|\). Each finite-prefix map is continuous in the product topology, so the endpoint limit is continuous and its image compact. Uniform continuity of \(T\) preserves uniform convergence. The same proof allows real angles depending on a finite prefix, as in 10. For Lipschitz \(T\) with constant \(C\), the transformed error is at most \(C\sum_{j>d}|L_j|\).

## 08 — ZETA_RESONANCE_FRACTAL

Fix an integer \(m\geq2\). Define the normalized series remainder
\[
A_{m,j}=m^{s_j}\left(\zeta(s_j)-\sum_{n=1}^{m-1}n^{-s_j}\right)
=\sum_{n=m}^{\infty}(m/n)^{s_j}.
\]
Replace the angle by
\[
\theta_j^{(m)}=\frac{\pi}{7}+\frac{\pi}{5}\sin(2\pi A_{m,j}).
\]
The bound \(0\leq A_{m,j}-1\leq m/(s_j-1)\) proves \(A_{m,j}\to1\) for fixed \(m\). Compute from the positive remainder, not subtraction of near-equal zeta and partial sums. Render prefix edges.

## 09 — ZETA_FOURIER_WREATH

Use a continuous periodic curve, not a binary tree:
\[
Z(t)=e^{it}\left[R+\sum_{j=1}^{\infty}
\lambda^{j-1}2^{s_j}\delta_j\cos(6\cdot2^{j-1}t)\right].
\]
The amplitudes are bounded by \(2\lambda^{j-1}\), hence the series converges uniformly. For \(R>2/(1-\lambda)\) the radius is strictly positive. The identity
\[
Z(t+\pi/3)=e^{i\pi/3}Z(t)
\]
holds term by term. Truncation error after \(d\) terms is at most \(2\lambda^d/(1-\lambda)\). Render a closed polyline with a documented finite sample grid, checking that the highest retained frequency is adequately resolved. A specific Hausdorff dimension is not asserted.

## 10 — ZETA_GRADED_TORUS_FRACTAL

For a binary history \(b_1,\ldots,b_j\), start \(n_0=0\) and update \(n_j=2n_{j-1}+b_j\). Put \(\sigma_j=2b_j-1\). Use
\[
\theta_j(b_1,\ldots,b_j)=\frac{\pi}{7}+\frac{\pi}{5}
\sin(2\pi n_j^j\zeta(s_j))
\]
in the prefix recurrence of 01. The integer product in the phase can again use \(\delta_j\); when \(n_j=0\) the sine is zero. This encodes history-dependent angles through the graded torus action
\[
\Phi_n(x_1,\ldots,x_N)=(nx_1,n^2x_2,\ldots,n^Nx_N),\quad
\Phi_n\Phi_m=\Phi_{nm}
\]
on \((\mathbb R/\mathbb Z)^N\) for nonnegative integers \(n,m\). It does not assert equidistribution of those phases. The phase-reduction obligation in 05 applies here as well.

## 11 — ZETA_MOBIUS_FRACTAL

Set \(a_j=\delta_j/2\) and define
\[
F_{j,\sigma}(z)=\lambda e^{i\sigma\theta_j}\frac{z+\sigma a_j}{1+\sigma a_jz}.
\]
Use the ordered prefix composition \(z_\sigma=F_{1,\sigma_1}\circ\cdots\circ F_{d,\sigma_d}(0)\). Draw edges between these prefix endpoints (optionally rotate the complete tree through the six root phases; this is a declared display choice). The order is part of the mathematical definition.

On the closed unit disk, the real-parameter fractional-linear factor maps the disk to itself. For all \(j\), \(\delta_j\leq\delta_1\leq2^{-3}+\int_2^\infty x^{-3}\,dx=1/4\), so \(a_j\leq1/8\). The derivative bound is
\[
\sup_{|z|\leq1}|F'_{j,\sigma}(z)|
\leq\lambda\frac{1+a_j}{1-a_j}
\leq\frac97\lambda=:c<1.
\]
The disk is convex, giving a uniform Lipschitz constant \(c\). Each composition maps the disk into itself. Any deeper endpoint after the first \(d\) maps differs from the \(d\)-prefix endpoint by at most \(c^d\); the latter applies those same maps to 0. Therefore the infinite prefix limit exists uniformly and defines a compact endpoint set. A forward iteration in the opposite composition order is a different operator.

## 12 — ZETA_HANKEL_FRACTAL

For \(N\geq1\), define the real symmetric matrix
\[
H_N=[\delta_{a+b+1}]_{a,b=0}^{N-1},\quad
v_N(n)=(1,n^{-2},\ldots,n^{-2(N-1)})^T .
\]
Its exact Gram identity is
\[
H_N=\sum_{n=2}^{\infty}n^{-3}v_N(n)v_N(n)^T .
\]
For nonzero \(x\), the polynomial \(P(t)=\sum_{a=0}^{N-1}x_at^a\) cannot vanish at all distinct \(n^{-2}\). Thus \(x^TH_Nx=\sum_{n\geq2}n^{-3}|P(n^{-2})|^2>0\). In particular all eigenvalues \(\eta_{N,1}\geq\cdots\geq\eta_{N,N}>0\) and
\[
\theta_{N,j}=2\pi\eta_{N,j}/\operatorname{Tr}(H_N),\qquad
\sum_{j=1}^{N}\theta_{N,j}=2\pi .
\]
Use these angles at the \(N\) levels of the baseline tree with \(d=N\). This is a finite-dimensional family; no infinite-dimensional spectral limit is asserted. Ill-conditioning, small eigenvalues and stable tail evaluation require a native numerical audit.

## 13 — ZETA_COMMUTATOR_FRACTAL

Let
\[
F_{j,\pm}(z)=\lambda e^{\pm i\theta_j}z\pm\delta_j.
\]
For a fixed level the affine maps have the exact displacement
\[
F_{j,+}\circ F_{j,-}(z)-F_{j,-}\circ F_{j,+}(z)
=2\delta_j(1-\lambda\cos\theta_j)>0.
\]
Indeed the linear parts of both compositions are \(\lambda^2z\); subtract their constant parts. As a deterministic display choice define the tree by ordered prefix compositions applied to 0, as in 11. The contraction factors give a uniform endpoint bound since \(\sum_j\lambda^{j-1}\delta_j<\infty\). Render prefix edges; optionally highlight paired local two-step displacements without changing the operator.

## 14 — ZETA_BERNOULLI_FRACTAL

Define the signed sum
\[
Z_\sigma=\sum_{j=1}^{\infty}\sigma_j\lambda^{j-1}e^{2\pi i\zeta(s_j)}.
\]
Use the independent equiprobable signs to define the planar probability law \(\mu_\zeta\). With the convention \(\widehat\mu(\xi)=\int e^{-2\pi i\operatorname{Re}(\bar\xi z)}\,d\mu(z)\), independence gives
\[
\widehat\mu_\zeta(\xi)=
\prod_{j=1}^{\infty}
\cos\!\left(2\pi\lambda^{j-1}
\operatorname{Re}(\bar\xi e^{2\pi i\zeta(s_j)})\right).
\]
The finite products converge to this transform by dominated convergence of the exponentials and uniform convergence of the signed sums. The support is contained in the disk of radius \(1/(1-\lambda)\). For a finite depth, render the \(2^d\) signed endpoints with equal weight, counting multiplicity, or a separately labelled point density. The endpoint truncation error is at most \(\lambda^d/(1-\lambda)\). No assertion of singularity or absolute continuity of the law is made.

## Native arithmetic preparation

The stable tail bound for every integer cutoff \(M\geq2\) and \(s>1\) is
\[
0\leq \sum_{n=M+1}^{\infty}n^{-s}\leq M^{1-s}/(s-1).
\]
Normalized tails can be evaluated directly by ratios before applying the same bound, avoiding catastrophic cancellation in \(\zeta(s)-1\). Do not use the subtraction of a rounded zeta value from one for high exponents. For integer phase multiplier \(Q\), the error before reduction is at most \(Q\) times the zeta-tail error, plus arithmetic error. A small absolute error in zeta alone does not certify the reduced phase. Entries 05 and 10 therefore need bounded native multi-limb or otherwise certified phase preparation at the selected depth; the precision policy must be explicit, not silently simplified. For 12, use a real-symmetric eigensolver with a documented residual/trace audit and preserve the exact definition independently of numeric clipping. The evaluator should use fixed arithmetic and deterministic rounding, without quadrature or numerical integration in operator/control maps.

Separate mathematical coordinates from display colour, bloom, line thickness and viewport. These are not arithmetic identities. For time evolution, any explicit parameter path must be recorded with the revision and preserve the frozen operator at its neutral setting; no time law is frozen by this specification.

## Admission checklist (not yet executed)

- [ ] Native C17 independent CPU reference under `logic/`, with explicit scalar arithmetic and documented range/rounding.
- [ ] Candidate-specific tests: baseline segment count and rotation, normalized tail intervals, area determinant, Fourier rotation/truncation, graded composition, Mobius contraction/order, Hankel positivity and angle sum, commutator displacement, Bernoulli finite-product identity.
- [ ] Certified precision for prime/graded phases and stable spectral evaluation.
- [ ] Matching plain AMD HIP device implementation and CPU/GPU equivalence on fixed sample patterns.
- [ ] Full 1080 x 1080 image tests and synchronized 2.50 ms frame benchmark (400 FPS target); report every miss.
- [ ] Only after verified admission, add to the active model catalogue and live review batch. No runner freeze is authorized by this source-only publication.

Suggested first five structurally distinct review candidates: 01 baseline, 09 Fourier curve, 10 graded-history tree, 11 Mobius tree, 12 Hankel spectral tree. This order is a proposal, not a launched presentation or a change to the current review.

## Standalone native reference

See [REFERENCE.md](REFERENCE.md) for the thirteen-geometry C17 reference batch, its fixed-point arithmetic and analytical error bounds, the Windows launcher, and the unexecuted admission checks. This is a prepared source-only renderer, not an active CPU/HIP operator or performance result.
