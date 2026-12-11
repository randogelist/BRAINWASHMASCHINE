# OZI/UPSF exact clock, Gram, and split-Fourier arithmetic

This B-Tier candidate gives a package-free exact arithmetic representation of finite common-clock states and Gram matrices on an even cyclic group.

The exact generalized-time coordinate is

\[
(s,r)\in\mathbb N_0\times\mathbb Z/N\mathbb Z,
\]

representing

\[
b=s\log2,
\qquad
t=2\pi r/N.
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

## Files

```text
reference_kernel.h      exact clock and monomial descriptors
exact_gram.h            exact Gram descriptors, fixed limbs, modular matrices
exact_split_fourier.h   all-character split-prime Gram certificate
test_reference.c        clock-semigroup and finite-field orbit tests
test_gram.c             exact Gram and fixed-limb tests
test_split_fourier.c    complete split-Fourier rank tests
build.cmd               strict C17 build and all three tests
```

## Portable validation

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
PASS exact split Fourier: root, all characters, full rank, dependence
```

The implementation uses only fixed-width unsigned integer arithmetic, checked shifts, carry propagation, modular arithmetic, finite loops, and comparisons. It does not use `math.h`, `complex.h`, floating point, an FFT package, arbitrary-precision packages, quadrature, or numerical differentiation.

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

## Complete finite Fourier certificate

For `N = 1080`, use the split field

\[
p=2161,
\qquad
\omega=529.
\]

Since \(\omega\) has exact order 1080, evaluation at all

\[
1,\omega,\ldots,\omega^{1079}
\]

is the exact decomposition of `F_p[C_1080]` into all 1080 characters.

For the clocks

```text
(0,0), (1,0), (2,0), (3,0)
```

every character Gram determinant is `128 mod 2161`, so the zero count is `0` and the regular determinant product is `1 mod 2161`.

This is a sound strict finite Gram nonvanishing certificate. One split field is not an injective reconstruction of unbounded characteristic-zero coefficients; fixed limbs remain the authoritative exact representation.

## Perfect finite representation route

A complete finite master compression is represented by:

```text
canonical exact descriptors
fixed-limb dyadic group-ring coefficients
exact analysis factor B
Gram identity G = B* B
all-character split-prime rank certificate
optional kernel / Bareiss / Hermite / Smith certificate
canonical serialized output bytes
```

The remaining project step is to lower selected actual OZI/UPSF source and receiver channels into this exact finite language.
