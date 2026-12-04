# RHO_DYADIC_PROPER_TIME_BINOMIAL_KERNEL

**Tier:** B-Tier analytical candidate  
**Operator revision:** `rho-dyadic-proper-time-binomial-kernel-v1`  
**Target branch:** `main`  
**Implementation status:** reference arithmetic prepared; not compiled or benchmarked

## 1. Purpose

This candidate reduces the relativistic harmonic-oscillator detector geometry to a native scalar kernel that can be implemented in C17 and plain HIP without `<math.h>`.

The hot evaluator uses only:

```text
addition
subtraction
multiplication
division
integer loops
comparisons
```

It uses no square root, exponential, logarithm, power function, trigonometric function, special function, numerical derivative, quadrature, matrix exponential, eigenvalue solver or per-mode state array.

The reduction is designed to follow the repository's frozen-runner architecture:

```text
freeze the operator
→ evaluate an independent scalar arithmetic core
→ form analytic observables
→ test CPU/HIP equivalence
→ benchmark
→ only then admit or freeze
```

## 2. Relativistic mass-squared generator

For the positive-magnitude Dirac-oscillator tower,

\[
E_n^2=m^2c^4+2mc^2\hbar\omega n.
\]

The implementation works with the dimensionless proper-time generator

\[
Q=N+\nu,
\qquad \nu\in\{0,1\}.
\]

The selector `nu` has the following meaning:

- `nu = 0`: the oscillator vacuum is present;
- `nu = 1`: the represented tower is shifted to the vacuum-orthogonal sector.

The physical invariant recovered from an occupied level `q` is

\[
E_q^2=m^2c^4+2mc^2\hbar\omega q.
\]

The arithmetic kernel returns information about the integer spectral level `q`; the presentation layer may later attach physical units.

## 3. Exact dyadic proper-time semigroup

Freeze one proper-time step as

\[
T=2^{-Q}=e^{-(\log2)Q}.
\]

After `k` steps,

\[
T^k|n\rangle=2^{-k(n+\nu)}|n\rangle.
\]

Put

\[
p=2^{-k}.
\]

The implementation obtains `p` by repeated multiplication by `0.5`. No exponential or logarithm is evaluated.

For the frozen range

\[
0\le k\le32,
\qquad 1\le M\le16,
\qquad \nu\in\{0,1\},
\]

the spectral factors remain comfortably representable after the projective input normalization described below.

## 4. Finite Schwinger oscillator state

Take two homogeneous complex amplitudes `U,V` and set

\[
X=|U|^2,\qquad Y=|V|^2.
\]

For fixed total occupation `M`, use the two-mode Schwinger state

\[
|\Psi_M(U,V)\rangle=
\frac{(Ua^\dagger+Vb^\dagger)^M}
{\sqrt{M!(X+Y)^M}}|0\rangle.
\]

Its occupation probabilities are

\[
P_M(n)=
\frac{\binom MnX^nY^{M-n}}{(X+Y)^M},
\qquad 0\le n\le M.
\]

The state is projective: multiplying `(U,V)` by one common nonzero scalar does not change any normalized result.

For a renderer, `U` and `V` may be generated from two fixed foci and an integer pixel coordinate. The arithmetic core requires only the nonnegative values `X` and `Y`.

Before evaluating powers, divide both `X` and `Y` by

\[
\max(X,Y).
\]

This common projective normalization leaves all reported ratios unchanged and keeps the finite powers in a small range. It requires no square root.

## 5. Closed detector generating function

The detector value after `k` proper-time steps is

\[
Z_k=
\sum_{n=0}^MP_M(n)2^{-k(n+\nu)}.
\]

By the binomial theorem,

\[
\boxed{
Z_k=
\frac{p^\nu(Y+pX)^M}{(X+Y)^M}.
}
\]

All geometric observables below are homogeneous ratios, so the common denominator `(X+Y)^M` is omitted in the kernel. Define the homogeneous representative

\[
\widehat Z_k=p^\nu(Y+pX)^M.
\]

Set

