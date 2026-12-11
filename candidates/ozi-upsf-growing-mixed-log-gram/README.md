# OZI/UPSF growing mixed prime-shell-log Gram

This strict C17 candidate verifies the finite arithmetic certificates from
Arithmetic Rounds 36–38.

It covers two exact stages:

1. five prime rows with three actual OZI harmonics and two singleton
   Ramanujan-shell columns;
2. six prime rows with the same five columns plus the formal H=1 von Mangoldt
   innovation column.

## Portable build

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror \
    mixed_growth_log.c -o mixed_growth_log
./mixed_growth_log
```

Expected completion signal:

```text
PASS mixed growth/log symbols: 5-row full rank and 6-row determinant polynomial
```

## Exact finite constants

Five-row stage:

```text
rows = 2,3,5,7,11
D = 4073524
residues = 1163864,2282964,3999880,1626058,849863
split prime = 12220573
root = 8
det(B) = 4848546
det(B*) = 3850853
det((1/5)B*B) = 6278579
```

Six-row formal-log stage:

```text
rows = 2,3,5,7,11,13
D = 2981819568
residues = 851948448,1671129648,2927912160,
           1190274456,622099716,1840702955
split prime = 11927278273
root = 10000
rho(alpha) = 7959225385
rho(beta) = 3077576999
det B(2,3) = 1296625221
```

The formal determinant is

```text
det B(X2,X3) = alpha X2 + beta X3.
```

The executable verifies the exact phase generation, denominator pushouts,
primality, root order and modular determinant data. It does not prove Baker's
theorem; the B-Tier text applies that mathematical theorem to obtain physical
nonvanishing at `X2 = log 2`, `X3 = log 3`.

## Arithmetic boundary

The source uses no:

```text
math.h
complex.h
floating point
FFT package
arbitrary-precision package
quadrature
numerical differentiation
tolerance comparison
```

It is a finite reference candidate, not an admitted explorer kernel or an
asymptotic OZI/UPSF proof.
