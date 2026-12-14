# OZI/UPSF actual-prime Gram arithmetic

This B-Tier candidate compiles a bounded finite set of actual OZI Euler-product phases into an exact sparse rational cyclic-group-ring Gram matrix.

For `k >= 1` and prime `p`, put `s = 2k + 1` and

\[
V_k(p)=\prod_{\ell\le p,\ \ell\ {m prime}}(\ell^s-1).
\]

The exact phase is

\[
C_k(p)=\frac{a_k(p)}{V_k(p)},
\qquad
a_k(p)=\left(p^k\prod_{\ell\le p}\ell^s\right)\bmod V_k(p),
\]

reduced by the gcd. The implementation first constructs `V` with checked multiplication, then recomputes the Euler numerator modulo the completed `V`. It never constructs the generally larger integer numerator product.

For a finite prime sample, the reduced denominators are combined into one common denominator `D`. A harmonic difference `h` has the exact Gram entry

\[
a_h=\frac1n\sum_{p\in P}[h e_p]\in\mathbb Q[C_D],
\]

where `e_p` is the phase numerator over `D`. Equal residues are combined, terms are sorted, and the common rational coefficient denominator is reduced.

## Published regression

For `k = 1`, primes `2,3,5`, and harmonics `0,1,2`, the compiler verifies

```text
C_1(2) = 2/7
C_1(3) = 51/91
C_1(5) = 2770/2821
D = 2821
residues = 806, 1581, 2770
```

Using the split field

```text
q = 16927
root = 64 of exact order 2821
```

it reproduces

```text
det(B) = 15979 mod 16927
det(G) = 15312 mod 16927
```

for `G = (1/3) B*B`.

## Raw arithmetic boundary

The strict C17 reference uses only:

```text
uint32_t / uint64_t arithmetic
checked integer powers and products
overflow-free modular multiplication
trial-division prime enumeration
gcd and lcm
sorting and exact sparse aggregation
modular exponentiation and elimination
finite loops and comparisons
```

It uses no floating point, `math.h`, `complex.h`, FFT package, arbitrary-precision package, quadrature, or numerical differentiation.

The implementation is deliberately bounded. If the Euler denominator, common denominator, or other frozen field cannot fit the published `uint64_t` representation, it returns failure before overflow. A larger admitted range requires a fixed-limb or CRT extension with a separately published range proof.

## Build

```text
build.cmd
```

Portable strict-C17 validation result:

```text
PASS actual prime Gram: Euler phases, sparse Q[C_D], modular B and G, safe stop
```

This finite certificate does not prove OZI equidistribution, the second-order shell limit, RH, Montgomery, or the critical receiver theorem.
