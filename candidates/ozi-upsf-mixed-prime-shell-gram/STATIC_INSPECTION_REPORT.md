# Static inspection report

**Date:** 2026-12-11  
**Scope:** package-free C17 source preparation and algebraic inspection  
**Execution status:** not compiled or executed on the assistant workspace; not compiled on the user’s Windows host; no HIP comparison

## Prepared command

```text
gcc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror \
    test_mixed_prime_shell_gram.c \
    -o test_mixed_prime_shell_gram
```

## Expected completion signal

```text
PASS mixed prime shell Gram: exact shell block, cross terms, rank obstruction
```

## Statically checked constants

```text
OZI phases = 2/7, 51/91, 2770/2821
phase modulus = 2821
phase residues = 806,1581,2770
field prime = 16927
root = 64
OZI analysis determinant = 15979 mod 16927
OZI Gram determinant = 15312 mod 16927
shell scaled vectors = (2,-4,2), (1,1,-4), denominator 4
shell scaled dot matrix = [[24,-10],[-10,18]]
shell normalized Gram denominator = 48
shell Gram determinant = 83/576
mixed analysis dimensions = 3 x 5
expected mixed rank = 3
expected mixed Gram determinant = 0
```

## Arithmetic boundary

The source uses no `math.h`, `complex.h`, floating point, FFT library,
arbitrary-precision package, quadrature, numerical differentiation, or
tolerance comparison.

It reuses the neighboring package-free actual-prime phase compiler by a
relative header include. All finite-field divisions are modular inverses under
the declared prime `16927`.

## Unverified items

- compiler diagnostics under the target Windows toolchain;
- observed test output;
- CPU/HIP byte-for-byte equivalence;
- fixed-limb extension beyond the published three-prime sample;
- explorer admission and frame budget;
- any asymptotic OZI, shell, innovation, receiver, or master statement.
