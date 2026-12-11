# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 references in the assistant workspace  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence, injective CRT reconstruction, real-subfield sign oracle, or synchronized frame certification

## Commands

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_reference.c -o test_reference
./test_reference

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_gram.c -o test_gram
./test_gram
```

## Results

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
```

The tested implementation uses no `math.h`, `complex.h`, floating point, FFT library, arbitrary-precision package, quadrature, or numerical differentiation.

The Gram test additionally verifies:

```text
N = 1080
published maximum dissipative sum = 64
common denominator exponent = 34560
limbs per group-ring coefficient = 1081
four-clock determinant = 1937 mod 2161
```

The test field `p = 2161`, root `529`, is sufficient for regression identities and a sound nonvanishing witness. It is not claimed as an injective CRT representation of the full coefficient range.

The fixed-limb group-ring representation is exact and injective for the frozen finite descriptor range. Windows-native compilation, CPU/HIP equivalence, and repository admission remain unverified.
