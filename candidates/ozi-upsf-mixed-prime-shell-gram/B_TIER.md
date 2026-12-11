# OZI_UPSF_MIXED_PRIME_SHELL_GRAM

**Tier:** B-Tier finite arithmetic candidate  
**Revision:** `ozi-upsf-mixed-prime-shell-gram-v1`  
**Status:** source prepared and statically inspected; target Windows/HIP execution pending  
**Canonical parent:** `OZI_UPSF_MASTER_ISOMETRY`

## 1. Exact target

Use the common row set

\[
\Omega=(2,3,5)
\]

with uniform weight \(1/3\). For \(k=1\), the exact finite Euler phases are

\[
C_1(2)=\frac27,
\qquad
C_1(3)=\frac{51}{91},
\qquad
C_1(5)=\frac{2770}{2821}.
\]

Their common phase modulus and residues are

\[
D=2821,
\qquad
(e_2,e_3,e_5)=(806,1581,2770).
\]

The OZI columns are

\[
v_m(p)=u^{m e_p},
\qquad m=0,1,2,
\]

in \(\mathbb Q[C_{2821}]\).

The singleton \(H=1\) Ramanujan shell columns are

\[
s_3=(1/2,-1,1/2),
\qquad
s_5=(1/4,1/4,-1).
\]

The mixed analysis matrix is

\[
B_{\mathrm{mix}}
=
[v_0\mid v_1\mid v_2\mid s_3\mid s_5].
\]

## 2. Exact shell block

Under the uniform target metric,

\[
G_{\mathrm{shell}}
=
\begin{pmatrix}
1/2&-5/24\\
-5/24&3/8
\end{pmatrix},
\]

and

\[
\det G_{\mathrm{shell}}=\frac{83}{576}>0.
\]

The shell columns are therefore independent but not orthogonal on the selected
prime rows.

The vacuum couplings are

\[
\langle v_0,s_3\rangle=0,
\qquad
\langle v_0,s_5\rangle=-\frac16.
\]

## 3. Rank obstruction

The OZI submatrix \([v_0\mid v_1\mid v_2]\) is a three-node Vandermonde matrix.
The exact modular witness is

\[
\det B_{\mathrm{OZI}}
=15979\not\equiv0\pmod{16927}.
\]

Thus it has rank three. Since the complete mixed matrix has only three rows,

\[
\boxed{
\operatorname{rank}B_{\mathrm{mix}}=3.
}
\]

Consequently,

\[
\boxed{
\operatorname{rank}G_{\mathrm{mix}}=3,
\qquad
\det G_{\mathrm{mix}}=0.
}
\]

The five-channel source cannot be isometric in this three-row target.

## 4. Schur interpretation

Writing

\[
G_{\mathrm{mix}}
=
\begin{pmatrix}
G_{\mathrm{OZI}}&C\\
C^*&G_{\mathrm{shell}}
\end{pmatrix},
\]

we have

\[
G_{\mathrm{shell}}-C^*G_{\mathrm{OZI}}^{-1}C=0.
\]

This means the OZI columns already span every function on the finite three-row
sample. It does **not** mean that the global Ramanujan-shell sector is
reducible to OZI.

## 5. Raw-C verifier

The candidate reconstructs the OZI phases, builds the mixed matrix over the
split field

\[
\mathbb F_{16927},
\qquad
u=64,
\qquad
\operatorname{ord}(\nu)=2821,
\]

and verifies:

```text
OZI determinant = 15979
OZI Gram determinant = 15312
mixed analysis rank = 3
mixed Gram rank = 3
mixed Gram determinant = 0
shell determinant = 83/576
vacuum/q3 coupling = 0
vacuum/q5 coupling = -1/6
sample-rank obstruction = true
```

All divisions are exact modular inverses of declared rational denominators.
Real positivity of the shell block is certified by the explicit rational
matrix, not by an order on the finite field.

## 6. Claim boundary

This candidate does not prove:

- OZI prime-limit cancellation;
- integer-center to prime-center shell transfer;
- shell/OZI asymptotic decorrelation;
- canonical innovation normalization;
- critical-receiver near-isometry;
- Montgomery, RH, odd-zeta irrationality, or the full master isometry;
- Windows/HIP execution or repository admission.
