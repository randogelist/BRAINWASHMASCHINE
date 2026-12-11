# OZI/UPSF common-clock torus notebook

This native C17 notebook renders the finite cyclic compression of

\[
\exp\!\bigl(-(b+i t)|D|\bigr)\delta_0
\]

on \(\mathbb Z/1080\mathbb Z\). It is an arithmetic visualization of the common-clock algebra discussed around `OZI_UPSF_MASTER_ISOMETRY`; it is **not** a proof, Lean certification, prime-side realization, or HIP admission of that identity.

## Run on Windows

From the repository root:

```powershell
.\notebooks\ozi-upsf-common-clock-torus\run.cmd
```

The launcher uses `FRAKTAL_CC`, `C:\msys64\ucrt64\bin\gcc.exe`, or `gcc.exe` on `PATH`, in that order. It compiles and runs the arithmetic tests before creating:

```text
output/ozi_upfs_common_clock_1080.bmp
output/ozi_upfs_common_clock_1080.tsv
```

Set `QFT_NO_OPEN=1` to suppress opening the generated BMP.

## Exact finite arithmetic

For even \(N\), the DFT frequency set is

\[
0,1,\ldots,N/2-1,-N/2,\ldots,-1.
\]

The sample at residue \(x\) is

\[
u_x^{(N)}(b+i t)
=
\sum_{k\in\widehat{\mathbb Z/N\mathbb Z}}
 e^{-(b+i t)|k|}e^{2\pi i kx/N}.
\]

The implementation evaluates this with two finite geometric sums plus the Nyquist mode. It uses no FFT, quadrature, numerical derivative, external framework, or third-party numerical library.

The image uses columns for centered residues \(x\) and rows for generalized real time. Row zero is the exact finite delta state. The remaining 1079 rows are logarithmically spaced from \(1/1080\) to \(\log 1080\). The TSV records the exact row time and minimum, mean, and maximum density.

## Interpretation

- \(b=0\): the finite arithmetic delta at residue zero.
- \(b>0\): the cyclic Poisson semigroup smooths the state.
- \(b\to\infty\): every nonzero mode decays and the density approaches the Haar value `1`.
- \(t\ne0\): available in the arithmetic header as the common unitary phase evolution, though the first notebook image fixes \(t=0\).

The simulation is the common-clock receiver geometry only. Actual OZI fibres, KINGS coordinates, Ramanujan log shells, and the second-order Montgomery block would enter through additional arithmetic channel data rather than through this universal kernel alone.
