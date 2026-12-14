# OZI/UPSF relative-defect and clock-filtration candidate

This strict C17 reference accompanies Arithmetic Rounds 48–50.

It verifies, with fixed-width signed integer arithmetic only:

- the nested positive receiver decomposition
  \(G=H_0+H_1+H_2+H_3\);
- the exact residual defects \(D_0,D_1,D_2,D_3\);
- the optimal rational relative-defect values
  \(1,5/6,35/51,0\);
- exact PSD upper matrices and null-vector lower witnesses;
- a minimal clock-covariant defect completion.

The candidate is a finite algebraic regression. It does not construct the
project’s actual critical receiver, prove a cofinal defect rate, or certify an
asymptotic master identity.

## Build on Windows

From this directory:

```powershell
.\build.cmd
```

The expected completion signal is

```text
PASS relative defect/clock filtration: rational pencils, nested tail, covariant completion
```

## Arithmetic boundary

The source uses no `math.h`, `complex.h`, floating point, FFT package,
arbitrary-precision package, quadrature, numerical differentiation, or
tolerance comparison.

The source has been prepared and statically inspected. It has not been compiled
in the assistant workspace or on the target Windows host, compared with HIP,
or admitted to the live explorer.
