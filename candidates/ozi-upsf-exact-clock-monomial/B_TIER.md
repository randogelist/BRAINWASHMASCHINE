# OZI_UPSF_EXACT_CLOCK_GRAM_SPLIT_FOURIER

**Tier:** B-Tier exact-arithmetic candidate  
**Operator revision:** `ozi-upsf-exact-clock-gram-split-v3`  
**Target branch:** `main`  
**Implementation status:** portable strict-C17 clock, Gram, fixed-limb, and all-character split-Fourier references compiled and tested; Windows/HIP admission pending

## 1. Purpose

This candidate removes transcendental, floating-point, FFT, and package arithmetic from a finite common-clock core and its finite Gram matrices.

For even `N`, define

\[
\nu_k=
\begin{cases}
k,&0\le k<N/2,\\k-N,&N/2\le k<N.
\end{cases}
\]

Choose exact generalized time

\[
(s,r)\in\mathbb N_0\times\mathbb Z/N\mathbb Z.
\]

It represents

\[
z=s\log2+i2\pi r/N,
\]

but the kernel evaluates none of `log`, `pi`, `exp`, `sin`, or `cos`.

## 2. Exact multiplier

The spectral multiplier is

\[
M_{s,r}(k)=2^{-s|\nu_k|}\zeta_N^{-r|\nu_k|}.
\]

The raw-C normal form is

\[
\boxed{
(a_k,b_k)
=
(s|\nu_k|,-r|\nu_k|\bmod N).
}
\]

Composition is exact:

\[
(a,b)(c,d)=(a+c,b+d\bmod N).
\]

For the delta launch, the complete spectral orbit is determined by only:

```text
N, s, r
```

No state array is mathematically necessary.

## 3. Exact Gram descriptor

For clocks

\[
(s,r),\qquad(s',r'),
\]

put

\[
\sigma=s+s',
\qquad
\delta=r-r'\pmod N.
\]

The exact Gram element in the dyadic cyclic group ring is

\[
\boxed{
\Gamma_N(\sigma,\delta)
=
1+2\sum_{m=1}^{N/2-1}2^{-\sigma m}u^{\delta m}
+2^{-\sigma N/2}u^{\delta N/2}.
}
\]

Thus the full pair Gram entry is represented perfectly by:

```text
N, sigma, delta
```

The descriptor obeys

\[
\Gamma_N(\sigma,\delta)^*
=
\Gamma_N(\sigma,-\delta),
\]

and is invariant under adding the same unitary clock step to both operands.

## 4. Faithful regular representation

Use

\[
R_N=\mathbb Z[1/2][C_N]
\cong\mathbb Z[1/2][u]/(u^N-1).
\]

Every element has a unique coefficient vector

\[
\sum_{j=0}^{N-1}a_ju^j.
\]

Its left regular representation is the circulant matrix

\[
\lambda_N(a)_{x,y}=a_{x-y\bmod N}.
\]

This representation is faithful. Exact finite operator equality therefore reduces to coefficient equality; no complex embedding is required.

A single character evaluation is not faithful on the full group ring. A complete split-field Fourier representation must evaluate all `N` characters.

## 5. Fixed-limb canonical numerator

Let

\[
E=\sigma N/2.
\]

Then

\[
P_{N,\sigma,\delta}=2^E\Gamma_N(\sigma,\delta)
\]

has nonnegative integral coefficients in \(\mathbb Z[C_N]\). A sufficient 32-bit limb count per coefficient is

\[
\boxed{
L(N,\sigma)
=
\left\lceil
\frac{\sigma N/2+\lceil\log_2N\rceil+1}{32}
\right\rceil.
}
\]

For `N = 1080` and two operands each bounded by 32 dissipative steps,

\[
\sigma\le64,
\quad
E=34560,
\quad
L=1081.
\]

The complete exact numerator uses 1080 coefficients of 1081 little-endian `uint32_t` limbs, or 4,669,920 coefficient bytes.

Each coefficient is assembled only by adding powers of two with carry. No general big-integer package is used.

## 6. Split-prime Fourier representation

For `N = 1080`, use

\[
p=2161,
\qquad
\omega=529.
\]

The root has exact order 1080. Since `p` does not divide `N`,

\[
u^{1080}-1
=
\prod_{x=0}^{1079}(u-\omega^x)
\]

with distinct factors in \(\mathbb F_{2161}[u]\). Therefore

\[
\boxed{
\mathbb F_{2161}[C_{1080}]
\cong
\prod_{x=0}^{1079}\mathbb F_{2161}.
}
\]

The exact finite Fourier coordinate of a group-ring element is the complete tuple

\[
(a(1),a(\omega),\ldots,a(\omega^{1079})).
\]

This is a finite-field isomorphism after reduction modulo `2161`. It is not a floating FFT.

## 7. All-character Gram certificate

For a clock family, construct one small Gram matrix at every character \(\omega^x\). The exact regular determinant modulo `p` is

\[
\det\lambda_p(G)
=
\prod_{x=0}^{N-1}\det G(\omega^x).
\]

For

```text
(0,0), (1,0), (2,0), (3,0)
```

every one of the 1080 character determinants is

```text
128 mod 2161
```

so

```text
zero determinant count = 0
regular determinant product = 1 mod 2161
```

This is a sound characteristic-zero nonvanishing certificate for the exact regular Gram determinant.

For the dependent family

