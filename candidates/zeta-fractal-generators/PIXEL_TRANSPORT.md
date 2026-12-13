# Reversible 1080 x 1080 RGB565 pixel transport

Revision: zeta-pixel-transport-v1. Scope: optional native reference raster and reversible arithmetic transport for all thirteen zeta geometries. This is a new finite-grid operator, not a claim that the earlier continuous time operator becomes exactly representable in binary floating point. The RGB565 baseline is a new deterministic preview raster, not a recovered original image or a pixel match to the SVG.

## 1. State and coordinate convention

Let \(G=(\mathbb Z/1080\mathbb Z)^2\). Use centered representatives \(C(a)\in[-540,539]\) of residues modulo 1080. Arithmetic on the screen is periodic. Columns are \(x+540\), rows are \((540-y)\bmod1080\), with nonnegative modulo; positive mathematical \(y\) points upward. This gives a bijection of centered lattice coordinates with row-major pixel indices.

A frame \(I:G\to\{0,\ldots,65535\}\) is an RGB565 field. Each word has five red bits, six green bits and five blue bits. Its payload is exactly
\[
1080^2\cdot2=2,332,800\ {\rm bytes}.
\]
Neither alpha blending nor interpolation is part of transport. Rasterization of the baseline is a separate, generally lossy map from geometry to a finite pixel field.

Let \(\rho(a/d)\) be nearest integer rounding with ties away from zero, where \(a\) is signed integer and \(d>0\). It is evaluated by exact integer division. Each update uses centered residues for subsequent shift evaluations.

## 2. Rational-clock lifting

The existing continuous clock reduces \(t\bmod1024\), with quadrant \(q=\lfloor(t\bmod1024)/256\rfloor\), remainder \(n=t\bmod256\) and \(u=n/256\). Its phase within a quadrant has sine \(v=2u/(1+u^2)=512n/(65536+n^2)\) and cosine \((1-u^2)/(1+u^2)\). The real rotation factors as
\[
R_u=
\begin{pmatrix}1&-u\\0&1\end{pmatrix}
\begin{pmatrix}1&0\\v&1\end{pmatrix}
\begin{pmatrix}1&-u\\0&1\end{pmatrix}.
\]
Indeed the diagonal is \(1-uv\), and the upper right is \(-2u+u^2v=-v\).

Define rounded lattice lifts for fixed \(n\):
\[
\begin{aligned}
h_n(y)&=\rho(-ny/256),\\
v_n(x)&=\rho(512nx/(65536+n^2)),\\
H_n(x,y)&=(C(x+h_n(y)),y),\\
V_n(x,y)&=(x,C(y+v_n(x))).
\end{aligned}
\]
The exact quarter rotation is \(Q(x,y)=(C(-y),x)\). Since \(Q^4=I\) on the finite torus, its inverse at quadrant \(q\) is \(Q^{4-q}\).

Use the same dyadic curvature \(b/1024\), integer \(b\in[-256,256]\), as the continuous reference. Its fixed time-mode viewport has \(2000/9\) pixels per normalized unit. The quadratic shear translated to integer pixel coordinates is
\[
k_b(y)=\rho(9by^2/2048000),\qquad S_b(x,y)=(C(x+k_b(y)),y).
\]
In particular the rounded shear is not a continuous polynomial on the torus. Every lookup is made at the current centered coordinate.

The discrete forward map is
\[
P_{t,b}=S_b^{-1}\circ Q^q\circ H_n\circ V_n\circ H_n\circ S_b .
\]
This is a lifted approximation to the continuous transformation, with exact finite periodicity and reversibility as its primary contract. It need not agree with the continuous SVG point positions after rounding; torus wrapping is deliberate. No global pixel-error comparison with that SVG is asserted.

## 3. Exact permutation and control-cocycle proof

A horizontal lift of the form \((C(x+f(y)),y)\) is a bijection for **every** integer-valued table \(f\), because the second coordinate is unchanged and subtraction of the identical table entry inverts the first coordinate in the cyclic group. The vertical case is identical. This argument applies to the rounded tables, not only to unrounded shears. No assumption of exact continuous rotation is needed.

Therefore the composition above is a permutation of all 1,166,400 positions, and its inverse is explicitly
\[
P_{t,b}^{-1}=S_b^{-1}\circ H_n^{-1}\circ V_n^{-1}\circ H_n^{-1}\circ Q^{4-q}\circ S_b.
\]
At ticks 0 and 1024, both linear lift tables are zero and the quadrant rotation is the identity. Hence \(P_{0,b}=P_{1024,b}=I\) for every admissible bend. The integer-tick composition law \(P_{t+r,b}=P_{t,b}P_{r,b}\) is generally not asserted, because of rounding and the nonuniform clock.

