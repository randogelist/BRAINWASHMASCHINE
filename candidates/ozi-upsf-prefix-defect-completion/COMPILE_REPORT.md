# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 integer-matrix regression  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence or actual critical-receiver certification

## Command

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror \
    test_prefix_defect.c \
    -o test_prefix_defect
./test_prefix_defect
```

## Result

```text
PASS prefix/defect completion: triangular windows, residual congruence, exact lossless receiver
prefix_det=1 defect_det=30 sample_det=102
```

## Verified identities

```text
Y = X U
Y^T Y = U^T X^T X U
S_ff(Y) = U^T S_ff(X) U
G = T^T T + F^T J_def F
det(U) = 1
det(defect) = 30
det(sample Gram) = 102
```

The implementation uses signed fixed-width integer arithmetic and finite matrix loops only. It uses no `math.h`, `complex.h`, floating point, FFT library, arbitrary-precision package, quadrature, numerical differentiation, or tolerance comparison.

The pass verifies only the published finite regression matrices. Windows-native compilation, CPU/HIP equivalence, actual prime-window data, actual critical-receiver binding, cofinal defect decay, explorer admission, and every asymptotic endpoint remain unverified.
