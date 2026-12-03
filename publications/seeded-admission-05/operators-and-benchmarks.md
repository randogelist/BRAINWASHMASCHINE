# Seeded admission operators and benchmark results

Each candidate evaluates a pixel at a fixed seed, clock sample and depth. In Witness Relay, admission chooses the next branch. In Forced Schur Disk it decides whether to continue an iteration. Cone Cocycle tracks losses and re-entries. Fourier Witness Atlas tests three sufficient certificates for a family of Fourier data, and Sylvester Pulse tests the inertia of a real symmetric matrix.

The marked presentation used version 1 of all five operators. The subsequent revision improves two strict boundary comparisons. Its 1080 × 1080 benchmark completed 4,320 synchronized frames within the 2.50 ms deadline on the tested Radeon RX 9070 XT. [Marked source](https://github.com/randogelist/BRAINWASHMASCHINE/commit/c51ea076f43934262657ba4494cbd2564ad83822) · [Refined source](https://github.com/randogelist/BRAINWASHMASCHINE/commit/022e76c4b19d4880109fcdce2070774b3d11488f)

## From a saved mark to an operator

A mark records the hexadecimal seed, operator revision, image dimensions, view, physical slider values and sampled time offsets. Use the literal seed, including leading zeroes, and the saved time offsets to reproduce the marked instant. The _physical_ depth is the integer supplied to the renderer. The stored PNG is the reference for that mark. [Example snapshot and controls](marks/witness_relay/mark-20261203T180734601Z-8C717A6D-4DAA-47D9-93EC-9BB1700C9230/snapshot.json) · [Its image](marks/witness_relay/mark-20261203T180734601Z-8C717A6D-4DAA-47D9-93EC-9BB1700C9230/preview.png)

For pixel $(i,j)$, raster width $W$, height $H$ and $s=\min(W,H)$, the initial chart coordinates are

$$
X=6(i+\tfrac12-W/2)/s,\qquad Y=6(j+\tfrac12-H/2)/s.
$$

The native C constructor restarts SplitMix64 from the instance seed for each frame. It converts the upper 53 bits of each draw to $U\in[0,1)$, or to $2U-1$ for signed coefficients. The draw order is fixed by the candidate. Reseeding changes those coefficients at the current control settings. Moving the clock changes how the **same** coefficients act. If $\theta$ is the phase slider and $\tau-1$ is the saved complex offset, the constructors use $u+iv=e^{i\theta}(\tau-1)$ and the four components $(u,v,-u,-v)$. One frame holds that sample fixed through all its stages. The linear and quadratic gains below are $L,B\in[0,2]$. [Seed arithmetic](../../logic/qft_seed.h) · [Clock and loop](../../logic/COMPLEX_TIME_LOOPS.md) · [Raster and device dispatch](../../visual/bench_qft.hip)

## 32 · Witness Relay

At $z_0=(0.46+0.025L)(X+iY)$, consider three disks with centers $c_j$ and radii $r_j$. Evaluate $g_j=r_j^2-|z-c_j|^2$. If every $g_j\le0$, the orbit stops. Otherwise choose the **first** $j$ in array order with $g_j>0$, including in overlaps, and advance

$$
z_{\mathrm{next}}=t_j+\lambda_j R_j(z-c_j).
$$

The seed perturbs three centers near $(-0.55,-0.30)$, $(0.56,-0.24)$ and $(-0.02,0.57)$, selects radii and rotations, and places $t_j$ near the next center in cyclic order. Each $\lambda_j=1.30+0.24B+0.12U_j$ exceeds one. The loop changes the disk positions and the branch rotations. Repeated expansion pulls boundaries of later disks back into narrow regions of the initial chart.

**Witness margin** colors the largest $g_j$ at the last tested point. An overlap may therefore have different disks defining its margin and its next branch. **Itinerary** records accepted indices as ternary digits and colors the address updated by $a\leftarrow(a+j)/3$, starting at $1/2$. More recent branches carry more color weight. **Handoffs** counts changes between successive accepted indices. [Constructor and recurrence](../../logic/qft_seeded_orbits.h) · [Observable colors](../../visual/seeded_orbits_device.h)

## 33 · Forced Schur Disk

Start at $z_0=(0.43+0.025L)(X+iY)$ and cycle through four seeded stages. With $w=z^2$, stage $j$ proposes

$$
z_{\mathrm{next}}=R_j\frac{w-a_j}{1-\overline a_j w}+h_j,
\qquad |a_j|<1,\quad |R_j|=1.
$$

Squaring and the disk automorphism each preserve the open unit disk. The additive forcing $h_j$ allows an interior seed to leave it. The seed sets the four automorphism parameters, rotations and forces. $L$ sets the scale of $|a_j|$, $B$ sets the scale of $|h_j|$, and the loop moves their directions.

For $z=U/V$, compute $D=V^2-\overline a_j U^2$ and $N=R_j(U^2-a_jV^2)+h_jD$. Continue exactly when $|N|^2<|D|^2$. Equality and a pole both end the orbit. A common power-of-two rescaling keeps the homogeneous pair in range. **Lifetime** counts accepted proposals. **Disk slack** uses $(|D|^2-|N|^2)/(|D|^2+|N|^2)$ at the last proposal. **Exit phase** uses the two components of $2N\overline D/(|D|^2+|N|^2)$ at exit or at the depth limit. [Homogeneous evaluator](../../logic/qft_seeded_orbits.h) · [Independent affine tests](../../logic/test_seeded_orbits.c)

## 34 · Cone Cocycle

Let $E=(0.92+0.10L)X$ and start from $(u_0,v_0)=(1,0.58Y)$. Sixteen real site potentials $a_j$ are built from pairs of seeded draws. The quadratic gain controls their amplitude, and two successive components of the clock drive deform each site differently. Each Jacobi transfer matrix has determinant one.

$$
\binom{u_{j+1}}{v_{j+1}}=
\begin{pmatrix}E-a_j&-1\\1&0\end{pmatrix}
\binom{u_j}{v_j}.
$$

A projective line belongs to the open cone when it has a representative with $u>|v|$, equivalently when $u^2-v^2>0$. The evaluator continues after a failure, so an orbit can re-enter. **Cone slack** measures $(u^2-v^2)/(u^2+v^2)$ at the terminal direction. **First loss** records the length of the initial uninterrupted admitted prefix. **Cone sheets** counts changes in the Boolean sign $u<0$ of the lifted amplitude and uses the terminal direction for shading. This separates trajectories with equal final margins but different intervening oscillations. [Transfer recurrence](../../logic/qft_seeded_orbits.h) · [Full-matrix reference](../../logic/test_seeded_orbits.c)

## 35 · Fourier Witness Atlas

This candidate uses a critical Sobolev norm on the unit three-torus. The three transverse shear modes are

$$
\frac{\cos(2\pi X_1)e_2}{\sqrt{\pi}},\qquad
\frac{\sin(2\pi X_1)e_2}{\sqrt{\pi}},\qquad
\frac{\cos(4\pi X_1)e_2}{\sqrt{2\pi}}.
$$

With normalized volume and Fourier multiplier $2\pi|k|$, these modes are orthonormal in $\dot H^{1/2}$. The seed sets an azimuth and elevation for the initial two-dimensional chart through coefficient space, and the zoom is $0.36+0.065L$. Write the three resulting coefficients as $(p,q,w)$. Let $f(x)=x(1-2|x|/3)$ and let $T$ subtract three above $1.5$, add three below $-1.5$, and otherwise keep its argument. Each of four seeded stages generates a new datum by

$$
p'=T(p+a_j f(q)+c_j),\qquad
q'=T(q+b_j f(p')-c_j/2),\qquad
w'=(0.57+0.085B)w+d_jp'q'.
$$

