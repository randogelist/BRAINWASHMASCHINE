# Zeta torus review

Run **run_zeta.cmd** to start the five operators in the native fullscreen explorer. Use **M** to save the displayed frame and parameters, click the canvas to cycle three views, and choose **Next** to continue. **Finish** closes the last visit. Every candidate starts at depth 10 on a 16-second loop. The maximum depth is 16. The original freeze is unchanged.

This review uses the [December 12 notebook at 9b17d30](https://github.com/randogelist/BRAINWASHMASCHINE/tree/9b17d307f3e016527aa17f6defa80d3c4b86d776/logic). The geometry of the first operator follows the published recursion. The other four are explorations based on the equations. Palette, camera, number of roots, finite truncations and time paths are choices for this review.

## 1. Quarter Scale

For each of 21 roots, a binary address turns by ±[π/7 + (π/5)(ζ(2j+1)−1)] at step j. Draw the straight segment of length ℓ₀ λ^(j−1) in the new direction. This implements [round 30, FR-4 through FR-6](logic/ZETA_PHASE_NONSTATIONARY_FRACTAL_ROUND_30_B_TIER.txt) and [round 36, AR-10 and AR-11](logic/ZETA_FRACTAL_ADDRESS_RESOLVENT_ROUND_36_B_TIER.txt). At default coupling 1, λ is 1/4. The clock moves the root circle and the length scale while the quarter ratio stays fixed. Higher coupling broadens the canopy. Only λ below sin(π/7)/(1+sin(π/7)) is covered by the cited separation argument. The dimension statement concerns the infinite endpoint set. The rendering shows finite edges.

## 2. Periodic Addresses

Each of 2^d binary words repeats with period d. For position j, sum the odd-zeta defects at j, j+d, j+2d, … to form the coefficient of its sign in the periodic address correction from AR-16. Add a scaled correction to the angular binary code. Connect the resulting point to the cyclic left shift of its word on a second phase-shifted circle. Map coupling changes the correction amplitude. The clock changes both amplitude and relative phase. The third view shifts three bits.

## 3. Graded Forest

The powers 2^j and 3^j from the [graded flow](logic/ZETA_TORUS_GRADED_FLOW_ROUND_26_B_TIER.txt) act on the jth defect in a seven-root branching system. Their cosine and sine drive level-specific turns with the two time coordinates. Coupling changes contraction. Overlap is intentional. The first three candidates offer a paper palette as their second view. The third view of both trees emphasizes their junctions.

## 4. Fredholm Newton

Use the [round 34 determinant identity](logic/ZETA_TWO_CHANNEL_FREDHOLM_RECEIVER_ROUND_34_B_TIER.txt) with n = 2, 3, 4. In the coordinate w = 9+6z, form the monic polynomial proportional to D₄(w)(1−ηwF₄(w)) with F₄(w) = Σ 1/[n(n²−w)]. The poles cancel algebraically before iteration. The clock varies the complex perturbation η. Coupling moves its real center. The image follows Newton iteration on that polynomial.

## 5. Resolvent Echo

Use the [round 31 cyclic resolvent](logic/ODD_ZETA_COMPACT_SPECTRAL_RECEIVER_ROUND_31_B_TIER.txt) for n = 2, 3 and w = 6.5+2.5z. Then 2.5 F₃(w) = (5z−1)/(6(1−z²)). Iterate z ↦ z²+a+2.5 b F₃(w)+cm and update m ↦ (m+z−z₀)/2 from the old state. Coupling controls b. The two time coordinates vary a, b and c. Both field candidates offer endpoint phase and orbit traps as secondary views.

## Numerical checks

[Native logic](logic/qft_zeta.h) evaluates the defects directly in binary64, using a finite sum through 63 and an Euler–Maclaurin tail at 64 through B₈. The periodic correction uses 32 terms. By AR-24 the omitted absolute defect weight is below 4^−32/3. Stroke endpoints use binary64. The rasterizer combines bilinear samples in two integer accumulators and shades in binary32. The Newton and memory maps use the frozen division guard below squared denominator 10^−40. Newton stops at squared displacement below 10^−10 or modulus above 10^8. Memory stops above modulus 10.

Run **check_zeta.cmd** for the scalar identities, CPU and HIP comparison, phase changes and synchronized timing sweep. The output sheet in build/zeta.bmp lists the candidates left to right with time advancing down the rows. Timing includes GPU readback and host copy. Painting and user input are measured separately in the live session. Results are mathematical visualizations, with no Lean verification or inference about unresolved zeta conjectures.
