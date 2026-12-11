# OZI_UPSF_SCHUR_GROWTH_CERTIFICATE

**Tier:** B-Tier finite arithmetic reference  
**Operator revision:** `ozi-upsf-schur-growth-certificate-v1`  
**Parents:** Arithmetic Rounds 39–40  
**Claim boundary:** exact finite regression only

## 1. Structured block and innovation

For the first five structured columns, let

\[
A_m=B_m^*B_m,
\qquad
c_m=B_m^*z_m,
\qquad
d_m=z_m^*z_m.
\]

The Schur residual is

\[
s_m=d_m-c_m^*A_m^{-1}c_m.
\]

On the first five rows, the structured matrix is square and invertible, so

\[
s_5=0.
\]

## 2. Sixth-row recurrence

For the appended row \(b\) and innovation value \(\xi\), define

\[
\ell=bA_5^{-1}b^*,
\qquad
\varepsilon=\xi-bA_5^{-1}c_5.
\]

Then

\[
\boxed{
 s_6=s_5+\frac{\varepsilon^*\varepsilon}{1+\ell}.
}
\]

With \(\Delta_5=\det A_5\),

\[
L=\Delta_5(1+\ell),
\qquad
E=\Delta_5\varepsilon,
\]

and \(S_m\) the augmented Gram determinant, the fraction-free identity is

\[
\boxed{
\Delta_5 S_6=L S_5+E^*E.
}
\]

## 3. Verified finite constants

All residues below are modulo

```text
11927278273
```

with phase order and root

```text
2981819568
10000
```

The reference verifies:

```text
det A5 = 1702495825
s5 = 0
leverage = 352132391
1 + leverage = 352132392
right prediction error = 6373241329
left prediction error = 7677368939
det A6 = 2517278601
s6 = 4316532376
right fraction-free error = 4293833317
left fraction-free error = 7681128544
det augmented G6 = 2285562588
Delta5 * det(G6) = E_left * E_right = 1587391247
```

## 4. Interpretation

The zero five-row residual is caused by row saturation: five independent
structured columns span a five-point target. The sixth row creates a nonzero
prediction error and therefore a new innovation direction.

This is not a uniform lower bound and not an asymptotic innovation theorem.
It is an exact finite certificate for the row-admission mechanism.

## 5. Exclusions

The reference does not implement an actual critical receiver, physical
interval lower bounds, Windows/HIP parity, explorer admission, or a proof of
OZI, odd-zeta irrationality, RH, Montgomery, PLSI conservation, or the full
master isometry.