For arbitrary successive settings \(a=(t,b)\), \(a'=(t',b')\) define the exact control transition
\[
T_{a',a}=P_{a'}P_a^{-1}.
\]
Then
\[
T_{c,b}T_{b,a}=T_{c,a},\qquad T_{a,b}=T_{b,a}^{-1}
\]
where the subscripts in this identity are complete setting pairs. Thus intermediate curvature and tick changes can be handled without a loss of information. The reference forms each frame from the fixed baseline. The cocycle gives an equivalent incremental permutation if needed; a live incremental controller is not part of this source-only stage.

## 4. Exact screen isometry

For any scalar pixel field define the pullback operator \(\mathcal U_a I=I\circ P_a^{-1}\). Since \(P_a\) is a permutation,
\[
\#\{p:(\mathcal U_a I)(p)=r\}=\#\{p:I(p)=r\}
\]
for each RGB565 word \(r\). All histogram counts, bit-plane Hamming weights, and sums of arbitrary functions of a pixel word are invariant. For any two fields transported by the same permutation,
\[
\langle \mathcal U_a f,\mathcal U_a g\rangle_{\ell^2(G)}
=\sum_{p\in G} \overline{f(P_a^{-1}p)}g(P_a^{-1}p)
=\langle f,g\rangle_{\ell^2(G)} .
\]
This holds as an exact unitary operator on the complex vector space of fields; on RGB565 fields it is an exact word permutation. In fact every \(\ell^p\) distance between two same-transport scalar fields is preserved. This is distinct from the nonlinear planar metric of the continuous time mode. It is not a claim of preserving Euclidean screen distances or the continuous energy \(E_\kappa\) after quantization.

## 5. Native arithmetic and GPU admission contract

The three integer tables each have 1080 signed 16-bit entries: 6480 bytes of shift data, plus a quadrant selector. The largest numerator magnitude is at most \(9\cdot256\cdot540^2=671846400\) for the quadratic table; the vertical table's numerator is at most \(512\cdot255\cdot540=70502400\); the horizontal bound is \(255\cdot540=137700\). Signed 64-bit intermediates safely cover all calculations. The absolute shift maxima are no larger than 329, 539 and 540 respectively, so signed 16-bit storage suffices.

Per destination pixel, decode the index to centered coordinates, execute the six-stage inverse composition using bounded shift lookups and modular additions/subtractions, and read exactly one source word. Independent destination threads write disjoint output addresses; no atomics, integration, trigonometric functions, floating-point phase reduction or raster interpolation are needed for transport. The host can prepare tables once per selected clock/bend. This provides a direct plain-integer HIP kernel contract, not an implemented or tested HIP path.

At 400 frames/second, the minimum logical read-plus-write payload rate of this direct gather is \(2\cdot2332800\cdot400=1866240000\) bytes/second (1.86624 decimal GB/s), excluding tables, readback, host copy, display, baseline generation and all overhead. This is an arithmetic workload estimate, not a measured frame rate.

## 6. RGB565 reference raster and test fixtures

The opt-in C17 exporter uses the original finite reference segments and one fixed viewport normalization per candidate. Endpoints are rounded to integer pixel coordinates, lines use integer Bresenham sampling, colors are rounded to RGB565, and overlaps use last-write-wins. For candidate 14 each finite measure point is a pixel contribution; coincident raster points can overwrite, so rasterization does not preserve the underlying measure multiplicity. Once the baseline pixel field exists, transport preserves all its encoded words exactly.

Independent integer-division evaluations give these forward fixtures in centered coordinates:

| x,y | tick | bend numerator | output x,y |
|---|---:|---:|---|
| -540,-540 | 128 | 256 | 30,-494 |
| 539,539 | 1023 | -256 | -540,538 |
| 123,-321 | 257 | 192 | 281,212 |
| -17,513 | 769 | -255 | -457,316 |
| 312,-440 | 256 | 256 | 124,530 |
| 539,-540 | 1024 | -256 | 539,-540 |

The source contains forward and inverse checks against these fixtures, exhaustive enumeration of all pixels for eight selected tick/bend pairs, row-major coordinate round trips, neutral identity, and a patterned-word gather/recovery test. For each of the thirteen generated images the exporter checks the recovery of every original word from its forward-mapped location before writing. These tests are prepared, not native execution results. The fixtures were calculated independently using exact integer arithmetic, not by executing the C reference.

The exporter writes uncompressed top-down BMP files with 16-bit RGB565 masks (0xf800, 0x07e0, 0x001f) and explicit little-endian payload. The 2160-byte rows require no padding; each file has a 66-byte header and a 2,332,800-byte payload, total 2,332,866 bytes. Baseline and transported BMPs are both exported, alongside the corresponding continuous SVG for comparison. No checksum or digest is computed.

## 7. Single Windows command

From the repository root in an updated Windows checkout:

~~~powershell
.\candidates\zeta-fractal-generators\render_rgb565.cmd 9 128 256
~~~

Defaults: depth 9, tick 128, bend numerator 256. The launcher builds a standalone C17 executable using the established compiler selection and creates a fresh output directory under build. A failure stops the batch and leaves diagnostics and any partial files. The existing SVG-only launcher and active explorer remain unchanged in behavior. No live window or scheduler is launched by this command.

Evidence status: exact on-paper permutation and isometry derivations, independently evaluated integer fixtures, prepared native C source and test paths. No Windows native compilation, execution, BMP readback, HIP parity or 2.50 ms synchronized frame test has been observed. No provider-pin adoption, Lean work, runner freeze or production-catalogue integration.

## 8. Prepared native HIP transport

[HIP_TRANSPORT.md](HIP_TRANSPORT.md) derives an exact adjacent-shear fusion (four lookups in general, three in the first quadrant) and documents the standalone AMD HIP source, full inverse-index and RGB565 parity benchmark, and 2.50 ms transport-only admission gate. Native execution is pending; the active explorer is unchanged.

## 9. Reversible interventions and protected components

[CONTROLLABILITY.md](CONTROLLABILITY.md) derives the exact covariance and fixed-mask reachability theorem. A standalone C17 reference supports canonical XOR edits, full compatible target construction, cross-setting undo and rejection without partial mutation. Native tests are prepared; no new GPU timing or admission evidence is asserted.
