# OZI/UPSF exact clock and Gram

This B-Tier candidate gives a package-free exact arithmetic representation of the finite common-clock orbit and its finite Gram matrices on an even cyclic group.

The exact generalized-time coordinate is

\[
(s,r)\in\mathbb N_0\times\mathbb Z/N\mathbb Z.
\]

For frequency \(k\), the multiplier

\[
2^{-s|\nu_k|}\zeta_N^{-r|\nu_k|}
\]

is stored as:

```text
(denominator_power_two, root_exponent)
```

For two clocks, the full Gram entry collapses exactly to:

```text
(N, dissipative_sum, phase_difference)
```

representing

\[
\Gamma_N(\sigma,\delta)
=
1+2\sum_{m=1}^{N/2-1}2^{-\sigma m}u^{\delta m}
+2^{-\sigma N/2}u^{\delta N/2}
\]

in \(\mathbb Z[1/2][C_N]\).

The reference source uses only fixed-width unsigned integer arithmetic, checked shifts, carry propagation, modular arithmetic, finite loops and comparisons. It does not include `math.h`, `complex.h`, floating point, an FFT package, an arbitrary-precision package, numerical integration, or numerical differentiation.

## Portable reference tests

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_reference.c -o test_reference
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_gram.c -o test_gram
./test_reference
./test_gram
```

Expected output:

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
```

The Gram test verifies the compact descriptor against direct monomial summation, constructs a canonical fixed-limb numerator, and certifies a nonzero four-clock minor modulo `p = 2161` with root `529`:

```text
determinant = 1937 mod 2161
```

For `N = 1080` and two clock operands bounded by 32 dissipative steps, the exact expanded Gram numerator uses:

```text
common denominator exponent = 34560
limbs per group-ring coefficient = 1081
coefficient count = 1080
```

The one-prime field remains a regression and nonvanishing representation. It is not an injective CRT encoding of every coefficient. The fixed-limb regular group-ring form is the injective exact representation for the published finite range.
