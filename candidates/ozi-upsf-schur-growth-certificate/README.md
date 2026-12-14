# OZI/UPSF Schur-growth certificate

This strict C17 candidate verifies the finite modular arithmetic behind
Arithmetic Rounds 39–40.

It uses the six-row mixed system

```text
rows: 2,3,5,7,11,13
structured columns: OZI harmonics 0,1,2 and singleton shells q=3,5
innovation regression: X2=2, X3=3
phase modulus: 2981819568
split prime: 11927278273
root: 10000
```

The executable reconstructs the structured Gram on five and six rows, the
innovation cross vectors, the Schur residuals, the sixth-row leverage and
prediction error, and the fraction-free determinant recurrence.

## Portable build

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror \
    test_schur_growth.c -o test_schur_growth
./test_schur_growth
```

Expected signal:

```text
PASS Schur growth: zero five-row residual, positive six-row increment, determinant recurrence
```

## Arithmetic boundary

The source uses no `math.h`, `complex.h`, floating point, FFT package,
arbitrary-precision package, quadrature, numerical differentiation, or
tolerance comparison.

The finite-field computations are regression/nonvanishing checks. Ordered
physical positivity is inherited from the characteristic-zero Gram
factorization and the Baker-certified physical independence in Round 38.

This candidate does not include an actual critical receiver and does not prove
any asymptotic OZI, variance, Montgomery, RH, or master-isometry statement.
