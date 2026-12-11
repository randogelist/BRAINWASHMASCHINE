# OZI_UPSF_BLOCK_SCHUR_RECEIVER_CERTIFICATE

**Tier:** B-Tier finite arithmetic reference  
**Revision:** `ozi-upsf-block-schur-receiver-v1`  
**Canonical master:** `OZI_UPSF_MASTER_ISOMETRY`  
**Primary rounds:** 42–43

## 1. Structured block

The reference uses the six target rows

\[
(2,3,5,7,11,13)
\]

and the five structured columns consisting of OZI harmonics \(0,1,2\) and the
singleton Ramanujan-shell columns \(q=3,5\). In the split field

\[
p=11927278273,
\qquad
\omega=10000,
\]

the unnormalized structured Gram has

\[
\Delta=\det(B^*B)=2517278601\pmod p.
\]

## 2. Block Schur regression

Use

\[
Z_1=(2,1,-1,1,-1,-1)^T,
\qquad
Z_2=(0,0,0,0,0,1)^T.
\]

The first column is the published \(H=1\) formal innovation under the integer
specialization \(X_2=2, X_3=3\). The second column tests the batch calculus.

The fraction-free Schur matrix is

\[
\widetilde S
=
\Delta Z^*Z-Z^*B\operatorname{adj}(B^*B)B^*Z
\]

and the exact regression is

\[
\widetilde S=
\begin{pmatrix}
2285562588&7681128544\\
4293833317&1702495825
\end{pmatrix}
\pmod p.
\]

Its determinant vanishes, as required by the six-row/five-structured-column
rank budget.

For

\[
R_{\mathrm{ff}}
=
\Delta Z-B\operatorname{adj}(B^*B)B^*Z,
\]

the test verifies

\[
B^*R_{\mathrm{ff}}=0,
\qquad
R_{\mathrm{ff}}^*R_{\mathrm{ff}}
=
\Delta\widetilde S.
\]

## 3. Receiver quotient regression

Define

\[
L_{\mathrm{ff}}
=
\operatorname{adj}(G)B^*,
\qquad
Q=BL_{\mathrm{ff}},
\qquad
G=B^*B.
\]

The test verifies

\[
L_{\mathrm{ff}}B=\Delta I,
\qquad
Q^2=\Delta Q,
\qquad
QB=\Delta B.
\]

For a nonzero test matrix \(M\), put

\[
N=M(\Delta I-Q).
\]

Then

\[
NB=0,
\]

so \(L_{\mathrm{ff}}\) and \(L_{\mathrm{ff}}+N\) represent the same receiver
class on the selected source. The program checks that their compressed
receiver Grams coincide.

## 4. Claim boundary

The program certifies exact finite algebraic identities. It does not claim:

- a second physical innovation direction;
- an ordered lower bound from the finite field;
- the actual critical receiver;
- Windows/HIP admission;
- asymptotic OZI, Montgomery, RH, or master closure.
