# OZI_UPSF_EXACT_CLOCK_MONOMIAL

**Tier:** B-Tier exact-arithmetic candidate  
**Operator revision:** `ozi-upsf-exact-clock-monomial-v1`  
**Target branch:** `main`  
**Implementation status:** portable strict-C17 reference compiled and tested; Windows/HIP admission pending

## 1. Purpose

This candidate removes transcendental and floating-point arithmetic from the finite common-clock core.

For even `N`, define the DFT frequencies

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

It represents the analytic time

\[
z=s\log2+i2\pi r/N,
\]

but the kernel does not evaluate `log`, `pi`, `exp`, `sin`, or `cos`.

## 2. Exact multiplier

The spectral multiplier is

\[
\boxed{
M_{s,r}(k)=2^{-s|\nu_k|}\zeta_N^{-r|\nu_k|}.
}
\]

The raw-C normal form is the pair

\[
\boxed{
(a_k,b_k)
=
(s|\nu_k|,-r|\nu_k|\bmod N).
}
\]

The pair means

\[
2^{-a_k}\zeta_N^{b_k}.
\]

Composition is exact:

\[
(a,b)(c,d)=(a+c,b+d\bmod N).
\]

Therefore

\[
M_{s,r}M_{s',r'}=M_{s+s',r+r'}
\]

reduces to integer addition and modular reduction.

## 3. Exact whole-state representation

For the delta launch, every initial spectral coefficient is one. The complete orbit is therefore determined by

```text
N, s, r
```

and the frozen frequency convention.

No array is mathematically necessary. The `k`-th coefficient is generated on demand.

This is the smallest perfect representation of the finite orbit in its diagonal basis.

## 4. Formal spatial term

At residue `x`, the `k`-th inverse-DFT term is

\[
2^{-s|\nu_k|}\zeta_N^{kx-r|\nu_k|}.
\]

The reference kernel returns its exact pair

\[
(s|\nu_k|,kx-r|\nu_k|\bmod N).
\]

Summing the terms may be realized by:

1. a formal cyclic group-algebra sum;
2. exact cyclotomic coefficients;
3. finite-field evaluations and CRT reconstruction.

The reference candidate implements the formal monomial layer and one finite-field regression representation.

## 5. Raw-C instruction set

The exact core uses only:

```text
uint32_t and uint64_t arithmetic
addition
subtraction after checks
multiplication with width bounds
remainder
bit operations
finite loops
comparisons
```

It uses no:

```text
math.h
complex.h
FFT package
arbitrary-precision package
numerical derivative
quadrature
floating-point tolerance
```

## 6. Finite-field regression representation

For `N = 1080`, use

\[
p=2161,
\qquad
\omega=529.
\]

The root has exact order 1080 because

\[
529^{1080}\equiv1\pmod{2161},
\]

while its powers at `1080/2`, `1080/3`, and `1080/5` are not one.

The representation is

\[
2^{-a}\zeta_{1080}^{b}
\mapsto
((2161+1)/2)^a529^b\pmod{2161}.
\]

One field validates identities but is not an injective encoding of arbitrarily large integral coefficients.

## 7. Exact test obligations

The reference test verifies:

1. root order;
2. semigroup composition for all 1080 frequencies;
3. finite-field delta launch;
4. mass preservation;
5. reflection symmetry at real time;
6. vacuum-mode invariance.

The observed portable result is:

```text
PASS exact clock monomial: root, semigroup, delta, mass, reflection, vacuum
```

## 8. Perfect spatial representation route

For full exact spatial reconstruction at maximum dissipative depth `S`, use either:

### Fixed-limb cyclotomic route

For `N = 1080`,

\[
\Phi_{1080}(X)
=X^{288}+X^{252}-X^{180}-X^{144}-X^{108}+X^{36}+1.
\]

Scale by `2^(540 S)` and accumulate signed powers of two in 288 cyclotomic coefficients.

### CRT route

Choose primes `p_i = 1 mod 1080` with exact-order roots and prove

\[
\prod_i p_i>2B,
\]

where `B` bounds every centered integral coefficient. The residue tuple is then injective.

Neither route requires an external package; both require additional admission code and a published range proof.

## 9. Claim boundary

This candidate proves only that the finite common-clock kernel has an exact package-free representation and that the reference arithmetic passes its finite regression tests.

It does not prove:

- OZI;
- LINK;
- KINGS equivalence;
- PLSI conservation;
- RH or Montgomery;
- the second-order master Gram closure;
- Windows/HIP equivalence;
- the 2.50 ms frame budget.

## 10. Admission path

```text
freeze exact descriptor
→ compile Windows CPU reference
→ add exhaustive range tests
→ implement cyclotomic or CRT spatial reconstruction
→ translate exact integer kernel to HIP
→ compare CPU/HIP descriptors exactly
→ audit all bounds and serialization
→ benchmark
→ admit only after review
```
