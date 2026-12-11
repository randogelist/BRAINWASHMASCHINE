# OZI/UPSF prefix-window and receiver-defect completion

This strict C17 candidate verifies two exact finite reductions:

1. cumulative prime-window columns are obtained from one-step increments by a unimodular upper-triangular incidence matrix;
2. a contractive finite receiver is completed to the sample Gram by an explicit positive defect channel.

The candidate is subordinate to:

```text
logic/OZI_UPSF_ARITHMETIC_ROUND_46_MULTWINDOW_INCREMENT_INCIDENCE_FACTORIZATION.txt
logic/OZI_UPSF_ARITHMETIC_ROUND_47_RECEIVER_DEFECT_COMPLETION.txt
```

## Build

From this directory on Windows:

```powershell
.\build.cmd
```

Expected signal:

```text
PASS prefix/defect completion: triangular windows, residual congruence, exact lossless receiver
prefix_det=1 defect_det=30 sample_det=102
```

## Arithmetic boundary

The reference uses signed fixed-width integer matrix arithmetic only. It uses no:

```text
math.h
complex.h
floating point
FFT package
arbitrary-precision package
quadrature
numerical differentiation
tolerance comparison
```

## Claim boundary

The integer matrices are regression data for the exact algebra. They are not actual OZI prime-window data and do not supply the actual critical receiver. The candidate does not prove asymptotic OZI, Montgomery, RH, UPSF, odd-zeta irrationality, or the second-order master limit.
