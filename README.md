# BRAINWASHMASCHINE

## Freeze 05 · Netcup Stream

[Start here](netcup-stream/README.md) · [Windows encoder](netcup-stream/docs/WINDOWS.md) · [Debian service](netcup-stream/docs/SERVER.md) · [Worked timeline and operations](netcup-stream/docs/OPERATIONS.md) · [Verification](netcup-stream/docs/VERIFICATION.md)

Queue local videos on Windows, encode them while uploading over SSH and let Netcup play the buffered segments through one public HTTPS channel. The standalone [netcup-stream](netcup-stream/) directory contains the sender, server, player, setup scripts and tests. Supply your own hostnames and publisher key when configuring a new instance. The earlier renderer remains available below.

## Freeze 04 · 100 animated zeta candidates

[Depth 16 gallery](gallery/depth-16/overview.png) · [Depth 9 gallery](gallery/overview.png) · [Controls and verification](GALLERY.md) · [Mathematical catalogue](candidates/zeta-fractal-generators/README.md)

Run `run_gallery.cmd` on Windows with the project's C17 and AMD HIP toolchain. The explorer opens at depth 16. The four object parameters evolve around the slider settings on a 16-second loop while the camera remains fixed. **Space** pauses motion, **D** switches between depths 9 and 16 and **G** followed by a number and **Enter** jumps to a candidate. Set **Loop radius** to zero to match the stills.

For offline viewing, open `gallery/depth-16/index.html`. Each preset links to the same candidate at depth 9. The 100 depth-16 stills matched the CPU reference. At 1080 × 1080 the median render time was 2.80 ms and 1,378 of 2,400 measured frames exceeded 2.50 ms.

[![All 100 zeta candidates at depth 16](gallery/depth-16/overview.png)](gallery/depth-16/overview.png)

## Frozen review 03

Run `run_archive.cmd` to build and open **Echo Memory**, **GolPhi Lace**, **GP Newton Garden**, **Potts Diamond** and **Cayley Defect** in the fullscreen explorer. Run `check_archive.cmd` for the CPU and HIP checks. [Review notes and equations](ARCHIVE.md) · [Recorded timings](visual/benchmarks/archive-fractals-400fps/initial.txt)

## Default explorer

A Windows-native explorer for mathematical operators built from scalar arithmetic. The current review presents five seeded critical-admission tests on a 1080 × 1080 canvas. **Reseed** draws a new instance and **Mark** saves the frame with its exact seed and controls. [Open the six-frame gallery](publications/seeded-admission-05/README.md) · [Operator equations and benchmark results](publications/seeded-admission-05/operators-and-benchmarks.md)

To open the explorer from a checkout, run the following in PowerShell. The build uses native MinGW-w64 GCC and the AMD Windows HIP 7 runtime and COMGR 3 DLLs. The separate `run.cmd` command evaluates the frozen QFT kick on the CPU.

```powershell
.\build.cmd explorer
.\run_explorer.cmd
```

| Directory | Owns | Build status |
|---|---|---|
| `logic/` | Projective kick and derivative, root solvers, escape maps, gasket and elliptic operators, numerical tests | Active |
| `sliders/` | Logarithmic octave selection, linear fine control and parameter bindings | Standalone Windows inspector and headless tests |
| `visual/` | Candidate review, preference marks, reference operators, traces and GPU timing | Optional Windows explorer and CPU / AMD HIP benchmark |
| `audio/` | Windowing samples and calculating their spectrum | Off |

## Logic boundary

The controls use one normalized coordinate per parameter. Dyadic mode explores orders of magnitude and Linear uses the selected octave as its range. Display mode determines resolution. Sampling and arithmetic precision are fixed. The performance target is 400 FPS, or 2.50 ms per synchronized frame. [Slider design](sliders/DESIGN.md)

A call to `qft_critical_evaluate` takes the complex seed as two doubles, the number of kicks, the common phase in radians, and the linear and quadratic kick gains. It returns the signed drift, its phase derivative at fixed seed, and a validity flag. A pole can be represented in the reciprocal chart. A vanishing homogeneous pair has no projective direction and yields an invalid result.

The same six inputs give the same response regardless of any device, clock, palette or control state. The QFT renderer supplies the operator parameters from the sliders and colours the returned drift and derivative. Linear and quadratic gain change the kick. Dual colour gain scales the displayed derivative. [Mathematical derivation](logic/QFT_CRITICAL_DUAL_RESPONSE.md)

## Run on Windows

Use the native MinGW-w64 C compiler. `build.cmd` looks for the installed UCRT64 compiler on C: and then for `gcc.exe` on PATH. Set `FRAKTAL_CC` to select another native GCC installation.

```bat
run.cmd
run.cmd -1.3 0.77 3 0.31 1 1
build.cmd test
```

The two run commands evaluate the same example. Output is one JSON object. The first six fields record the inputs. A defined response exits with 0, an undefined response with 1, and invalid arguments with 2. The test compares the evaluator with an independent normalized homogeneous orbit and checks the derivative by finite differences.

## Render FRONTDOOR 2D

Use the same native GCC toolchain as the main build.

```bat
build.cmd frontdoor-test
run_frontdoor.cmd
run_frontdoor.cmd --b 2 --s 1/2 --level 0 --tail 3 --points 1000000 --size 1400 --seed 441 --outdir output_custom
```

The default run writes the four-panel atlas to `build/frontdoor-atlas/index.html`. A custom run writes a 24-bit BMP and an HTML arithmetic report to the chosen directory. The CPU evaluator builds the FRONTDOOR denominator ladder, weights and digit alphabets with exact integer arithmetic, then samples the finite cylinders for rasterization. [Arithmetic and supported inputs](visual/FRONTDOOR.md)

