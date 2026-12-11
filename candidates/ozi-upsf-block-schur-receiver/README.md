# OZI/UPSF block Schur and receiver quotient certificate

This strict C17 candidate verifies the finite modular regressions attached to
Arithmetic Rounds 42–43.

It reconstructs the six-row, five-column structured OZI/Ramanujan-shell block
on rows

```text
2, 3, 5, 7, 11, 13
```

in the split field

```text
p = 11927278273
phase order = 2981819568
root = 10000
```

and checks:

- the structured Gram determinant;
- a two-column fraction-free Schur matrix;
- exact structured/residual orthogonality;
- the block Pythagoras identity;
- the canonical fraction-free left inverse;
- the scaled range-projector identity;
- equality of receiver restrictions after adding a nonzero kernel term.

## Build

From this directory on Windows:

```powershell
.\build.cmd
```

The expected completion signal is:

```text
PASS block Schur/receiver quotient: batch residual, scaled projector, kernel-equivalent receiver
```

## Arithmetic boundary

The source uses only fixed-width unsigned integer arithmetic, modular repeated
doubling, modular exponentiation, finite Gaussian elimination, and exact matrix
comparisons.

It uses no:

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

The second proposed residual column is a finite algebraic regression direction,
not a claimed second physical prime-window innovation. The receiver perturbation
is deliberately chosen in the kernel of the selected analysis block. The test
does not supply the actual critical receiver.
