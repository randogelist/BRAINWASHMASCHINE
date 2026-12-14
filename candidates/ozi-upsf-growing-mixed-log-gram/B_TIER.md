# OZI_UPSF_GROWING_MIXED_LOG_GRAM

**Tier:** B-Tier finite arithmetic reference  
**Revision:** `ozi-upsf-growing-mixed-log-gram-v1`  
**Canonical master:** `OZI_UPSF_MASTER_ISOMETRY`  
**Round index:** `logic/OZI_UPSF_ARITHMETIC_ROUNDS_36_38_INDEX.txt`

## 1. Five-row mixed admission

On the prime rows

\[
(2,3,5,7,11),
\]

the candidate constructs the three actual OZI harmonic columns
\(1,u^{e_p},u^{2e_p}\) and the two exact singleton-shell columns

\[
s_3=(1/2,-1,1/2,1/2,1/2),
\]

\[
s_5=(1/4,1/4,-1,1/4,1/4).
\]

The common OZI denominator is

\[
D_5=4073524.
\]

At the split prime and root

\[
q_5=12220573,
\qquad
\omega_5=8,
\]

the exact determinants are

\[
\det \rho(B_5)=4848546,
\]

\[
\det \rho(B_5^*)=3850853,
\]

and

\[
\det \rho((1/5)B_5^*B_5)=6278579.
\]

All are nonzero modulo \(q_5\). This is a sound finite full-rank certificate.

## 2. Formal innovation algebra

On the six prime rows

\[
(2,3,5,7,11,13),
\]

the H=1 centered von Mangoldt column is retained symbolically as

\[
z=(X_3-1,X_2-1,-1,X_2-1,-1,-1).
\]

The formal Gram entries are degree at most two in the self-adjoint symbols
\(X_2,X_3\). In particular,

\[
\langle z,z\rangle
=
\frac{2X_2^2+X_3^2-4X_2-2X_3+6}{6}.
\]

No numerical logarithm enters the authoritative arithmetic.

## 3. Six-row determinant polynomial

The full matrix

\[
B_6(X_2,X_3)
=
[v_0\mid v_1\mid v_2\mid s_3\mid s_5\mid z]
\]

has determinant

\[
\det B_6(X_2,X_3)=\alpha X_2+\beta X_3.
\]

The common phase denominator is

\[
D_6=2981819568.
\]

At

\[
q_6=11927278273,
\qquad
\omega_6=10000,
\]

the coefficient images are

\[
\rho(\alpha)=7959225385,
\qquad
\rho(\beta)=3077576999.
\]

Both are nonzero. The consistency evaluation is

\[
\det B_6(2,3)=1296625221\pmod {q_6}.
\]

The physical theorem in Round 38 uses Baker's theorem to infer

\[
\alpha\log 2+\beta\log 3\ne0.
\]

The C program verifies the finite coefficient certificate only; it does not
implement or certify Baker's theorem.

## 4. Safe arithmetic contract

The implementation uses checked `uint64_t` multiplication, overflow-free
modular multiplication, exact prime enumeration, gcd/lcm, trial-division
primality, exact root-order checks and modular elimination.

Any future extension beyond the frozen row and denominator bounds must either
supply a larger checked representation or stop before overflow. Silent modular
wraparound is not an accepted extension.

## 5. Non-claims

This candidate does not establish:

- asymptotic OZI cancellation;
- universal odd-zeta irrationality;
- a growing-window innovation variance law;
- canonical innovation normalization;
- a critical-receiver near-isometry;
- Montgomery or RH;
- CPU/HIP equivalence;
- target-Windows compilation;
- explorer admission or frame-budget certification.
