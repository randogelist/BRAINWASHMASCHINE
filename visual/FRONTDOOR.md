# FRONTDOOR 2D

The native renderer samples the finite cylinders of the FRONTDOOR family in two dimensions. The construction comes from the certified Lean theorem `NumberTheory.Frontdoor.frontdoor_native` at revision `0ccf9f5b1a18d5a4b221d79dff5b31f9f96490e6`.

## Finite arithmetic

For base $b$ and dimension $s=p/q$, the evaluator constructs

$$
a_n=b^{3^{n+1}},\quad q_n=a_n+1,\quad r_n=a_n^2-a_n+1,
\qquad q_{n+1}=r_nq_n.
$$

It reduces $\theta=2(q-p)/(q+2p)$ to $A/B$. The ceiling $\lceil q_n^\theta\rceil$ is the smallest integer $z$ satisfying $z^B\ge q_n^A$. The unsigned integer layer computes that ceiling, the weight $w_n=\min(\lfloor r_n/2\rfloor,\max((n+3)^2,\lceil q_n^\theta\rceil))$, and the alphabet size $M_n=\lfloor r_n/w_n\rfloor$ exactly.

With a prefix of length $m$ removed, set $D_n=M_n-1$ and $R_{m,\ell}=\prod_{h=1}^{\ell}r_{m+h}$, with $R_{m,0}=1$. The normalized finite coordinate is

$$
Z_{m,L}=\frac{\sum_{\ell=0}^{L-1} A_{m,\ell}u_{m,\ell}}
                  {\sum_{\ell=0}^{L-1} A_{m,\ell}},
\qquad
A_{m,\ell}=\frac{D_{m+\ell}}{D_mR_{m,\ell}},\qquad
u_{m,\ell}=\frac{c_{m+\ell}-1}{D_{m+\ell}}.
$$

The CPU renderer draws two seeded digit streams with $1\le c_n\le M_n$. It evaluates the coefficient and digit ratios in MinGW `long double` using the leading limbs of the exact integers. Each coordinate is rounded to a pixel and accumulated with a 3 × 3 density splat. The report records the full exact integers and the rounded coefficient packet. The steep denominator growth can leave four small corner clusters visible at $s=0$.

## Windows entry points

- `build.cmd frontdoor` builds `build\frontdoor_plot.exe`.
- `build.cmd frontdoor-test` runs the arithmetic suite, also included in `build.cmd test`.
- `run_frontdoor.cmd` renders the four-panel atlas at $b=2$, with $s=0,1/4,1/2,3/4$, to `build\frontdoor-atlas\index.html`.
- `run_frontdoor.cmd --help` lists the custom render options. A custom run writes `frontdoor_2d.bmp` and `index.html` to `--outdir`, which defaults to `output`.

The CPU render runs from the command line. The atlas and reports can be opened separately.

| Option | Bounds |
|---|---|
| `--b` | 2 through 16 |
| `--s` | $0\le p\le q\le32$ and $q\ge1$ |
| `--level`, `--tail` | $0\le m\le4$, $1\le L\le5$, and $m+L-1\le4$ |
| `--points` | 1 through 10,000,000 |
| `--size` | 128 through 4096 pixels per side |
| `--seed` | Any unsigned 64-bit integer |