The loop drives the four shear, offset and coupling coefficients. Each stage represents a distinct datum. The analytical heat evolution used to evaluate a witness is a separate operation. [Chart, coefficients and stage recurrence](../../logic/qft_seeded_witness.h)

The physical amplitude unit is $R=1/(4\lVert Q\rVert)$ in the stated homogeneous graph norm. In these units the zero witness admits $\lVert(p,q,w)\rVert<1$. Heat references centered at $e_p=(1,0,0)$ and $e_q=(0,1,0)$ give sufficient open balls of radius $1/2$. On transverse shears the convection term vanishes. The inverse bound for each unit-axis heat reference gives $\beta_e\le2\lVert Q\rVert$, yielding the stated sufficient radius. Physical calibration would require a numerical value of $\lVert Q\rVert$. Falling outside the three balls leaves admission by other witnesses open. The disk, cone and matrix candidates in this batch use abstract algebraic admission rules. [Normalized witness bounds](../../logic/qft_admission_shell.h) · [Frozen-witness coordinates](../../logic/QFT_CRITICAL_DUAL_RESPONSE.md)

**First entry** searches stages $0$ through the selected depth for the first strictly positive ball margin. **Witness rescue** finds the first stage admitted solely by one of the two off-center balls. **Terminal witness** reports the membership mask at the final stage. Its bits $1,2,4$ correspond to the origin, $e_p$ and $e_q$ centers. Both the mask and the largest signed squared-radius margin determine the image. [Witness tests](../../logic/test_seeded_witness.c) · [Observable colors](../../visual/seeded_witness_device.h)

## 36 · Sylvester Pulse

Encode a symmetric form as $A=\left(\begin{smallmatrix}t+u&v\\v&t-u\end{smallmatrix}\right)$. Rotate the pixel chart by the seeded azimuth and scale it by $0.36+0.065L$ to obtain $(x,y)$. Start in the positive cone using

$$
M=\begin{pmatrix}1+0.20x&0\\y&0.75+0.125x\end{pmatrix},\qquad A_0=MM^\mathsf{T}+I/8.
$$

