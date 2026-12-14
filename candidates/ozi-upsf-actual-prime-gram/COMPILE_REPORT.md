# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 reference in the assistant workspace  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence, fixed-limb range extension, or synchronized frame certification

## Command

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_actual_prime_gram.c -o test_actual_prime_gram
./test_actual_prime_gram
```

## Result

```text
PASS actual prime Gram: Euler phases, sparse Q[C_D], modular B and G, safe stop
```

## Exact constants verified

```text
k = 1
prime sample = 2,3,5
phase fractions = 2/7, 51/91, 2770/2821
common denominator = 2821
common residues = 806,1581,2770
harmonics = 0,1,2
split prime = 16927
root = 64 of exact order 2821
det(B) = 15979 mod 16927
det(G) = 15312 mod 16927
Gram diagonal = 1,1,1
```

The test also verifies canonical sparse reduction, involution, and explicit safe failure when the bounded Euler denominator would overflow `uint64_t`.

The implementation uses no `math.h`, `complex.h`, floating point, FFT library, arbitrary-precision package, quadrature, or numerical differentiation.

The portable pass is evidence only for the published finite bounded reference. Windows-native compilation, CPU/HIP equivalence, larger fixed-limb ranges, physical lower-frame certificate code, repository admission, and every asymptotic arithmetic endpoint remain unverified.
