# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 finite modular reference  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence or actual receiver certification

## Command

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror \
    test_schur_growth.c -o test_schur_growth
./test_schur_growth
```

## Result

```text
PASS Schur growth: zero five-row residual, positive six-row increment, determinant recurrence
```

Observed portable execution:

```text
elapsed < 0.01 s
maximum resident set approximately 512 KiB
```

## Verified constants

All residues are modulo `11927278273`.

```text
phase order = 2981819568
root = 10000

det A5 = 1702495825
Schur residual s5 = 0
leverage = 352132391
1 + leverage = 352132392
right prediction error = 6373241329
left prediction error = 7677368939

det A6 = 2517278601
Schur residual s6 = 4316532376
right fraction-free error = 4293833317
left fraction-free error = 7681128544
det augmented G6 = 2285562588
Delta5 * det(G6) = E_left * E_right = 1587391247
```

The source verifies the split prime by integer trial division, the root order,
the five- and six-row structured Grams, the Schur residuals, the leverage
update, and the fraction-free determinant recurrence.

It uses no `math.h`, `complex.h`, floating point, FFT library,
arbitrary-precision package, quadrature, numerical differentiation, or
tolerance comparison.

The modular pass does not itself establish an ordered lower bound. Physical
positivity uses the characteristic-zero Gram factorization and the Round 38
Baker nonvanishing step. Windows-native compilation, CPU/HIP equivalence,
actual receiver binding, explorer admission, and every asymptotic endpoint
remain unverified.
