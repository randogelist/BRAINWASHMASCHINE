# OZI_UPSF_COMMON_CLOCK_TORUS_NOTEBOOK

**Tier:** B-Tier structural/arithmetic notebook  
**Operator revision:** `ozi-upsf-common-clock-torus-v1`  
**Target:** native C17 CPU reference, fixed 1080 × 1080 raster  
**Claim boundary:** finite common-clock model only; no OZI, RH, UPSF, LINK, KINGS, PLSI, or Montgomery proof claim

## 1. Frozen operator

For even \(N\), let

\[
\widehat{\mathbb Z/N\mathbb Z}
=
\{0,1,\ldots,N/2-1,-N/2,\ldots,-1\}.
\]

The finite common-clock orbit of the delta state is

\[
\boxed{
 u_x^{(N)}(z)
 =
 \sum_k e^{-z|k|}e^{2\pi i kx/N},
 \qquad z=b+i t,
 \quad b\ge0.
}
\]

At \(z=0\), character orthogonality gives

\[
 u_x^{(N)}(0)=N\,\mathbf 1_{x=0}.
\]

For real \(b\), the total arithmetic mass is exactly

\[
\frac1N\sum_{x=0}^{N-1}u_x^{(N)}(b)=1.
\]

## 2. Closed finite sum

Put \(M=N/2\), \(\theta=2\pi x/N\), and \(q=e^{-b-it}\). Then

\[
\boxed{
 u_x^{(N)}(b+i t)
 =1+
 \sum_{k=1}^{M-1}(q e^{i\theta})^k+
 \sum_{k=1}^{M-1}(q e^{-i\theta})^k+
 (-1)^x q^M.
}
\]

Each sum is evaluated by

\[
\sum_{k=1}^{m}z^k=
\frac{z(1-z^m)}{1-z},
\]

with a short recurrence only when \(z\) is numerically indistinguishable from `1`. This gives constant work per pixel for the fixed 1080 × 1080 raster.

## 3. Notebook projection

The horizontal coordinate is the centered residue. The vertical coordinate is

\[
 b_0=0,
 \qquad
 b_y=\frac1N
 \left(N\log N\right)^{(y-1)/(N-2)}
 \quad(1\le y<N).
\]

The display value is

\[
 v_{y,x}
 =
 \frac{\log(1+\max(u_x^{(N)}(b_y),0))}
 {\log(1+N)}.
\]

This logarithmic readout is presentation-only; the TSV retains untransformed density statistics.

## 4. Tests

The native test checks:

1. the closed expression against direct DFT summation for multiple even sizes and complex times;
2. exact delta launch at \(z=0\);
3. mass preservation at six real times for \(N=1080\);
4. reflection symmetry for real time;
5. strict monotonicity and endpoint accuracy of the row-time schedule.

## 5. Relation to the frozen project identity

The notebook simulates the model semigroup associated with one positive clock generator. It visualizes the universal factor

\[
 e^{-z\mathbb L}
\]

that would occur in a common-clock refinement of

\[
\mathcal A_{X,H,T}^*\mathcal A_{X,H,T}\to I.
\]

It does not supply the arithmetic analysis operator \(\mathcal A_{X,H,T}\), the OZI phase data, the Ramanujan-shell covariance, or a receiver-faithfulness theorem. Those remain separate project inputs.
