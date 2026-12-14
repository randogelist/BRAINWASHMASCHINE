# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 finite arithmetic reference  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence or explorer admission

## Command

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror \
    mixed_growth_log.c -o mixed_growth_log
./mixed_growth_log
```

## Result

```text
PASS mixed growth/log symbols: 5-row full rank and 6-row determinant polynomial
```

Observed portable execution:

```text
elapsed < 0.01 s
maximum resident set approximately 512 KiB
```

## Exact constants verified

```text
five rows = 2,3,5,7,11
D5 = 4073524
q5 = 12220573
root5 = 8
det(B5) = 4848546
det(B5*) = 3850853
det((1/5)B5*B5) = 6278579

six rows = 2,3,5,7,11,13
D6 = 2981819568
q6 = 11927278273
root6 = 10000
constant determinant coefficient = 0
log2 coefficient = 7959225385
log3 coefficient = 3077576999
det B6(2,3) = 1296625221
```

The executable independently reconstructs all listed reduced OZI phase
fractions and common residues, verifies both field primes by integer trial
division, checks exact root orders, and recomputes the modular determinants.

The source uses no `math.h`, `complex.h`, floating point, FFT library,
arbitrary-precision package, quadrature, numerical differentiation, or
tolerance comparison.

The portable pass does not machine-verify Baker's theorem. The physical
six-row nonvanishing conclusion is the mathematical step published in Round
38. Windows-native compilation, CPU/HIP equivalence, larger fixed-limb ranges,
interval log evaluation, receiver binding, explorer admission, and all
asymptotic endpoints remain unverified.
