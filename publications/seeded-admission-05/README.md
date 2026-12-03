# Seeded critical admission — review 05

Witness Relay drew two marks, one for its admission margin and one for the handoffs between witnesses. Each of the other four candidates drew one mark. Forced Schur Disk had the longest interval between slider inputs, 70.63 seconds. These six frames are the reviewer's selections from one session on 3 December 2026.

Each candidate gives *admission* a different mathematical meaning. A point can enter an open disk, a transfer vector can stay inside a cone, or a matrix can remain positive definite. The seed fixes the randomized choices for an operator. Reseeding draws another realization while keeping the controls and current loop phase. Depth limits the number of stages evaluated at each pixel. All six selections came from the running, fullscreen 1080 × 1080 canvas.

[Operator equations and benchmark comparisons](operators-and-benchmarks.md) · [Replay a marked frame on Windows](../../README.md#replay-a-published-mark) · [GitHub discussion](https://github.com/randogelist/BRAINWASHMASCHINE/discussions/2)

## The review

The batch ran from **18:07:12.650 to 18:10:40.703 UTC**, about 3 minutes 28 seconds. A mark records one press of the Mark button. *Slider span* measures elapsed time between the first and last slider input within a presentation and includes any pauses between edits. Presentation time runs from opening the candidate through pressing Next or Finish.

| Candidate | Presentation time | Slider span | Reseeds | Marks | Presentation records |
| --- | ---: | ---: | ---: | ---: | --- |
| Witness Relay | 30.66 s | 22.33 s | 9 | 2 | [B-Tier text](records/witness_relay/presentation.b-tier.txt) · [Session JSON](records/witness_relay/presentation.json) |
| Forced Schur Disk | 74.66 s | 70.63 s | 2 | 1 | [B-Tier text](records/schur_disk/presentation.b-tier.txt) · [Session JSON](records/schur_disk/presentation.json) |
| Cone Cocycle | 29.92 s | 26.60 s | 1 | 1 | [B-Tier text](records/cone_cocycle/presentation.b-tier.txt) · [Session JSON](records/cone_cocycle/presentation.json) |
| Fourier Witness Atlas | 28.00 s | 25.03 s | 3 | 1 | [B-Tier text](records/fourier_witness_atlas/presentation.b-tier.txt) · [Session JSON](records/fourier_witness_atlas/presentation.json) |
| Sylvester Pulse | 44.81 s | 41.64 s | 8 | 1 | [B-Tier text](records/sylvester_pulse/presentation.b-tier.txt) · [Session JSON](records/sylvester_pulse/presentation.json) |

## Witness Relay

Three open disks act as witnesses. The first disk in the operator's ordering that contains the current point applies its own expanding similarity to generate the next point. A point on a disk boundary fails that disk's strict test. The two selections below have the same depth and different seeds and views. [Orbit equations](../../logic/qft_seeded_orbits.h) · [View definitions](../../visual/seeded_orbits_device.h)

### Witness margin

At **18:07:34.601 UTC**, the reviewer marked depth **5** with seed **`19fe0981d328a2fe`**, after the fifth reseed. The thin rims trace points close to the disk threshold. The larger golden loops surround smaller blue pockets. [Snapshot and slider settings](marks/witness_relay/mark-20261203T180734601Z-8C717A6D-4DAA-47D9-93EC-9BB1700C9230/snapshot.json)

![Nested golden loops surrounding rounded blue pockets in the Witness Relay margin view](marks/witness_relay/mark-20261203T180734601Z-8C717A6D-4DAA-47D9-93EC-9BB1700C9230/preview.png)

### Handoffs

At **18:07:42.505 UTC**, the reviewer marked depth **5** with seed **`3179f4aa7ff1fc06`**, after the ninth reseed. This view counts changes of the active disk along the admitted orbit. Groups of smaller purple and copper arcs lie inside three overlapping lobes. [Snapshot and slider settings](marks/witness_relay/mark-20261203T180742505Z-89AB0EC2-B736-47CE-BAF5-D163842DE743/snapshot.json)

![Three violet lobes enclosing clusters of alternating copper and mauve arcs](marks/witness_relay/mark-20261203T180742505Z-89AB0EC2-B736-47CE-BAF5-D163842DE743/preview.png)

## Forced Schur Disk · Lifetime

Each stage squares the complex coordinate, applies a seeded disk automorphism, rotates the result and adds forcing. Writing the proposed point as $N/D$ gives the strict test $|N|^2<|D|^2$. The lifetime view records how many stages pass before the first failed proposal, up to the selected depth. The marked frame has a bright oval rim and broad pink and cyan bands that fold into fine structures along its sides. [Orbit equations](../../logic/qft_seeded_orbits.h) · [View definitions](../../visual/seeded_orbits_device.h)

Marked at **18:08:56.328 UTC** with seed **`f5ca059c47a30168`**, after the first reseed, at depth **16**. [Snapshot and slider settings](marks/schur_disk/mark-20261203T180856328Z-8D00BCE8-49FC-4D37-8FE4-D25B9FCF8D91/snapshot.json)

![Pink and pale blue folds inside a luminous oval on a brown field](marks/schur_disk/mark-20261203T180856328Z-8D00BCE8-49FC-4D37-8FE4-D25B9FCF8D91/preview.png)

## Cone Cocycle · Cone sheets

Each pixel supplies an energy and a starting slope. A sequence of determinant-one Jacobi transfer matrices propagates a real vector through a seeded potential. The cone contains projective lines with $|u|>|v|$. The iteration continues across departures and reentries. The sheet view follows sign changes of the lifted amplitude, giving the marked frame fine vertical bands across a red-to-green field. [Transfer equations](../../logic/qft_seeded_orbits.h) · [View definitions](../../visual/seeded_orbits_device.h)

Marked at **18:09:27.571 UTC** with seed **`c415dc78855e495f`**, after the first reseed, at depth **16**. [Snapshot and slider settings](marks/cone_cocycle/mark-20261203T180927571Z-AFB185C8-A328-47D7-93C9-F888594BD9F1/snapshot.json)

![Narrow vertical and slightly bowed bands across a red, violet, blue and green field](marks/cone_cocycle/mark-20261203T180927571Z-AFB185C8-A328-47D7-93C9-F888594BD9F1/preview.png)

## Fourier Witness Atlas · First entry

The state has three Fourier coordinates of a real, divergence-free shear on the three-torus. A seeded nonlinear map moves the state through these coordinates. The first-entry view asks when the state first lies inside any of three open witness balls and which tests pass at that step. The central ball has normalized radius 1 and the two off-center balls have radius ½. Physical amplitudes use the symbolic scale $1/(4\lVert Q\rVert)$. At depth 3 the large blue disk and its overlap with two smaller disks are easy to pick out. [Witness construction and normalization](../../logic/qft_seeded_witness.h) · [View definitions](../../visual/seeded_witness_device.h)

Marked at **18:09:54.504 UTC** with seed **`af6263274f80c8d9`**, after the second reseed, at depth **3**. [Snapshot and slider settings](marks/fourier_witness_atlas/mark-20261203T180954504Z-7C3F9367-0950-4D13-9BAF-FC10FEDE8BF1/snapshot.json)

![Large blue disk overlapping smaller mauve and yellow disks, with curved bands behind them](marks/fourier_witness_atlas/mark-20261203T180954504Z-7C3F9367-0950-4D13-9BAF-FC10FEDE8BF1/preview.png)

## Sylvester Pulse · Switches

Each pixel starts with a positive-definite real symmetric matrix. At each stage the operator rotates and scales the matrix, then adds a signed, rank-one pulse whose strength depends on the current state. The switches view counts transitions among positive definite, indefinite, negative definite and singular matrices. In the marked frame, green strips split and cross over a purple field. [Matrix update and strict test](../../logic/qft_seeded_witness.h) · [View definitions](../../visual/seeded_witness_device.h)

Marked at **18:10:39.672 UTC** with seed **`11dede5475ae568b`**, after the seventh reseed, at depth **16**. [Snapshot and slider settings](marks/sylvester_pulse/mark-20261203T181039672Z-7AB5F700-278E-4846-B8CA-4B6780BDDDD4/snapshot.json)

![Angular green ribbons crossing and doubling back on a deep purple field](marks/sylvester_pulse/mark-20261203T181039672Z-7AB5F700-278E-4846-B8CA-4B6780BDDDD4/preview.png)

## Reproduction and performance

The renderer revision for this review is **`c51ea076f43934262657ba4494cbd2564ad83822`**. Each snapshot JSON identifies the candidate revision, exact 64-bit seed, view, dimensions, physical slider values and complex-time offset needed for that frame. Preserve the seed as its 16 hexadecimal digits. Each B-Tier text lists the initial and final control states, the intervening reseed timestamps and the mark IDs in order. The batch ID is `session-19128-134407948325528482`. [Pinned renderer source](https://github.com/randogelist/BRAINWASHMASCHINE/tree/c51ea076f43934262657ba4494cbd2564ad83822)

The native replay verifier reproduced all six published PNGs at the pinned revision. Across 6,998,400 pixels, every red, green and blue channel matched.

The internal benchmark used the Radeon RX 9070 XT and a 2.50 ms deadline per synchronized 1080 × 1080 frame. The first trial recorded one late frame. After the Schur path began reusing opposite pixels, all 4,320 frames met the deadline in the final trial. The slowest frame took 2.1682 ms in Fourier Witness Atlas. These measurements cover the benchmark's tested seeds, depths, views and control settings. [First trial](../../visual/benchmarks/seeded-batch-05-400fps/run-1.tsv) · [Final trial](../../visual/benchmarks/seeded-batch-05-400fps/run-2.tsv)
