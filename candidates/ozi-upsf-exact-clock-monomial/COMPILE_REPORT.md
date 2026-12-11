# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 references in the assistant workspace  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence, injective CRT reconstruction, real-subfield sign oracle, static exact VM, interval display certificate, or synchronized frame certification

## Commands

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_reference.c -o test_reference
./test_reference

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_gram.c -o test_gram
./test_gram

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_split_fourier.c -o test_split_fourier
./test_split_fourier

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_projectors.c -o test_projectors
./test_projectors

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_schur.c -o test_schur
./test_schur

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_raster.c -o test_raster
./test_raster

gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror exact_descriptor_raster.c -o exact_descriptor_raster
./exact_descriptor_raster ozi_upfs_exact_descriptor_1080.ppm
```

## Results

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
PASS exact split Fourier: root, all characters, full rank, dependence
PASS exact split projectors: delta, completeness, Fourier roundtrip
PASS exact Schur: determinant factorization, inverse pivot, dependence
PASS exact descriptor raster: reflection and zero-time descriptors
COMPLETE exact descriptor raster ozi_upfs_exact_descriptor_1080.ppm 1080x1080
```

The tested implementation uses no `math.h`, `complex.h`, floating point, FFT library, arbitrary-precision package, quadrature, or numerical differentiation.

## Published exact constants

```text
N = 1080
published maximum dissipative sum = 64
common denominator exponent = 34560
limbs per group-ring coefficient = 1081
four-clock determinant = 1937 mod 2161
split prime = 2161
split root = 529 of exact order 1080
characters tested = 1080
full-rank clocks = (0,0), (1,0), (2,0), (3,0)
zero character determinants = 0
each character determinant = 128 mod 2161
regular determinant product = 1 mod 2161
```

## New projector and Schur checks

The projector test verifies exact primitive-character delta evaluation for selected projectors against all 1080 characters, exact completeness, and a complete forward/inverse transform roundtrip of a 1080-coefficient Gram element.

The Schur test verifies an exact modular inverse, the block identity

```text
det(G) = det(A) det(S)
```

for a full-rank four-clock Gram block, and a zero Schur complement for a dependent two-column family.

## Exact descriptor raster

The PPM producer uses only integer descriptor fields. Its RGB channels are deterministic integer readouts of:

```text
root exponent
dyadic denominator exponent
frequency magnitude
```

The observed portable generation completed below the timer’s `0.01 s` display precision and used approximately `512 KiB` resident memory. This is a descriptor-raster generation measurement, not a synchronized GPU frame benchmark.

The field `p = 2161` is a split regression and nonvanishing-certificate field. Its complete all-character transform is faithful after reduction modulo `p`. It is not by itself an injective reconstruction of unbounded characteristic-zero coefficients.

The fixed-limb group-ring representation is exact and injective for the frozen finite descriptor range. Windows-native compilation, CPU/HIP equivalence, interval-certified amplitude rasterization, and repository admission remain unverified.