## Inspect the sliders

Open `run_sliders.cmd` to launch the native Windows panel. The launcher builds it on first use. To rebuild after source changes, close the panel and run `build.cmd sliders`. Values live in the panel for the current session. Audio and the QFT renderer stay off.

Each row contains a rail and a switch. **Blue** spans the full normalized dyadic range `[0,1)`. **Red** expands the selected octave for linear editing. The thumb shows the position within the active range. Switching preserves the parameter value. At physical zero, red opens a band around zero.

Click the rail to jump to a position. Dragging a thumb moves it one pixel per horizontal mouse pixel in both modes. Hold **Shift** when starting a drag for finer control. Each logical pixel then moves one part in 1,048,576 of the active range, the same as one **Left** or **Right** arrow press. Depth moves continuously on screen and rounds to a whole kick at the operator.

## Review five seeded admission tests

Open `run_explorer.cmd` for the seeded review. Each visit opens with a fresh 64-bit seed. **Reseed** or **R** draws another realization of the same operator and keeps the sliders, view and transport settings. Pause to compare seeds at one time. Click the image to cycle its three views, use **Mark** or **M** to save the current state and **Next** to change candidate.

| Candidate | What the seed chooses | Strict admission test |
|---|---|---|
| Witness Relay | Three disks and the similarity selected by each disk | The first open disk containing the point selects the next step. A point on a rim can still enter another disk. |
| Forced Schur Disk | A sequence of disk maps and their forcing | After squaring the coordinate and applying the forced map, the homogeneous proposal must satisfy $\lvert N\rvert^2<\lvert D\rvert^2$. |
| Cone Cocycle | The coefficients of a sequence of determinant-one transfer matrices | A real direction $(u,v)$ lies in the open cone when $u^2>v^2$. Later stages can carry it back inside. |
| Fourier Witness Atlas | The orientation of a Fourier seed plane and the coefficients of its driven evolution | Three witness balls test the homogeneous half-derivative norm. The rescue view shows where an off-centre witness succeeds outside the zero witness. |
| Sylvester Pulse | The rotation and strength of signed rank-one pulses on a real symmetric form | Strict positive definiteness requires both eigenvalues to be positive. The inertia view distinguishes indefinite, negative and singular forms. |

