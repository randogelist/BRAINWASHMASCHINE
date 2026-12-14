# OZI_UPSF_PREFIX_DEFECT_COMPLETION

**Tier:** B-Tier finite arithmetic regression  
**Revision:** `ozi-upsf-prefix-defect-completion-v1`  
**Canonical master:** `OZI_UPSF_MASTER_ISOMETRY`

## 1. Prefix-window factorization

The increment matrix is

\[
X=
\begin{pmatrix}
1&0&0\\
1&1&0\\
0&1&1\\
0&0&1
\end{pmatrix},
\]

and the complete-prefix incidence matrix is

\[
U=
\begin{pmatrix}
1&1&1\\
0&1&1\\
0&0&1
\end{pmatrix}.
\]

The window matrix is

\[
Y=XU.
\]

The test verifies exactly

\[
Y^{T}Y=U^{T}X^{T}XU.
\]

Since \(\det U=1\), the increment and complete-prefix window systems have identical rank and determinant data.

## 2. Residual congruence

For the structured column

\[
B=(1,1,1,1)^T,
\qquad
A=B^TB=4,
\]

define the fraction-free Schur matrices

\[
S_X=4X^TX-(B^TX)^T(B^TX),
\]

\[
S_Y=4Y^TY-(B^TY)^T(B^TY).
\]

The test verifies

\[
\boxed{S_Y=U^TS_XU.}
\]

Thus cumulative-window formation and exact structured residualization commute.

## 3. Receiver-defect completion

Use

\[
T=
\begin{pmatrix}
1&0&1\\
0&1&1
\end{pmatrix},
\]

\[
F=
\begin{pmatrix}
1&1&0\\
0&1&1\\
0&0&1
\end{pmatrix},
\qquad
J_D=\operatorname{diag}(2,3,5).
\]

The exact positive defect is

\[
D=F^TJ_DF
=
\begin{pmatrix}
2&2&0\\
2&5&3\\
0&3&8
\end{pmatrix}.
\]

The observed receiver Gram is

\[
T^TT=
\begin{pmatrix}
1&0&1\\
0&1&1\\
1&1&2
\end{pmatrix}.
\]

Hence the completed sample Gram is

\[
G=T^TT+D
=
\begin{pmatrix}
3&2&1\\
2&6&4\\
1&4&10
\end{pmatrix}.
\]

The verified determinants are

\[
\det D=30,
\qquad
\det G=102.
\]

This is an exact square-root-free missing-channel decomposition.

## 4. Nonclaims

The matrices are finite regression objects. They do not identify the actual critical receiver, prove the receiver defect vanishes, establish a prime-window covariance theorem, or close the frozen master isometry.
