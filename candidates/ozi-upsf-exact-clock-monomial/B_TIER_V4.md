# OZI_UPSF_EXACT_CLOCK_GRAM_PROJECTOR_SCHUR_RASTER

**Tier:** B-Tier exact-arithmetic candidate  
**Operator revision:** `ozi-upsf-exact-clock-gram-projector-schur-v4`  
**Target branch:** `main`  
**Implementation status:** portable strict-C17 references compiled and tested; Windows/HIP admission pending

## 1. Exact authority boundary

The authoritative finite state is one of:

```text
clock descriptor
Gram descriptor
fixed-limb cyclic group-ring scalar
split-character tuple
projector tuple
Schur certificate
canonical serialized matrix
```

A raster is a derived presentation. It is never an input to the operator.

## 2. Clock and Gram normal forms

For even `N`, exact generalized time is

\[
(s,r)\in\mathbb N_0\times\mathbb Z/N\mathbb Z.
\]

The `k`-th multiplier is represented by

\[
(s|\nu_k|,-r|\nu_k|\bmod N).
\]

For two clocks, the full Gram entry is represented by

\[
(N,\sigma=s+s',\delta=r-r'\bmod N)
\]

and denotes

\[
\Gamma_N(\sigma,\delta)
=
1+2\sum_{m=1}^{N/2-1}2^{-\sigma m}u^{\delta m}
+2^{-\sigma N/2}u^{\delta N/2}.
\]

## 3. Exact characteristic-zero representation

Use

\[
R_N=\mathbb Z[1/2][C_N].
\]

After clearing the denominator `2^(sigma*N/2)`, one obtains `N` nonnegative integral coefficients. For `N=1080`, `sigma<=64`:

```text
common denominator exponent = 34560
limbs per coefficient = 1081
coefficient count = 1080
```

The fixed-limb representation is injective for the frozen finite range.

## 4. Complete split-character representation

For

\[
p=2161,
\qquad
\omega=529,
\]

`omega` has exact order 1080. The complete transform

\[
a\mapsto(a(1),a(\omega),\ldots,a(\omega^{1079}))
\]

is faithful on `F_2161[C_1080]`.

The primitive projectors are

\[
e_x=1080^{-1}\sum_{j=0}^{1079}\omega^{-xj}u^j.
\]

They satisfy

\[
e_xe_y=\delta_{xy}e_x,
\qquad
\sum_xe_x=1.
\]

The strict-C17 projector test verifies exact delta evaluation, completeness,
and a complete forward/inverse transform roundtrip.

## 5. Exact finite Gram rank

For the clocks

```text
(0,0), (1,0), (2,0), (3,0)
```

every character Gram determinant equals

```text
128 mod 2161
```

so the zero count is zero and the regular determinant product is `1 mod 2161`.

Retaining

\[
G=B^*B
\]

and proving all-character full rank gives a sound strict finite Gram
positivity certificate.

## 6. Exact Schur certificates

For

\[
G=\begin{pmatrix}A&B\\C&D\end{pmatrix}
\]

with invertible `A`, compute

\[
S=D-CA^{-1}B
\]

and verify

\[
\det G=\det A\det S.
\]

The raw-C regression verifies one full-rank four-clock block and one dependent
family with zero Schur complement.

For characteristic-zero fixed-limb work, use the fraction-free numerator

\[
\widetilde S=(\det A)D-C\operatorname{adj}(A)B.
\]

## 7. Exact descriptor raster

The exact categorical raster uses rows as `(s,r)=(y,y mod N)` and columns as
frequencies. Each pixel is derived from the exact descriptor

\[
(y|\nu_k|,-y|\nu_k|\bmod N).
\]

The published PPM channels encode:

```text
red   = exact root exponent class
green = integer attenuation presentation
blue  = exact frequency magnitude class
```

The image is not the analytic Poisson-density image. It is an exact arithmetic
atlas of the spectral descriptors.

## 8. Raw-C instruction subset

The authoritative core uses only:

```text
uint32_t and uint64_t arithmetic
checked addition and multiplication
checked shifts
carry propagation
Euclidean integer division
remainder
modular exponentiation
finite loops
comparisons
fixed-size or explicitly allocated arrays
standard byte output after arithmetic decisions
```

It uses no:

```text
math.h
complex.h
floating point
FFT package
arbitrary-precision package
quadrature
numerical differentiation
tolerance-based equality
approximate eigensolver
```

## 9. Portable validations

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
PASS exact split Fourier: root, all characters, full rank, dependence
PASS exact split projectors: delta, completeness, Fourier roundtrip
PASS exact Schur: determinant factorization, inverse pivot, dependence
PASS exact descriptor raster: reflection and zero-time descriptors
COMPLETE exact descriptor raster ... 1080x1080
```

## 10. Perfect finite representation statement

For the selected finite common-clock system:

```text
state              -> (N,s,r)
pair Gram          -> (N,sigma,delta)
exact scalar       -> dyadic denominator + fixed-limb Z[C_N] coefficients
finite spectrum    -> complete split-character tuple
spectral atom      -> primitive idempotent coefficient generator
block admission    -> Schur certificate
positivity         -> B*B plus full-rank certificate
machine identity   -> canonical exact bytes
presentation       -> certified class or interval, then raster
```

Every authoritative field is finite, exact, deterministic, and package-free.

## 11. Remaining admission work

```text
compile on the Windows target
freeze exact parameter ranges
lower actual selected OZI/UPSF columns into exact B
verify B*B against the selected finite master Gram
implement byte-identical HIP semantics
add interval-certified real-amplitude views where required
benchmark synchronized 1080x1080 execution
admit only after review
```

## 12. Claim boundary

This candidate does not prove OZI, LINK, KINGS equivalence, PLSI conservation,
RH, Montgomery, or the second-order master Gram limit. It does not claim that
the actual prime/zero receiver has already been lowered to this exact finite
language.