The atlas uses normalized transverse shears on the three-torus. Its zero-witness radius is $1/(4\lVert Q\rVert)$ in physical amplitudes. Calibrating that amplitude scale requires the ambient bilinear norm. The other four candidates use their own algebraic tests. [GGH witness construction](https://github.com/randogelist/attack-on-stokes/blob/c5ed3080066b76bcacc094572cfbae3ab3be6d84/B-Tier-Major/GGH.txt)

Windows supplies each new seed. The host expands it into operator coefficients with SplitMix64. Snapshot JSON stores all 16 hexadecimal digits, including leading zeroes, together with the operator revision, sliders, view and loop phase. Each B-Tier text includes the initial seed, the reseed history and the final state. A reseed does not count as a mark or a slider input. [SplitMix64 reference implementation](https://prng.di.unimi.it/splitmix64.c)

Run `build.cmd control-bench --batch` to test 24 deterministic seed settings per candidate across three views and two depths. The first run had one frame over 2.50 ms. The final Schur kernel evaluates opposite screen coordinates together because its first operation squares the complex input. With this kernel, all 4,320 synchronized 1080 × 1080 frames finished within budget on the RX 9070 XT. The slowest took 2.1682 ms, including readback and host copy. Flipping only the high seed bit changed every tested frame, and restoring each seed reproduced the original pixels. The six marked frames were made with the v1 operators. Relay and Schur revision v2 use compensated products and sums when a strict boundary comparison is ambiguous in binary64. For deliberately constructed off-axis seeds, the correction distinguishes a positive slack of about $3\times2^{-106}$ from equality. All 4,320 frames met the same deadline in the v2 run, with a maximum of 2.3029 ms. [Seed timings and native-image checks](visual/benchmarks/seeded-batch-05-400fps)

## Replay a published mark

The six gallery images came from commit `c51ea076f43934262657ba4494cbd2564ad83822`. Add a detached checkout for that renderer, then pass the mark and the checkout to the current replay tool. The example uses the first Witness Relay mark. Each gallery entry links to its own JSON.

```powershell
git worktree add --detach ..\brainwash-reviewed c51ea076f43934262657ba4494cbd2564ad83822
.\build.cmd replay ".\publications\seeded-admission-05\marks\witness_relay\mark-20261203T180734601Z-8C717A6D-4DAA-47D9-93EC-9BB1700C9230\snapshot.json" "..\brainwash-reviewed"
```

Replay renders one offscreen frame from the recorded physical inputs, view, time offsets and 64-bit seed. It compares all RGB pixels with the sibling `preview.png`. Exit code `0` means every pixel matched, `1` reports a pixel mismatch and `2` reports an input, revision or replay error. For a mark made with the current renderer revision, omit the second argument. [Marked frames and manifests](publications/seeded-admission-05/README.md)

## Revisit five dynamical systems

Open `run_explorer.cmd --batch-04` to visit five operators. Click the image to cycle its three views, press **M** to mark the displayed state, and use **Next** to skip. **Finish** closes the fifth visit. Each candidate starts at depth 16 on the same 16-second drive loop. The per-candidate B-Tier text and snapshot records preserve the visit, controls and slider time.

| Candidate | What evolves | A view to try |
|---|---|---|
| Kicked Rotor | A periodic sequence of forces kicks the momentum before each drift around the torus. | Stretch shows how sensitive the final orbit is to a change in initial momentum. |
| Blinking Vortex | A particle rotates about two centres in turn. Its distance from the active centre sets the rotation angle. | Dye stripes fold as the two rotations compose. |
| Scattering Walk | At each of 32 sites a lossless scatterer splits the incoming amplitudes. The outgoing components travel in opposite directions and interfere on later encounters. | Current distinguishes left-moving from right-moving intensity. |
| Kicked Spin | A rigid kick tilts a point on the sphere. Its new latitude sets the strength of the following twist. | Return measures alignment with the initial spin. Stretch measures the mean squared local shear along its trajectory. |
| Echo Lattice | Opposing packets traverse a 64-site reversible Rule 54 ring. Several spacetime sections expose their interactions. | Collision shows where a joint history differs from the two packets evolved separately. |

The loop varies the kick, vortex strengths or scatterers in the first four systems. In Echo Lattice it sweeps through adjacent exact generations. The renderer interpolates their colours. [Standard-map kick and drift](https://www.scholarpedia.org/article/Kicked_rotor) and [microscopic dynamics of reversible Rule 54](https://arxiv.org/abs/2103.16543)

Run `build.cmd control-bench --batch-04` for the full native benchmark. Each candidate passed an entire 864-frame run on the RX 9070 XT at 1080 × 1080, including synchronization, GPU readback and host copy. The initial arithmetic missed 774 of 4,320 deadlines. The revised arithmetic computes opposite rotor seeds together and carries the vortex and spin rotation denominators across steps. Across the three runs of that revision, 12,954 of 12,960 frames finished within 2.50 ms. The final run had one overrun, a 3.188 ms vortex frame. [Recorded trials by candidate, view and depth](visual/benchmarks/dynamics-batch-04-400fps)

## Revisit critical admission

Open `run_explorer.cmd --batch-03` for two candidates at 1080 × 1080 in fullscreen. Click the image to cycle through three views. **M** or **Mark** saves the displayed frame and its parameters. **Next** opens the second candidate and **Finish** closes the review. Each visit has its own B-Tier text and first-to-last slider interval.

**Frozen Witness.** Each pixel starts a projective QFT orbit. For a normalized input pair, a kick proposes the endpoint $H$. Its Bloch radius is $r=\|H\|^2$. The orbit advances when $r<1$ and stops at the first equality or overshoot. The three views show how many kicks passed, the signed slack $1-r^2$ of the last proposal, and its direction. A vanishing output has a separate colour because its projective direction is undefined. The time loop changes the kick itself. Revision v1 compares binary64 squared norms. A proposal less than one unit of roundoff inside the boundary can round to equality and stop. Revision v2 resolves a rounded tie with compensated products and sums and keeps the sign of the recovered margin. The unit radius uses the normalized affine coordinates from the [kick derivation](logic/QFT_CRITICAL_DUAL_RESPONSE.md).

**Shear Witness Lens.** A pixel selects a finite Fourier shear on the three-torus. In orthonormal coordinates for the homogeneous half-derivative norm, the two squared witness scores are $p^2+q^2+T$ and $4[(p-1)^2+q^2+T]$, where $T$ is the sum of the higher-mode energies. The first view shows which open balls contain the seed. The second scales every nonzero seed onto the first sphere and shows where the second witness admits it strictly. The third shows the first Fourier shell where both tests fail. The time loop redistributes seed amplitudes across modes. The unit is the zero-witness radius $R=1/(4\|Q\|)$. For the second witness, a Neumann-series estimate gives a sufficient ball of radius $R/2$. For example, $(p,q,T)=(1,0,0)$ is on the first boundary and at the centre of the second ball. Converting these coordinates to physical amplitudes requires the ambient bilinear norm. [GGH witness and norm conventions](https://github.com/randogelist/attack-on-stokes/blob/c5ed3080066b76bcacc094572cfbae3ab3be6d84/B-Tier-Major/GGH.txt)

Run `build.cmd control-bench --batch-03` to check the native images and measure synchronized frames, including GPU readback and host copy. On the RX 9070 XT, the initial Frozen Witness kernel missed 143 of 864 frame deadlines. The revised kernel carries the homogeneous norm between steps and uses fused binary64 arithmetic. In the second run, Frozen Witness peaked at 2.0248 ms and Shear Witness Lens v2 at 1.8765 ms. All 1,728 frames met the 2.50 ms deadline. The compensated v2 orbit also passed all 864 deadlines, peaking at 2.2584 ms in the third run. Window painting is outside the measurement. [All runs by candidate, view and depth](visual/benchmarks/admission-batch-03-400fps)

## Revisit four fractal structures

Open `run_explorer.cmd --batch-02` to review four candidates in one window. Each uses a different construction and starts at depth 16. **Next** skips to a fresh set of sliders. **Finish** ends the batch on the fourth item. Click the image to cycle its three views. **M** or **Mark** saves the displayed frame.

| Candidate | Construction | What changes while it runs |
|---|---|---|
| Apollonian Packing | Circle inversions fill the gaps between tangent disks. | A Möbius map changes the relative radii while keeping the outer boundary fixed. |
| Golay Pair | A two-channel Rudin–Shapiro recurrence combines waves at dyadic frequencies. | The mixer angles redistribute spectral power. The three views show overlap and interference. |
| Open Baker | Two strips stretch and stack. Trajectories that enter the gap escape. | The widths of both strips vary. Forward and backward survival reveal different parts of the trapped set. |
| Menger Section | Base-three digits determine which cubes survive each level of a 3D sponge. | A plane changes its tilt and height. The section exposes different cavities and wall intersections. |

For the circle construction, the native test measures generated disks against Descartes tangency calculations. For Golay, it independently sums the polynomial coefficients. The baker test follows the full map and its inverse. The sponge test counts the surviving cubes and checks two exact planar sections. [Circle packing and inversions](https://arxiv.org/abs/math/0010298) and [Rudin–Shapiro polynomials](https://www.sfu.ca/~schoia/paper/rudin1.pdf)

Use `build.cmd control-bench --batch-02` to time the four structures, including GPU synchronization and host readback. At 1080 × 1080 the fourth run met all 3,456 deadlines. The slowest frame took 2.4218 ms. Across all four runs six of 13,824 frames exceeded 2.50 ms. [Measurements by candidate and view](visual/benchmarks/structures-batch-02-400fps)

## Revisit the five QQRH candidates

Open `run_explorer.cmd --batch-01` to review five QQRH wedge operators in one window. **Mark** or **M** saves the current frame. **Next** opens the following candidate immediately. **Finish** ends the fifth presentation. Closing the window ends the batch at the current item. Click the image to cycle its three views. Each candidate starts at depth 16, with its own sliders and a 16-second time loop.

| Candidate | Change to the orbit | Opening view |
|---|---|---|
| Clover | Multiplies the two shifted squares to form a quartic | Closest approach to the factor roots |
| Mirror | Conjugates the square at every step | Visits to the open wedge |
| Echo | Subtracts 7/16 of a previous iterate | Closest return between consecutive post-step points |
| Fold | Reflects both coordinates into the first quadrant before squaring | Escape |
| Gate | Uses the sector containing the squared iterate to select the next factor | Frequency of factor switches |

The operators share the two slope anchors from QQRH Wedge. The complex gain changes during the time loop. Each pixel supplies a seed. The diagnostics observe both seeds of each antipodal pair after their shared first image. [Five native operators](logic/qft_wedge_batch.h)

Each visited item has a separate B-Tier text and JSON record with its batch ID, position, explicit marks and first-to-last slider interval. A skip leaves the score unchanged. Each saved image refers to its own presentation, including when you press **Mark** and immediately press **Next**. [Snapshot records](snapshots/README.md)

Run `build.cmd control-bench --batch-01` to measure the five QQRH candidates at native 1080 square. Each candidate passed an entire 864-frame run within the 2.50 ms budget. The fourth batch run passed all 4,320 frames with a maximum of 1.2184 ms. Across all four runs, 17,277 of 17,280 frames met the deadline. The three overruns ranged from 2.5852 to 3.1937 ms. The test includes GPU synchronization and host readback. [Measurements by candidate and view](visual/benchmarks/qqrh-batch-01-400fps)

## Revisit QQRH Wedge

Open `run_explorer.cmd --qqrh-wedge` for an orbit portrait built from the two angular cutoffs in the QQRH project. The squared coordinate $z=(s-1/2)^2$ sends the slope-$m$ wedge boundary to $\cos(\arg z)=(1-m^2)/(1+m^2)$. At the default settings the two slopes are 2 and 11. Their boundary cosines are exactly $-3/5$ and $-60/61$. [QQRH wedge geometry](https://github.com/randogelist/QUASIQUASI-RIEMANN-HYPOTHESIS/blob/ae2d1401c94fa8d4c3c2d178d8a2965df0010718/QQRH_FULL_X_ANCHOR_2_LEAN_v0_1_0/QQRH_FULL_X_ANCHOR_2_LEAN_v0_1_0/AngularMaster/QQRHGeometry.lean)

Place conjugate points on the unit circle at each boundary angle. Their quadratic factor is $H_c(w)=1-2cw+w^2$. The new iteration alternates the two factors, $w_{n+1}=g H_{c_j}(w_n)$ with $j=n\bmod 2$. The complex-time loop changes $g$ and hence the orbit itself. The runner opens on wedge visits. Click once for closest approach to a factor root and again for escape. **M** saves the displayed frame. The points are chosen from the wedge geometry. Inferring zeros of the zeta function would require separate evidence. [Source factor](https://github.com/randogelist/QUASIQUASI-RIEMANN-HYPOTHESIS/blob/ae2d1401c94fa8d4c3c2d178d8a2965df0010718/QQRH_FULL_X_ANCHOR_2_LEAN_v0_1_0/QQRH_FULL_X_ANCHOR_2_LEAN_v0_1_0/AngularMaster/ConjugateFactor.lean) and [native operator](logic/qft_qqrh.h)

Each pixel supplies an initial $W_0$ in the centered chart $W_n=g(w_n-c_j)$. The runner precomputes the two constants $K_j=g^2(1-c_j^2)-g c_{1-j}$ once per frame on the host and evaluates $W_{n+1}=W_n^2+K_j$ on the device. Both signs of $W_0$ have the same first image. The wedge view counts post-step visits to the open sector of the incoming factor. The root view measures the smallest squared distance to either boundary point of that factor. **Space** pauses or resumes the time loop. [Arithmetic checks](logic/test_qqrh.c)

`build.cmd control-bench --candidate` times all three QQRH views at depths 8 and 16. The runner compares every packed pixel with direct evaluation of both initial signs. On the RX 9070 XT, runs two through four at 1080 square met all 864 deadlines each. Their slowest frames took 0.9743, 1.0429 and 2.4126 ms. Across all four runs one frame missed the deadline, taking 2.5418 ms. [Timing reports](visual/benchmarks/qqrh-wedge-400fps)

## Revisit the GGH critical shell on the three-torus

Open `run_explorer.cmd --ggh-torus` to inspect a moving oblique section of a periodic three-dimensional velocity field. Click the image to cycle through critical-energy density, signed helicity and enstrophy. The first view draws a pale contour where the local critical density equals its spatial mean. **Space** pauses time, and **M** or **Mark** saves the displayed state. The radius and frequency rails start at 0.5 and one cycle per 16 seconds. [Native operator](logic/qft_ggh.h)

For the zero reference, the GGH gauge reduces to $4\beta_0\|a\|_{\dot H^{1/2}}$. We take the critical norm as one in seed-space units. Calibration of $\beta_0$ would determine the physical amplitude at admission. Time redistributes the Fourier amplitudes along the normalized shell. The observer samples prescribed seeds at each instant. [GGH construction](https://github.com/randogelist/attack-on-stokes/blob/c5ed3080066b76bcacc094572cfbae3ab3be6d84/B-Tier-Major/GGH.txt) and [periodic critical energy](https://github.com/randogelist/attack-on-stokes/blob/c5ed3080066b76bcacc094572cfbae3ab3be6d84/B-Tier-Major-Major/T3_CriticalTransfer.txt)

The field has three transverse shears, $a=(A(y),B(z),C(x))$, sampled at $z=x+y+z_0$ in turns. Depth selects up to sixteen wavenumbers $2^j$. The zero and one depth settings both select the fundamental. Shape controls set the field of view and the decay of energy across shells. In the depth-five arithmetic test, the fundamental shell carries 40.63% of the energy at one time sample and 33.70% at the opposite sample. Both have unit total critical energy to binary64 precision. [Arithmetic test](logic/test_ggh.c)

`build.cmd control-bench --ggh` times coefficient preparation, rendering and synchronized readback on the running loop. The GPU evaluates each distinct row, column and diagonal once, then combines three cached samples per pixel. The benchmark checks its packed pixels against a direct full-frame evaluation. On the RX 9070 XT, the second and third runs passed all 864 deadlines each, with maxima of 1.4909 and 1.3429 ms. One frame in the first run took 2.7873 ms. [1080-square measurements](visual/benchmarks/ggh-torus-400fps)

## Revisit Talbot diffraction

Open `run_explorer.cmd --talbot-diffraction` to see a finite wave grating evolve on a fixed grid. The runner starts in motion at depth 8, loop radius 0.5 and one loop every 16 seconds. **Space** pauses or resumes it. Click the image to cycle through intensity, wave phase and probability current. **Mark** or **M** saves the displayed state and its sampled time.

Each standing wave carries a temporal phase $\exp(-i|k|^2 T)$, where $k$ is its spatial wavevector and $T$ follows the imaginary coordinate of the time loop, scaled by $2\pi$. Doubling a spatial frequency multiplies its temporal phase rate by four. Interference redistributes intensity across the fixed grating and the periodic phases produce revivals. This runner uses a finite two-dimensional spectrum. For background on grating revivals, see [Berry and Klein, *Integer, fractional and fractal Talbot effects*](https://research-information.bris.ac.uk/en/publications/integer-fractional-and-fractal-talbot-effects/).

On a resolved periodic grid, the magnitude of the first horizontal Fourier component of intensity changes from 0.18139648 to 0.03338370 at 3/32 of a revival and returns to 0.18139648 at one revival. A rigid translation preserves that magnitude. The total intensity stays constant through all three measurements. [Native arithmetic check](logic/test_talbot.c)

`build.cmd control-bench --talbot` advances the same loop by 2.50 ms for each paired measurement. It includes time sampling, coefficient preparation, rendering, GPU synchronization and host readback. At 1080 × 1080, 2,590 of 2,592 frames met the deadline. The third run passed all 864 frames with a maximum of 1.7523 ms. The two overruns in the other runs took 3.8551 and 3.2289 ms. [Timing reports](visual/benchmarks/talbot-diffraction-400fps)

## Revisit forced logistic stability

Open `run_explorer.cmd --forced-logistic` to explore a pair of alternating growth rates. Each pixel supplies two rates, $A$ and $B$. Each step applies $x'=r x(1-x)$ for the next rate $r$ in a repeating sequence. The first view follows the product of the derivatives $r(1-2x)$ along the sampled orbit. A magnitude below one means a sufficiently small perturbation contracts over the measured steps. Click the image to cycle through the views. **Mark** or **M** saves a frame in this candidate's registry. [Local marks](snapshots/README.md)

The sequence repeats $A,A,B$ from a starting value of $5/16$. The first four cycles settle the orbit. Depth counts subsequent cycles. **Multiplier** colours the measured contraction or expansion, **return** compares endpoints one and two cycles apart, and **itinerary** colours the final cycle's three visits above or below $1/2$ together with the total number of upper-half visits. [Operator](logic/qft_logistic.h)

Run `build.cmd control-bench --logistic` to compare each view with the independent step-by-step calculation. All 18 tested settings matched at 1080 × 1080 and 1920 × 1080. In three timed square runs, 2,554 of 2,592 frames met 2.50 ms. The second run passed every frame with a maximum of 2.084 ms. The first and third runs had one and 37 overruns respectively. The third overlapped the live explorer launch. [All three runs](visual/benchmarks/forced-logistic-400fps)

## Revisit Pascal Carry

Open `run_explorer.cmd --pascal-carry` to see the binary carry pattern at depth 8. The image uses two integer coordinates per pixel. Add them in binary and inspect the carries. Where the operands have no set bit in common, their sum needs no carry. Each binary digit then admits three pairs, `00`, `01` and `10`. Repeating those three choices at each finer scale produces the triangular pattern.

Click the image to change views. **Mark** or **M** saves that image, its slider settings and the presentation ID. Pascal Carry has its own preference score. On a 1920 × 1080 monitor the runner opens fullscreen with a native 1080 × 1080 image and ten sliders. [Local marks](snapshots/README.md)

**Lace** colours cells by the number of carries. **Chains** shows the longest run of consecutive carries. **Scales** shows the highest binary place that emitted a carry and the transitions between carried and uncarried places. Phase rotates the oblique sampling grid, the two shape sliders change its zoom and lateral position, and the complex-time loop translates it. Once the GPU selects the two integer coordinates, it computes all carry bits using `(x & y) | ((x | y) & ~(x + y))`. [Integer operator](logic/qft_carry.h)

Run `build.cmd control-bench --pascal` for the serial-adder comparison and native-resolution timing. At depths 8 and 16, all 2,592 timed frames over three runs met the 2.50 ms budget on the RX 9070 XT. The slowest took 1.4991 ms. [Three benchmark runs](visual/benchmarks/pascal-carry-400fps)

## Revisit Linked Twist

Open `run_explorer.cmd --return-islands` for the linked-twist map. Each step slides points horizontally and vertically on a square with opposite edges joined. Click the image to cycle through **winding**, **stretching** and **returns**. This candidate has eleven sliders. **Ctrl+Tab** toggles the edge-to-edge view. **F11** or **Esc** returns to the previous window. Use `--windowed` for a 512 × 512 image or `--loop` for a nonzero complex-time radius.

Click **Mark** or press **M** when you like a result. Each press saves a PNG and the matching slider and loop settings. The count beside **Mark** is this candidate's total across sessions. Marking identical controls twice gives the candidate two votes. The first seven sliders control depth, phase, the horizontal and vertical shears, colour gain, hue and exposure. The **eighth slider** controls shear reversal. The bottom three control loop frequency, radius and angle. [Local snapshot registry](snapshots/README.md)

On the period-two torus, let $f(t)=t(1-|t|)$ for $-1\leq t\leq 1$, extended periodically. One step applies the horizontal shear $x'=x+A f(y)(1-2\lambda |y|)$ and then the vertical shear $y'=y+B f(x')$, wrapping each coordinate modulo two. With reversal $\lambda=0$ the orbit is the original linked twist. For $\lambda>1/2$, the horizontal shear vanishes along two additional interior lines at $y=\pm1/(2\lambda)$ and reverses direction beyond them. Both shears still preserve area and are invertible. The neutral coefficients are $A=2.5$ and $B=-2.25$. The gain sliders and complex-time loop vary them independently. **Winding** follows net travel across the periodic square, **stretching** follows a horizontal unit tangent under the derivative, and **returns** colours each seed by its closest approach to its starting point after at least one step. [Operator](logic/qft_twist.h) · [Control coefficients](logic/qft_field.h)

Run `build.cmd control-bench --linked-twist` to check the linked-twist image against a full-grid render and time all three views at depths 3 and 16 with shear reversal at zero, halfway and near one. The GPU dispatch, synchronized readback and host copy together have a 2.50 ms budget. On the RX 9070 XT, all 2,592 timed frames over three consecutive 1080 × 1080 runs met the budget. The slowest took 1.719 ms. [Shear-reversal measurements](visual/benchmarks/linked-twist-reversal-400fps) · [Original linked-twist measurements](visual/benchmarks/linked-twist-400fps)

The preceding candidate was the McMullen pole map. `build.cmd control-bench --mcmullen` reproduces its benchmark. Three consecutive 1080 × 1080 runs passed on the RX 9070 XT with a slowest frame of 1.662 ms. [McMullen operator](logic/CANDIDATES_04_09.md#5--mcmullen-pole-map) · [Benchmark runs](visual/benchmarks/mcmullen-400fps)

The nine-operator dial and the earlier full explorer are available in [freeze_02](https://github.com/randogelist/BRAINWASHMASCHINE/tree/freeze_02).

### Presentation records

Each visible launch writes a B-Tier text file in `reviews/<candidate>/`. The presentation ID ties together the initial and closing states, the fractal revision, and the IDs of marks saved in that run. Each new mark carries the same presentation ID in its JSON. Pressing Mark still adds exactly one preference point.

On close, a sibling JSON records the window close time, first and last slider inputs, and the interval between them. The interval includes pauses between inputs and excludes the time before the first and after the last. One input has a span of zero. With no inputs the span is absent. Switching views, watching animation and taking a mark do not count as slider edits.

When Codex presents the renderer, it follows the session through close and asks for your impression in chat. An independent launch opens a native feedback window after the renderer closes. A saved reply goes beside that session's text record. `QFT_REVIEW_DIR` selects a separate review directory and `QFT_REVIEW_PROMPT=0` suppresses the native question for a chat handoff or an unattended test. Session timing works with GPU tracing disabled. Run `build.cmd review-test` to check recording and feedback behaviour.

To revisit the return-island presentation, use `run_explorer.cmd --return-islands`. It opens the returns view at depth 16 with shear reversal set to 0.75. The horizontal shear changes sign at $|y|=2/3$.

### Trace real edits

The explorer writes one local TSV file per session in `build/`. Each slider input records its row, gesture, editing mode, previous and new normalized values, and previous and new effective operator or palette values. Each row includes the active base-fractal number. The session also records view changes. Request IDs link edits to GPU completion and the first GDI paint. A rounded depth adjustment or a mode switch can produce an input without a frame. A drag can replace intermediate requests before the worker picks them up. Set `QFT_PREVIEW_METRICS=0` before launching to disable the trace and the extra GPU timing events.

Run the session report for the most recently updated recording, or pass a specific TSV filename after `trace-report`. It groups timings and misses by control, gesture and view. Input-to-paint starts in the application's edit handler and ends after the first GDI paint and flush. Desktop composition and physical display scanout follow that measurement.

Each trace row records the target width, height and fullscreen state. A change of viewport starts a new generation. The worker retires frames from an older generation before they can be painted at the new size.

```bat
build.cmd trace-report
```

### Isolate a slider's cost

```bat
build.cmd control-bench > build\control-sweep.tsv
```

Run `build.cmd control-bench --halley` to compare bases **2** and **1** at the same slider settings, time and view index. It samples unit duration and four points on the time loop at depths 3 and 16, reporting frame times, deadline misses and GPU dispatch and readback timings.

Run `build.cmd control-bench --sextic` for the same paired measurement of base **3** against base **2**. On the RX 9070 XT the sextic completed all 1,440 uninstrumented frames within 2.50 ms. Median render and readback across the 15 settings took 0.67–0.69 ms at depth 3 and 0.89–0.91 ms at depth 16. [Sextic reference measurements](visual/benchmarks/rx9070xt-lifted-sextic.tsv)

Run `build.cmd control-bench --candidates` to benchmark bases **4–8** at depths 3 and 16. It tests each view at five frozen complex-time samples, pairing each frame with the same operator and view at neutral time. On the RX 9070 XT, all 7,200 timed candidate frames met the 2.50 ms budget including synchronized readback and host copy. Elliptic doubling had the highest case median, 2.05 ms at depth 16. GPU dispatch took 1.79 ms in the corresponding instrumented run. [Full candidate measurements](visual/benchmarks/rx9070xt-candidates-04-08.tsv)

Run `build.cmd control-bench --cayley` for the same sweep on **9**. Across all three views, case medians ranged from 0.60 to 0.63 ms. All 1,440 timed Cayley frames met the 2.50 ms budget. The highest median occurred in **Inversion circles** at depth 16. [Full Cayley measurements](visual/benchmarks/rx9070xt-cayley.tsv)

Run `build.cmd control-bench --fullscreen` for the fullscreen square and `build.cmd control-bench --fullscreen-wide` for the edge-to-edge image. Both use the primary display and measure the first view of each operator at depths 3 and 16, pairing complex time 1.5 with time 1. GDI painting and display scanout follow the measured interval.

On the RX 9070 XT, the 1080 × 1080 square took a median 1.99 ms for Julia escape and 1.97 ms for the Cayley tree at depth 16, including GPU readback and host copy. Both met the 2.50 ms budget in all 48 samples at time 1.5. Across all nine bases and both depths, 533 of 864 samples met the budget. [Square fullscreen measurements](visual/benchmarks/rx9070xt-1080x1080.tsv)

At 1920 × 1080 edge-to-edge, the depth-16 Julia and Cayley medians were 3.15 and 3.12 ms including readback on the RX 9070 XT. Run `build.cmd viewport-test` to verify that landscape and portrait renders reproduce the central square at exactly the same sampling pitch. [Edge-to-edge measurements](visual/benchmarks/rx9070xt-1920x1080.tsv)

On the RX 9070 XT, the Halley renderer met the 2.50 ms budget in all 1,440 uninstrumented 512 × 512 samples. Median render and readback across the 15 settings ranged from 0.68 to 0.70 ms at depth 3 and from 0.78 to 0.80 ms at depth 16. Pixels stop iterating at first capture. [Halley reference measurements](visual/benchmarks/rx9070xt-cubic-halley.tsv)

The earlier radial-feedback experiment remains available for comparison with `build.cmd control-bench --forced`. [Radial-feedback reference measurements](visual/benchmarks/rx9070xt-forced-admission.tsv)

The sweep changes one slider at a time through the same encoder as the UI. It alternates each setting with the catalogue defaults in the same view. All 90 cases use 512 × 512 seeds. Each case has 48 warmed pairs for the full render time and 24 further pairs for the individual stages. Submission, waiting and the final host memory copy occupy successive CPU intervals. GPU dispatch and readback occur during that host work. The timing target is 2.50 ms.

On the RX 9070 XT, the contour view rose from 0.75 ms at depth 3 to 2.37 ms at depth 16. The GPU kernel grew from 0.52 to 2.12 ms in the profiled samples. Across all three views, depth 16 missed 6 of 144 render deadlines in the reference run. Depths 0, 3 and 8 each met all 144. With depth fixed at 3, the largest absolute paired median change from any of the other six field controls was 0.015 ms. Invalid device event spans are omitted from their individual stage statistics. The sweep records the valid sample count. [Reference sweep](visual/benchmarks/rx9070xt-controls.tsv)

Run `build.cmd control-bench --loop` to compare a frozen step with four quarter turns of a radius-0.5 circle across all three views. In the depth-3 reference run the twelve nonzero-radius cases had median render-and-readback times of 0.81–0.82 ms. All 576 frames met the deadline. The live trace records clock samples separately from slider gestures, with cumulative rendered, painted, missed and skipped counts. Set `QFT_PREVIEW_CLOCK_TRACE=all` to capture every animation tick. [Complex-time reference sweep](visual/benchmarks/rx9070xt-time-loop.tsv)

## Batch arithmetic

For seeds sharing depth, phase and both gains, pass one real/imaginary pair per line. This PowerShell example uses depth 3, phase 0.31 radians and unit gains.

```powershell
@('-1.3 0.77', '0 1', '1 0') | .\run.cmd --batch 3 0.31 1 1
```

The CLI returns one JSON object per seed in order. It reads up to 256 seeds at a time. An undefined seed yields a row with `valid:false`; the remaining seeds are evaluated and the process exits with 1. A malformed line stops processing with exit code 2 and its line number on stderr.

In C, call `qft_critical_evaluate_batch` with contiguous, non-overlapping input and output arrays. For each call the evaluator validates the common parameters and computes the phase rotation once. It advances a tile of 32 independent orbits through all kicks before loading the next tile. On the x64 build, the active tile occupies 1,280 bytes of scratch space regardless of total grid size. [Batch API](logic/qft_batch.h)

## Internal benchmarks

```bat
build.cmd bench
build.cmd bench 1
build.cmd bench 32 > build\timings.tsv
```

The benchmark runs the numerical tests first. It then warms and times both the scalar loop and the batch evaluator with identical row-major inputs and output stores. It uses cell centres in the square from −3 to +3 on each axis, phase 0.31 and unit gains. The 32×16 and 512×512 grids exercise 20 KiB and 10 MiB of input and output buffers respectively. Depths 0, 3 and 16 expose initial evaluation cost and the cost of longer orbits.

Each timing row gives the median and range of nine single-threaded samples, in nanoseconds per seed, plus throughput in millions of seeds per second. The timer is Windows `QueryPerformanceCounter`. Repeated sweeps amortize timer overhead and the two paths alternate their order. Allocation, input generation, numerical checks, parsing and output formatting take place outside the timed interval. Speedup is the median of the paired scalar-to-batch time ratios.

An untimed pass counts completed kicks, kicks ending in the reciprocal chart and chart changes per grid. Each timed sample's output is checked against that pass. These counts describe the arithmetic workload. Cache misses would require hardware performance counters.

Pass a power of two from 1 through 256 to try a different tile size. Tile 1 retains the shared rotation and removes interleaving across seeds. Compare it with the default on the same machine and workload. The reference run used a Ryzen 9 9950X3D, Windows x64, native GCC 16.2.0 and `-O2`. [Reference timings](logic/benchmarks/9950x3d.tsv)

For the 512×512 grid at depth 16, the tile sweep measured 218 ns/seed with one orbit and 134–141 ns/seed with blocks of 8, 16, 32, 64 or 128. We selected 32 for its small working set and performance in that group. The subsequent default run measured 136 ns/seed, with a paired speedup of 1.82× over scalar execution.

## CPU logic and GPU rendering

The CPU owns the simulation state. At startup it compiles the HIP kernel for the selected AMD device and loads the resulting code object. For each frame it sends the grid dimensions, kick count and phase rotation. Each GPU work item evaluates one seed and writes two RGB values to memory. CPU and GPU use the same double-precision orbit and derivative arithmetic. The GPU uses single precision for the final colours.

The host is C17. The optional benchmark calls the AMD HIP 7 runtime and COMGR 3 compiler C interfaces provided by the Windows driver. The ordinary CPU executable needs only the C runtime. The device source uses a HIP kernel entry point, thread indices, basic arithmetic and a base-2 exponential for the palette. The RX 9070 XT is AMD target `gfx1201`. [AMD Windows GPU support](https://rocm.docs.amd.com/projects/install-on-windows/en/latest/reference/system-requirements.html)

The host computes the next phase from 1,024 CPU probe seeds. For this benchmark the update in radians is `phase + 0.03 + 0.02 × mean(dual / (1 + abs(dual)))`. This is a timing workload for the handoff, separate from the analytic control laws in the derivation. A four-frame sequence starts at 0.31 radians with unit kick gains.

```bat
build.cmd render-bench
build.cmd render-bench 1
```

The optional number sets the worker count for the CPU rendering baseline. The default uses up to 16 workers. The benchmark runs three schedules for the same phase sequence.

| Schedule | Work within one synchronized frame |
|---|---|
| `cpu` | CPU workers render the full frame. The controlling CPU thread evaluates the probes. |
| `gpu_serial` | The CPU submits the operator, waits for the full RGB buffer in host memory, then evaluates the probes. |
| `gpu_overlap` | The CPU submits the operator and evaluates the probes while the GPU runs. It joins the GPU and completes readback before advancing the frame. |

Initialization, compilation and module loading precede the timed frames. The output reports compilation and loading times separately. Frame times include submission, control arithmetic, synchronization and readback. HIP events supply a separate driver-reported dispatch interval that can overlap host work. After each frame the benchmark compares every colour channel with a CPU reference, accepting a difference of one 8-bit level. It also checks the full phase sequence. After warm-up, nine rounds rotate the three schedules. Each reported frame time is the median of the four-frame round averages. The frames stay in memory.

On the Ryzen 9 9950X3D and Radeon RX 9070 XT, the 512×512 grid at depth 16 took 5.52 ms per frame on 16 CPU workers, 3.12 ms with a serial GPU handoff and 2.92 ms with CPU control work overlapped. On the smaller 129×97 grid at depth 3 the CPU finished first, at 0.26 ms compared with 0.32 ms for the overlapped GPU schedule. [Measured timings](visual/benchmarks/rx9070xt.tsv)

## Migration baseline

The native layout follows the pre-migration catalogue in Git history. Its original sources, launchers, assets and validation files remain available together at commit `bae1155a360ccbc059777c2c730166a926ff2073`. [Browse the historical catalogue](https://github.com/randogelist/BRAINWASHMASCHINE/tree/bae1155a360ccbc059777c2c730166a926ff2073)