\[
A=Y+pX,
\qquad
B=Y+\frac p2X,
\qquad
C=Y+\frac p4X.
\]

Then three consecutive detector values are

\[
\boxed{
\begin{aligned}
Z_0&=p^\nu A^M,\\
Z_1&=(p/2)^\nu B^M,\\
Z_2&=(p/4)^\nu C^M.
\end{aligned}
}
\]

Only three small integer powers are needed. They are evaluated by exponentiation by squaring.

## 6. Discrete conformal quantum geometry

Define the one-step effective defect

\[
\varepsilon_k=
\frac{Z_k}{Z_{k+1}}-1
=
\frac{Z_k-Z_{k+1}}{Z_{k+1}}.
\]

Define the order-two Hankel determinant

\[
\boxed{
D_k=Z_kZ_{k+2}-Z_{k+1}^2.
}
\]

For a positive spectral mixture, `D_k >= 0`.

A direct calculation gives

\[
\varepsilon_k-\varepsilon_{k+1}
=
\frac{D_k}{Z_{k+1}Z_{k+2}}.
\]

Define the relative depletion

\[
\boxed{
\chi_k=
\frac{D_k}
{Z_{k+2}(Z_k-Z_{k+1})}.
}
\]

Then the exact recursion is

\[
\boxed{
\varepsilon_{k+1}=(1-\chi_k)\varepsilon_k.
}
\]

Consequently,

\[
\boxed{
\varepsilon_K=
\varepsilon_0
\prod_{j=0}^{K-1}(1-\chi_j).
}
\]

This is the discrete no-transcendental counterpart of the continuous relative-variance threshold identity

\[
\delta=m_0\exp\left(-\int V/m\right).
\]

The implementation requires neither the exponential nor the logarithm because the multiplicative product is native.

## 7. Exact positive factorization of curvature

The linear forms satisfy

\[
AC-B^2=\frac{pXY}{4}.
\]

Therefore

\[
\boxed{
D_k=
\frac{p^{2\nu+1}XY}{4^{\nu+1}}
\sum_{j=0}^{M-1}
(AC)^{M-1-j}(B^2)^j.
}
\]

Every factor and every summand is nonnegative. The kernel does not compute curvature by subtracting two nearly equal products.

Define the divided-difference polynomial

\[
\operatorname{DD}_M(u,v)=
\sum_{j=0}^{M-1}u^{M-1-j}v^j.
\]

It is evaluated by the recurrence

```text
term = 1
sum  = 0
repeat M times:
    sum  = u*sum + term
    term = v*term
```

Then

\[
D_k=
\frac{p^{2\nu+1}XY}{4^{\nu+1}}
\operatorname{DD}_M(AC,B^2).
\]

## 8. Positive one-step loss

For `nu = 0`,

\[
Z_0-Z_1=A^M-B^M
\]

and

\[
\boxed{
Z_0-Z_1=
\frac{pX}{2}
\operatorname{DD}_M(A,B).
}
\]

For `nu = 1`,

\[
Z_0-Z_1=p(A^M-B^M/2).
\]

Use the manifestly positive form

\[
\boxed{
Z_0-Z_1=
\frac p2
\left[
A^M+(A-B)\operatorname{DD}_M(A,B)
\right].
}
\]

Thus the loss and curvature both have cancellation-resistant positive arithmetic realizations.

## 9. Spectral threshold encoded by powers of two

For a finite state whose lowest occupied generator level is `q`,

\[
\frac{Z_{k+1}}{Z_k}\longrightarrow2^{-q}
\]

and hence

\[
\varepsilon_k\longrightarrow2^q-1.
\]

The implementation does not evaluate `log2`. Since `q` belongs to a finite integer range, it is identified by comparison with the table

```text
1, 2, 4, 8, ..., 2^(M+1).
```

For the specific binomial state:

- if `Y > 0`, the lowest occupation is `n = 0`, so `q = nu`;
- if `Y = 0` and `X > 0`, the state is concentrated at `n = M`, so `q = M + nu`.

The corresponding physical invariant is

\[
E_q^2=m^2c^4+2mc^2\hbar\omega q.
\]