```text
(1,0), (1,1)
```

the trivial-character block is singular, and the verifier records first zero character `0`.

A zero residue is inconclusive in characteristic zero; a nonzero residue is a sound nonvanishing witness.

## 8. Factorization-first positivity

For an exact analysis matrix `B`, retain

\[
\boxed{G=B^*B}
\]

as the primary positivity certificate.

Then

\[
c^*Gc=(Bc)^*(Bc).
\]

Strict positivity is reduced to full column rank. If every split-field character block of `B` has full column rank, the characteristic-zero regular representation has full column rank and every complex character Gram block is positive definite.

Thus

\[
\boxed{
G=B^*B
+
\text{all-character modular full rank}
\Longrightarrow
\text{strict finite Gram positivity}.
}
\]

No approximate eigenvalue or algebraic-sign oracle is required.

A lower bound should be certified, when possible, by an exact factorization

\[
G-cI=C^*C
\]

rather than by approximate eigenvalues.

## 9. Raw-C instruction set

The exact core uses only:

```text
uint32_t and uint64_t arithmetic
checked addition and multiplication
checked shifts in [0,31]
carry propagation
remainder
modular exponentiation
finite loops
comparisons
fixed-size arrays
```

It uses no:

```text
math.h
complex.h
floating point
FFT package
arbitrary-precision package
numerical derivative
quadrature
tolerance-based equality
```

## 10. Portable test obligations

`test_reference.c` verifies:

1. root order;
2. semigroup composition for all 1080 frequencies;
3. finite-field delta launch;
4. mass preservation;
5. reflection symmetry at real time;
6. vacuum-mode invariance.

`test_gram.c` verifies:

1. collapse to the `(N,sigma,delta)` descriptor;
2. compact Gram evaluation against direct monomial summation;
3. common unitary-translation invariance;
4. adjoint under inverse root;
5. fixed-limb numerator reconstruction;
6. the `N=1080, sigma=64` limb bound;
7. a nonzero four-clock modular minor;
8. the zero-clock norm.

`test_split_fourier.c` verifies:

1. exact order of the split root;
2. traversal of all 1080 characters;
3. no singular character block for the full-rank family;
4. the published determinant product;
5. detection of a dependent family at the trivial character.

Observed results:

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
PASS exact split Fourier: root, all characters, full rank, dependence
```

## 11. Perfect representation result

For a finite common-clock compression:

```text
clock state       -> (N,s,r)
pair Gram         -> (N,sigma,delta)
exact scalar      -> common denominator + fixed-limb Z[C_N] coefficients
finite spectrum   -> all-character split-prime tuple
positivity        -> exact factorization B* B
strict rank       -> all-character full-rank or maximal-minor certificate
complete lattice  -> optional kernel / Bareiss / Hermite / Smith certificate
machine identity  -> canonical serialized bytes
```

This is a perfect finite arithmetic representation in the sense that every authoritative field is exact, finite, package-free, and deterministic.

Presentation remains non-authoritative. A palette or floating rendering may be generated from the exact object, but no rounded pixel feeds back into the operator state.

## 12. Proof-carrying exact linear algebra

For a general selected finite matrix, clear dyadic denominators and use the faithful integral regular representation.

The fallback certificate hierarchy is:

```text
nonzero modular maximal minor
exact kernel vector
Bareiss fraction-free transcript
Hermite normal form certificate
Smith normal form certificate
```

The raw-C verifier checks exact products, exact divisions, unimodular inverse records, divisibility chains, and canonical normalization. Producing the normal form may be expensive; verifying a supplied certificate is smaller and deterministic.

## 13. Static exact-program route

A complete finite operator may be lowered to a typed SSA program over:

```text
clock descriptors
monomials
dyadic cyclic group-ring scalars
exact matrices
certificates
```

Every instruction has a recomputed width bound. The authoritative interpreter uses fixed buffers, checked operations, canonical field-by-field serialization, and explicit failure codes.

CPU and HIP admission requires byte-identical exact outputs. Floating pixels are compared only after the presentation boundary.

## 14. Optional exact sign route

Formal Gram factorization removes most sign problems. If a non-factorized real algebraic comparison remains, pass to

\[
y=u+u^{-1}
\]

and the maximal real subfield. For `N=1080` the degree is 144. A package-free sign oracle can use a published minimal polynomial, rational isolating interval, and integer Sturm or pseudo-remainder sequence.

This sign oracle is specified structurally but not yet implemented.

## 15. Claim boundary

This candidate does not prove:

- OZI;
- LINK;
- KINGS equivalence;
- PLSI conservation;
- RH or Montgomery;
- the second-order master Gram closure;
- reduction of the actual prime/zero receiver to the clock ring;
- Windows/HIP equivalence;
- injective CRT coverage for arbitrary coefficient ranges;
- the real-subfield sign oracle;
- the complete static exact VM;
- the 2.50 ms frame budget.

## 16. Admission path

```text
freeze exact descriptors
→ compile Windows CPU reference
→ audit fixed-limb bounds
→ implement actual selected analysis columns
→ retain B*B factorization
→ run all-character split-prime rank certificates
→ add exact kernel/Bareiss/normal-form certificates where needed
→ freeze exact program bytes and canonical serialization
→ implement identical HIP semantics
→ compare CPU/HIP authoritative bytes
→ keep display outside operator authority
→ benchmark
→ admit only after review
```
