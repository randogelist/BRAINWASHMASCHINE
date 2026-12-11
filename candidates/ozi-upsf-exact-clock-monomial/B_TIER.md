# OZI_UPSF_EXACT_CLOCK_AND_GRAM

**Tier:** B-Tier exact-arithmetic candidate  
**Operator revision:** `ozi-upsf-exact-clock-gram-v2`  
**Target branch:** `main`  
**Implementation status:** portable strict-C17 clock and Gram references compiled and tested; Windows/HIP admission pending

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

The descriptor obeys:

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

Character evaluations are optional pixel/readout maps. The full family of all `N` evaluations is injective, but a single cyclotomic evaluation is not.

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

## 6. Prime-field readout

For `N = 1080`, the regression field is

\[
p=2161,
\qquad
\omega=529.
\]

The root has exact order 1080. The evaluation is

\[
2^{-a}u^b
\mapsto
((2161+1)/2)^a529^b\pmod{2161}.
\]

One field gives exact identity regression and sound nonvanishing witnesses. It is not an injective representation of arbitrary large coefficients.

A complete CRT representation requires a published coefficient bound `B` and primes satisfying

\[
\prod_i p_i>2B.
\]

The fixed-limb regular representation is already injective for the frozen finite range.

## 7. Factorization-first positivity

For an exact analysis matrix `B`, retain

\[
\boxed{G=B^*B}
\]

as the primary positivity certificate.

Then

\[
c^*Gc=(Bc)^*(Bc).
\]

Strict positivity is reduced to full column rank. A nonzero maximal minor modulo an admissible prime is a sound characteristic-zero nonvanishing witness.

For the clocks

\[
(0,0),(1,0),(1,1),(2,3),
\]

the published modular Gram determinant is

\[
\boxed{1937\ne0\pmod{2161}.}
\]

This is a finite regression certificate only.

A lower bound should be certified, when possible, by an exact factorization

\[
G-cI=C^*C
\]

rather than by approximate eigenvalues.

## 8. Raw-C instruction set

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

## 9. Portable test obligations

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

Observed results:

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
PASS exact clock Gram: descriptor, adjoint, fixed limbs, residue, nonzero minor
```

## 10. Perfect representation result

For the finite common-clock delta orbit:

```text
clock state  -> (N,s,r)
pair Gram    -> (N,sigma,delta)
exact value  -> common denominator + fixed-limb Z[C_N] coefficients
rank witness -> modular maximal-minor certificate
```

This is a perfect finite arithmetic representation in the sense that every authoritative field is exact, finite, package-free, and deterministic.

Presentation remains non-authoritative. A palette or floating rendering may be generated from the exact object, but no rounded pixel feeds back into the operator state.

## 11. Optional exact sign route

Formal Gram factorization removes most sign problems. If a non-factorized real algebraic comparison remains, pass to

\[
y=u+u^{-1}
\]

and the maximal real subfield. For `N=1080` the degree is 144. A package-free sign oracle can use a published minimal polynomial, rational isolating interval, and integer Sturm or pseudo-remainder sequence.

This sign oracle is specified structurally but not yet implemented.

## 12. Claim boundary

This candidate does not prove:

- OZI;
- LINK;
- KINGS equivalence;
- PLSI conservation;
- RH or Montgomery;
- the second-order master Gram closure;
- reduction of the actual prime/zero receiver to the clock ring;
- Windows/HIP equivalence;
- injective CRT coverage;
- the real-subfield sign oracle;
- the 2.50 ms frame budget.

## 13. Admission path

```text
freeze exact descriptors
→ compile Windows CPU reference
→ audit fixed-limb bounds
→ implement actual selected analysis columns
→ retain B*B factorization
→ add exact rank/nonvanishing certificates
→ implement identical HIP descriptors and limbs
→ compare CPU/HIP bitwise
→ keep display outside operator authority
→ benchmark
→ admit only after review
```
