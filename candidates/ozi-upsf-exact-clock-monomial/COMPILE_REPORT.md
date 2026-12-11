# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 references in the assistant workspace  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence, injective CRT reconstruction, real-subfield sign oracle, static exact VM, or synchronized frame certification

## Commands

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_reference.c -o test_reference
./test_reference

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_gram.c -o test_gram
./test_gram

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_split_fourier.c -o test_split_fourier
./test_split_fourier
```

## Results

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
PASS exact split Fourier: root, all characters, full rank, dependence
```

The tested implementation uses no `math.h`, `complex.h`, floating point, FFT library, arbitrary-precision package, quadrature, or numerical differentiation.

The Gram test verifies:

```text
N = 1080
published maximum dissipative sum = 64
common denominator exponent = 34560
limbs per group-ring coefficient = 1081
four-clock determinant = 1937 mod 2161
```

The split-Fourier test verifies:

```text
p = 2161
root = 529 of exact order 1080
characters tested = 1080
full-rank clocks = (0,0), (1,0), (2,0), (3,0)
zero character determinants = 0
each character determinant = 128 mod 2161
regular determinant product = 1 mod 2161
dependent family first singular character = 0
```

The field `p = 2161` is a split regression and nonvanishing-certificate field. Its complete all-character transform is faithful after reduction modulo `p`. It is not by itself an injective reconstruction of unbounded characteristic-zero coefficients.

The fixed-limb group-ring representation is exact and injective for the frozen finite descriptor range. Windows-native compilation, CPU/HIP equivalence, and repository admission remain unverified.