At stage $j$, let $P=\lambda R_j A R_j^\mathsf{T}$ with $\lambda=0.80+0.035L$ and planar rotation $R_j$. The implementation rotates the traceless pair $(u,v)$ by twice the physical angle of $R_j$. With $e=(1,0)^\mathsf{T}$, apply

$$
\delta=d_j\bigl(1-2\min(1,|e^\mathsf{T}Pe+c_j|)\bigr),\qquad A'=P+2\delta ee^\mathsf{T}.
$$

The congruence preserves positive definiteness. The signed rank-one pulse can change it. The seed selects four stage angles, biases $c_j$ and amplitudes $d_j$. The gain and loop modulate those choices. Strict admission requires $\det A>0$ and $t>0$. At zero determinant the form is singular. Negative determinant gives indefinite inertia, and positive determinant with $t<0$ gives negative-definite inertia. **Inertia** classifies the final form. **Switches** counts class changes from the initial positive state. **First loss** stops at the first singular, indefinite or negative-definite stage. [Matrix update](../../logic/qft_seeded_witness.h) · [Independent matrix checks](../../logic/test_seeded_witness.c)

## Revision boundary and replay

All original marks retain their v1 operator tags. Only Witness Relay and Forced Schur Disk advanced to v2. Both changes concern cancellation in a difference of squared lengths. Consider $x=1-2^{-53}$ and $y=2^{-26}-2^{-79}$. For these representable inputs, the exact margin of the unit disk is

$$
G=1-x^2-y^2=3\cdot2^{-106}-2^{-158}>0.
$$

For a relay disk centered at zero with squared radius one, v1 computed $-2^{-106}$ and rejected the point. For Schur with $z=0$, $a=0$, $R=1$, and $h=x+iy$, v1 rounded the squared lengths to equality and also rejected it. In v2, near the boundary, fused product residuals and error-free sums recover the sign of the represented normal-range operands. The regression obtains the rounded positive $G$ for Relay and $G/(2-G)$ for Schur. Replacing $y$ with $2^{-26}$ gives $G=-2^{-106}$ and both tests reject. This constructed case explains why exact historical replay selects the revision stored in the mark. [Marked v1 implementation](https://github.com/randogelist/BRAINWASHMASCHINE/blob/c51ea076f43934262657ba4494cbd2564ad83822/logic/qft_seeded_orbits.h) · [v2 regression](https://github.com/randogelist/BRAINWASHMASCHINE/blob/022e76c4b19d4880109fcdce2070774b3d11488f/logic/test_seeded_orbits.c)

## The 400 FPS internal test

The Windows benchmark rendered the 1080 × 1080 square used by the docked fullscreen layout on an AMD Radeon RX 9070 XT (gfx1201), with a 1920 × 1080 desktop. Each uninstrumented timing includes clock sampling, operator construction, GPU submission, synchronization, readback and host copy. Window painting, input handling and physical display scanout fall outside that interval. The 2.50 ms deadline applies to completed benchmark frames on this configuration. Other hardware, drivers and workloads require their own measurements. [Benchmark driver](../../visual/bench_controls.c) · [HIP dispatch and readback](../../visual/bench_hip.c)

Each run exercised three views, depths 8 and 16, and three presets. Each case contributed 48 uninstrumented frames to the gate, giving $3\times2\times3\times48=864$ frames per candidate. An additional 24 instrumented paired rounds per case supplied profiling data. The radius-0.5 loop ran at 0.0625 Hz, starting at 0, 1/8 and 3/8 turns. The third preset also changed the phase and two gains. Every ninth round selected the next deterministic seed group. The harness compared packed RGB against its full-grid reference, checked repeatability and tested changing and restoring a high seed bit. Run the checked-in gate on a configured Windows/AMD host with `build.cmd control-bench --batch`. [Verification and command entry point](../../build.cmd)

| Candidate | Run 1 peak (ms) | Run 2 peak (ms) | Run 3 peak (ms) |
|---|---:|---:|---:|
| Witness Relay | 1.537300 | 1.187300 | 1.298700 |
| Forced Schur Disk | 3.291900 | 1.223300 | 1.221800 |
| Cone Cocycle | 1.409900 | 1.142900 | 1.149100 |
| Fourier Witness Atlas | 2.350700 | 2.168200 | 2.302900 |
| Sylvester Pulse | 2.227300 | 1.869500 | 1.883900 |
| Deadline misses / timed frames | 1 / 4,320 | 0 / 4,320 | 0 / 4,320 |

Run 1 missed once in Forced Schur Disk. Run 2 qualified the complete marked v1 batch. Run 3 qualified the complete batch with Relay and Schur at v2 and the other three candidates at v1. The raw TSVs include the individual control settings, seeds, image signatures, medians, p95s, paired timing estimates and per-stage summaries. [Run 1](../../visual/benchmarks/seeded-batch-05-400fps/run-1.tsv) · [Run 2](../../visual/benchmarks/seeded-batch-05-400fps/run-2.tsv) · [Run 3](../../visual/benchmarks/seeded-batch-05-400fps/run-3.tsv)