## 10. Native arithmetic contract

The reference kernel accepts

```text
X >= 0
Y >= 0
not both zero
1 <= M <= 16
nu in {0,1}
0 <= k <= 32
```

and returns

```text
Z_k
Z_(k+1)
Z_(k+2)
one-step loss
Hankel curvature
relative depletion chi_k
effective defect epsilon_k
valid flag
```

The kernel may projectively normalize `X,Y` before evaluation. The returned `Z` values are then homogeneous representatives rather than the unscaled detector magnitudes; all dimensionless geometric outputs remain unchanged.

The arithmetic core uses no `<math.h>` and no complex type.

## 11. Exact test vectors

### Vector A

```text
X=1, Y=1, M=1, nu=0, k=0
```

Expected:

\[
Z_0=2,
\quad Z_1=3/2,
\quad Z_2=5/4,
\]

\[
Z_0-Z_1=1/2,
\quad D_0=1/4,
\]

\[
\varepsilon_0=1/3,
\quad \chi_0=2/5.
\]

### Vector B

```text
X=1, Y=1, M=1, nu=1, k=0
```

Expected:

\[
Z_0=2,
\quad Z_1=3/4,
\quad Z_2=5/16,
\]

\[
Z_0-Z_1=5/4,
\quad D_0=1/16,
\]

\[
\varepsilon_0=5/3,
\quad \chi_0=4/25.
\]

### Vector C

```text
X=0, Y=1, M arbitrary, nu=1, k=0
```

This is a pure level `q=1` state:

\[
Z_0=1,
\quad Z_1=1/2,
\quad Z_2=1/4,
\quad D_0=0,
\quad \chi_0=0,
\quad \varepsilon_0=1.
\]

### Vector D

```text
X=1, Y=0, M=2, nu=0, k=0
```

This is a pure level `q=2` state:

\[
Z_0=1,
\quad Z_1=1/4,
\quad Z_2=1/16,
\quad D_0=0,
\quad \chi_0=0,
\quad \varepsilon_0=3.
\]

## 12. B-Tier theorem

### `RHO_DYADIC_PROPER_TIME_BINOMIAL_REDUCTION`

For the finite Schwinger oscillator state of degree `M`, sector `nu`, and dyadic proper-time generator `Q=N+nu`, the complete second-order discrete detector geometry is determined by

\[
\widehat Z_k=
2^{-k\nu}
\left(Y+2^{-k}X\right)^M.
\]

The effective defect and relative-variance depletion satisfy

\[
\varepsilon_k=
\frac{Z_k-Z_{k+1}}{Z_{k+1}},
\]

\[
\chi_k=
\frac{Z_kZ_{k+2}-Z_{k+1}^2}
{Z_{k+2}(Z_k-Z_{k+1})},
\]

\[
\varepsilon_{k+1}=(1-\chi_k)\varepsilon_k.
\]

Both the curvature numerator and one-step loss admit positive divided-difference factorizations. Therefore the operator can be implemented using only native scalar arithmetic and integer loops, with no mathematical runtime library.

## 13. Evidence boundary

This package establishes an on-paper B-Tier arithmetic reduction only.

It does **not** establish:

- that the reference header compiles on the repository toolchain;
- CPU/HIP bitwise or tolerance equivalence;
- absence of every binary64 overflow, underflow or rounding pathology;
- a 1080 × 1080 synchronized frame time below 2.50 ms;
- physical uniqueness of this relativistic oscillator model;
- a new immutable runner freeze.

Those are separate admission obligations.

## 14. Next admission work

1. Compile the independent CPU reference kernel.
2. Add the exact test vectors above and randomized identity checks.
3. Compare the positive factorization against a direct high-precision reference outside the hot path.
4. Add the plain HIP translation.
5. Measure CPU/GPU agreement across the full declared domain.
6. Audit binary64 scaling and boundary cases.
7. Integrate three views only after the arithmetic passes.
8. Benchmark 512 × 512 and the native 1080 × 1080 square.
9. Publish a new immutable `freeze_*` branch only after the runner commit is verified.
