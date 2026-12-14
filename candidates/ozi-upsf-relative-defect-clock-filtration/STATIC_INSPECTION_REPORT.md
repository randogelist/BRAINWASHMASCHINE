# Static inspection report

**Date:** 2026-12-11  
**Scope:** package-free C17 source preparation and algebraic inspection  
**Execution status:** not compiled or executed in the assistant workspace; not compiled on the user’s Windows host; no HIP comparison

## Prepared command

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror \
    test_relative_defect_clock.c \
    -o test_relative_defect_clock
```

## Expected completion signal

```text
PASS relative defect/clock filtration: rational pencils, nested tail, covariant completion
eta_sequence=1,5/6,35/51,0
```

## Statically checked finite identities

```text
G = [[3,2,1],[2,6,4],[1,4,10]]
G = H0 + H1 + H2 + H3

D0 = [[2,2,0],[2,5,3],[0,3,8]]
D1 = [[0,0,0],[0,3,3],[0,3,8]]
D2 = [[0,0,0],[0,0,0],[0,0,5]]
D3 = 0

G - D0 is PSD with null witness (-1,-1,1)
5G - 6D1 is PSD with null witness (-2,1,4)
35G - 51D2 is PSD with null witness (1,-5,7)

Rayleigh pairs:
(13,13)
(186,155)
(357,245)
```

Clock completion:

```text
Gc = diag(1,2,3)
L = diag(0,1,2)
T = [[1,0,0],[0,1,0]]
J = diag(1,2)
M = diag(0,1)
D = diag(0,0,3)
F = [0,0,1]
Jd = [3]
Md = [2]
```

The source checks metric self-adjointness, source/output intertwining, defect
covariance, defect-clock positivity and exact lossless augmentation.

## Arithmetic boundary

The source uses no `math.h`, `complex.h`, floating point, FFT library,
arbitrary-precision package, quadrature, numerical differentiation, or
tolerance comparison.

## Unverified items

- compiler diagnostics under any actual toolchain;
- observed executable output;
- target Windows compilation;
- CPU/HIP equivalence;
- an actual critical receiver;
- a cofinal rational relative-defect rate;
- PLSI or common-clock positivity in the project’s actual receiver;
- explorer admission and frame budget;
- every asymptotic OZI/UPSF/Montgomery endpoint.
