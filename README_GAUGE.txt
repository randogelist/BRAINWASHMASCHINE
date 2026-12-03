GAUGE ACTION OPTICS -- NATIVE C++ RENDERER ADDITION

The source is the included GAUGE_ACTION_OPTICS_B_TIER.txt. It defines an
explicit scalar action/optics model. The identification of this model with
physical NSE fields or spatial fractal geometry is open. Its finite optical
intensity is a real-analytic trigonometric polynomial; the dimension results
concern the indicated infinite-limit sets, not any single finite bitmap.

CONTROLS
See README_CONTROLS.txt for the current sliders and keyboard actions. The
formulas and extrema in the numbered descriptions below are the canonical
defaults a=2, b=3, alpha=beta=0. Amplitude and phase sliders generalize the
optical modes; the interval-product modes remain the canonical construction.
Tab: catalogue; left-drag: pan; wheel: zoom; P: palette; H: help; R: reset;
S: bitmap; Ctrl+S / Ctrl+O: save/load. In the eight gauge modes the depth N
slider selects the optical generation, support depth or interval depth. Keys
1-4 select default/3/6/9 levels. The raw intensity mode also has a log10(B)
slider; B=10^slider is strictly positive. Right-click inspects ln(intensity)
and optical phase, finite support weight, or retained interval depth. The
other 238 entries retain their earlier controls and behavior.

239 GAUGE NORMALIZED INTENSITY
Psi_N=14^(-N/2) product_(k=0)^(N-1) [1+2 exp(i 2^k x)+3 exp(i 2^k y)].
I_N=|Psi_N|^2. The torus mean is 1 and maximum (18/7)^N. A common scalar
gauge does not alter the normalized weights or I_N.

240 GAUGE RAW INTENSITY
I_raw=B*4^(-N)*I_N. The raw mean is B*4^(-N) and the raw maximum is
B*(9/14)^N. The gauge slider changes B; it does not change I_N.

241 GAUGE COHERENT PHASE
The argument of Psi_N is displayed. At a numerically vanishing factor the
phase is classified as indeterminate, not assigned a physical singularity.

242 GAUGE FREQUENCY SUPPORT
D_N={(a,b):0<=a,b<2^N, (a bitwise-AND b)=0}. Finite support cells are shown
after scaling by 2^(-N) and an affine equilateral display transform. The
limit of the untransformed amplitude supports is the Sierpinski gasket,
dimension log(3)/log(2). A bitmap paints finite cells, not the limit itself.

243 GAUGE INTENSITY SUPPORT
The exact intensity-frequency support is D_N-D_N, not D_N. For R=2^N-1,
this is the integer hexagon max(|a|,|b|,|a+b|)<=R; the renderer displays
nearest finite frequency bins, rescaled by 2^(-N).

244 GAUGE WEIGHTED SPECTRUM
The same finite amplitude-frequency support D_N is colored from its address
mass q=14^(-N)*4^popcount(a)*9^popcount(b). Right-click reports log10(q) for positive mass; the displayed brightness is a monotone finite-depth log-weight score.

245 GAUGE INTERVAL PRODUCT
F is the infinite attractor of S0(x)=x/196, S1(x)=(16x+50)/196,
S2(x)=(81x+115)/196. The picture shows retained inverse-address depth for
finite approximations of F x F. dim_H(F)=1/2 and dim_H(F x F)=1 refer to the
explicitly chosen infinite sets in the included mathematical source.

246 GAUGE POLAR PRODUCT
The same finite address geometry is mapped by radius=1/4+3x/4 and
angle=2*pi*y. The infinite polar image has Hausdorff dimension 1 in the
specified model; finite pixels represent retained address depth.

NUMERICAL PRESENTATION
The optical product is evaluated through log intensity with angles reduced at
each doubling. For both intensity modes, field score=.5+atan(ln(I)/6)/pi
is a fixed monotone tone map; right-click shows ln(I), so the gauge-dependent
raw value is not silently normalized away. Close-to-zero factors are flagged
indeterminate. Floating-point values at finite pixel resolution are not a
rigorous interval certificate. Frequency and IFS modes paint finite cell or
survival-depth rasterizations, not exact infinite sets.

All eight new modes use the existing parallel CPU renderer and progressive
preview. Existing GPU-supported modes and shader cache remain available.
Native Windows compilation, GUI operation and Direct3D execution have not
been verified here; run.cmd performs the native build and checks on target.
