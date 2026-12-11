# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 finite modular regression  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence or actual critical-receiver certification

## Command

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror \
    test_block_schur_receiver.c \
    -o test_block_schur_receiver
./test_block_schur_receiver
```

## Result

```text
PASS block Schur/receiver quotient: batch residual, scaled projector, kernel-equivalent receiver
det_structured=2517278601
schur_ff=[2285562588,7681128544;4293833317,1702495825]
```

Observed portable execution:

```text
elapsed < 0.01 s
maximum resident set approximately 512 KiB
```

## Verified identities

```text
B* R_ff = 0
R_ff* R_ff = Delta S_ff
L_ff B = Delta I
Q^2 = Delta Q
Q B = Delta B
N B = 0 for N = M(Delta I - Q)
(L_ff + N)B = L_ff B
kernel-equivalent receiver Grams coincide
```

The source uses no `math.h`, `complex.h`, floating point, FFT library,
arbitrary-precision package, quadrature, numerical differentiation, or
tolerance comparison.

The second residual column is an algebraic regression direction. The receiver
kernel perturbation tests the quotient law; it is not an actual critical
receiver. Windows-native compilation, CPU/HIP equivalence, physical ordered
block lower bounds, actual receiver binding, explorer admission, and every
asymptotic endpoint remain unverified.
