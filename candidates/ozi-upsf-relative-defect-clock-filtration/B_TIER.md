# OZI_UPSF_RELATIVE_DEFECT_CLOCK_FILTRATION

**Tier:** B-Tier finite arithmetic regression  
**Revision:** `ozi-upsf-relative-defect-clock-filtration-v1`  
**Canonical master:** `OZI_UPSF_MASTER_ISOMETRY`

## 1. Relative defect

For a positive sample Gram `G`, observed receiver Gram `H`, and positive defect

```text
D = G - H,
```

the relative loss is

\[
\eta(G,D)=\sup_{v\ne0}\frac{v^*Dv}{v^*Gv}.
\]

A rational upper bound is exact matrix arithmetic:

\[
\eta(G,D)\le a/b
\iff
 aG-bD\succeq0.
\]

A null vector of `aG-bD` with positive `G`-norm proves optimality.

## 2. Regression matrices

```text
G = [3 2 1;
     2 6 4;
     1 4 10]

H0 = [1 0 1;
      0 1 1;
      1 1 2]
```

The added output layers are

```text
H1 = 2 (1,1,0)^T (1,1,0)
H2 = 3 (0,1,1)^T (0,1,1)
H3 = 5 (0,0,1)^T (0,0,1)
```

and

```text
G = H0 + H1 + H2 + H3.
```

The tail defects have exact optimal relative sizes

```text
eta(D0) = 1
eta(D1) = 5/6
eta(D2) = 35/51
eta(D3) = 0
```

with null witnesses

```text
(-1,-1,1)
(-2,1,4)
(1,-5,7).
```

## 3. Clock completion

The second regression uses

```text
Gc = diag(1,2,3)
L  = diag(0,1,2)
T  = [1 0 0;
      0 1 0]
J  = diag(1,2)
M  = diag(0,1)
```

and defect output

```text
F  = [0 0 1]
Jd = [3]
Md = [2].
```

It checks

\[
G_cL=L^TG_c,
\quad
JM=M^TJ,
\quad
MT=TL,
\]

\[
F^TJ_dF=G_c-T^TJT,
\quad
M_dF=FL.
\]

Thus the augmented receiver is both lossless and clock-covariant.

## 4. Claim boundary

The candidate verifies only the stated finite integer identities. It does not
supply an actual critical receiver, a PLSI generator, an asymptotic relative
defect rate, Windows/HIP parity, or a master-identity proof.
