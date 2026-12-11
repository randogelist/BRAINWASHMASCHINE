# OZI/UPSF exact clock, Gram, projector, Schur, and raster arithmetic

This B-Tier candidate gives a package-free exact arithmetic representation of finite common-clock states, Gram matrices, split spectral projectors, block certificates, and a categorical 1080-square raster on an even cyclic group.

The exact generalized-time coordinate is

\[
(s,r)\in\mathbb N_0\times\mathbb Z/N\mathbb Z.
\]

No transcendental constant is evaluated in the authoritative arithmetic.

## Exact normal forms

For frequency \(k\),

\[
2^{-s|\nu_k|}\zeta_N^{-r|\nu_k|}
\]

is stored as:

```text
(denominator_power_two, root_exponent)
```

A pair Gram entry is stored as:

```text
(N, dissipative_sum, phase_difference)
```

and may be expanded canonically as one dyadic denominator plus `N` fixed-limb coefficients in `Z[C_N]`.

At a split prime, one primitive central projector coefficient is:

```text
N^(-1) root^(-character*exponent) mod prime
```

and one block certificate is:

```text
pivot block + exact modular inverse + Schur block + determinant identity
```

## Files

```text
reference_kernel.h        exact clock and monomial descriptors
exact_gram.h              exact Gram descriptors, fixed limbs, modular matrices
exact_split_fourier.h     all-character split-prime Gram certificate
exact_projectors.h        primitive idempotents and exact split transforms
exact_schur.h             exact modular inverse and Schur complement
exact_descriptor_raster.c integer-only 1080x1080 PPM producer
test_reference.c          clock-semigroup and finite-field orbit tests
test_gram.c               exact Gram and fixed-limb tests
test_split_fourier.c      complete split-Fourier rank tests
test_projectors.c         projector, completeness and transform tests
test_schur.c              block determinant and dependence tests
test_raster.c             exact descriptor-raster invariants
build.cmd                 strict C17 build, tests and raster generation
```

## Portable validation

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
PASS exact split Fourier: root, all characters, full rank, dependence
PASS exact split projectors: delta, completeness, Fourier roundtrip
PASS exact Schur: determinant factorization, inverse pivot, dependence
PASS exact descriptor raster: reflection and zero-time descriptors
COMPLETE exact descriptor raster ... 1080x1080
```

The implementation uses only fixed-width unsigned integer arithmetic, checked shifts, carry propagation, Euclidean integer division, modular arithmetic, finite loops, comparisons, and standard byte output. It does not use `math.h`, `complex.h`, floating point, an FFT package, arbitrary-precision packages, quadrature, or numerical differentiation.

## Exact Gram representation

For two clocks, the full Gram entry is

\[
\Gamma_N(\sigma,\delta)
=
1+2\sum_{m=1}^{N/2-1}2^{-\sigma m}u^{\delta m}
+2^{-\sigma N/2}u^{\delta N/2}
\in\mathbb Z[1/2][C_N].
\]

For `N = 1080` and two clock operands bounded by 32 dissipative steps, the exact expanded numerator uses:

```text
common denominator exponent = 34560
limbs per group-ring coefficient = 1081
coefficient count = 1080
```

## Complete finite Fourier and projector certificate

For `N = 1080`, use the split field

\[
p=2161,
\qquad
\omega=529.
\]

Evaluation at all 1080 characters is faithful after reduction modulo `p`. The primitive central idempotents are

\[
e_x=N^{-1}\sum_j\omega^{-xj}u^j.
\]

The reference verifies selected projector delta functions against all characters, exact completeness, and one complete coefficient/evaluation roundtrip.

For the clocks

```text
(0,0), (1,0), (2,0), (3,0)
```

every character Gram determinant is `128 mod 2161`, so the zero count is `0` and the regular determinant product is `1 mod 2161`.

## Exact block certificate

For a block matrix

\[
G=\begin{pmatrix}A&B\\C&D\end{pmatrix}
\]

with invertible `A`, the raw-C certificate computes

\[
S=D-CA^{-1}B
\]

and verifies

\[
\det G=\det A\det S.
\]

The regression checks one nonsingular four-clock Gram block and one dependent family with zero Schur complement.

## Exact descriptor raster

The categorical raster uses rows as exact clocks `(s,r)=(y,y mod N)` and columns as frozen frequencies. Its channels are deterministic integer readouts of:

```text
root exponent
dyadic denominator exponent
frequency magnitude
```

It writes a binary PPM directly. The image is an exact descriptor atlas, not an analytic Poisson-amplitude image. Operator authority ends before palette conversion.

## Perfect finite representation route

A complete finite master compression is represented by:

```text
canonical exact descriptors
fixed-limb dyadic group-ring coefficients
complete split-character projectors
exact analysis factor B
Gram identity G = B* B
all-character split-prime rank certificate
incremental Schur certificates
optional kernel / Bareiss / Hermite / Smith certificate
canonical serialized output bytes
certified integer class or rational interval for display
non-authoritative raster
```

The remaining project step is to lower selected actual OZI/UPSF source and receiver channels into this exact finite language.
