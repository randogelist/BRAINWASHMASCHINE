# OZI/UPSF mixed prime–shell Gram

This strict C17 reference realizes the concrete finite mixed compression from
`OZI_UPSF_ARITHMETIC_ROUND_35_MIXED_PRIME_SHELL_RANK_OBSTRUCTION`.

It uses the common target rows

```text
2, 3, 5
```

and concatenates:

```text
OZI harmonics m = 0,1,2
singleton Ramanujan shell q = 3, H = 1
singleton Ramanujan shell q = 5, H = 1
```

The OZI phases are rebuilt from the finite Euler products by the adjacent
package-free `ozi-upsf-actual-prime-gram` reference. The shell columns are the
exact rational vectors

```text
s3 = (1/2, -1, 1/2)
s5 = (1/4, 1/4, -1)
```

The program checks the exact finite-field specialization at

```text
phase modulus = 2821
field prime   = 16927
root          = 64
```

and is expected to report:

```text
PASS mixed prime shell Gram: exact shell block, cross terms, rank obstruction
```

## Structural result

The three OZI harmonics already form a basis of all functions on the three
sample rows. Therefore the mixed 3 × 5 analysis matrix has rank 3, its 5 × 5
Gram has rank 3 and determinant zero, and the shell Schur residual after the
OZI block vanishes.

This is a finite row-saturation result. It does not identify the global
Ramanujan sector with the OZI sector.

## Build on Windows

From this directory:

```powershell
.\build.cmd
```

The script uses `FRAKTAL_CC`, `C:\msys64\ucrt64\bin\gcc.exe`, or `gcc.exe` on
`PATH`, in that order.

## Arithmetic boundary

The reference uses no:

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

It depends only on fixed-width unsigned integer arithmetic and the neighboring
package-free actual-prime phase header.

The source has been prepared and statically inspected in the assistant
workspace. It has not been compiled on the user’s Windows host, admitted to the
live explorer, compared with HIP, or benchmarked against the synchronized
frame budget.
