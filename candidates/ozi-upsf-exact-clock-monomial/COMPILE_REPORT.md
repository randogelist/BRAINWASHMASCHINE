# Portable compile report

**Date:** 2026-12-11  
**Scope:** strict portable C17 reference in the assistant workspace  
**Target admission status:** not yet compiled on the user’s Windows host; no HIP equivalence, injective CRT reconstruction, or synchronized frame certification

## Command

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror test_reference.c -o test_reference
./test_reference
```

## Result

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
```

The tested implementation uses no `math.h`, `complex.h`, floating point, FFT library, arbitrary-precision package, quadrature, or numerical differentiation.

The test field `p = 2161`, root `529`, is sufficient for regression identities. It is not claimed as an injective CRT representation of the full cyclotomic coefficient range.
