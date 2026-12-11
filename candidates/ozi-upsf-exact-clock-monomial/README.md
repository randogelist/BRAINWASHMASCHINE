# OZI/UPSF exact clock monomial

This B-Tier candidate gives a package-free exact arithmetic representation of the finite common-clock orbit on an even cyclic group.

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

For frequency \(k\), the multiplier

\[
2^{-s|\nu_k|}\zeta_N^{-r|\nu_k|}
\]

is stored as two integers:

```text
(denominator_power_two, root_exponent)
```

The reference source uses only fixed-width unsigned integer arithmetic, modular arithmetic, finite loops and comparisons. It does not include `math.h`, `complex.h`, an FFT package, arbitrary-precision arithmetic, numerical integration, or numerical differentiation.

## Portable reference test

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_reference.c -o test_reference
./test_reference
```

The test validates the exact root order, semigroup law, finite-field delta launch, mass, reflection, and vacuum mode.

The finite field `p = 2161`, root `529`, is a regression representation only. A complete injective spatial encoding requires either fixed-limb cyclotomic coefficients or a CRT prime family whose product exceeds the published coefficient bound.
