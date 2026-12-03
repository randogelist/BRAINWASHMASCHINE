FRAKTALFAKTUR -- TEN CROSSED-SHEAR PORTRAITS

New catalogue entries 267-276 extend the previous 266-entry renderer. They
use parallel CPU map evaluation and may use the existing GPU-resident cache
for circularly prerendered frames. The older experimental GPU-compute preview
remains limited to its previously supported candidates. Windows GUI, GPU
cache and native build remain to be checked on the target machine.

All coordinates are modulo 1. Define K=16 and
 D_k(u)=sum_{j=1}^16 exp(-j)*(1-exp(-k*j*j))*cos(2*pi*j*u)/j^2.
For a periodic f let H_f(x,y)=(x+f(y),y), V_f(x,y)=(x,y+f(x)).
Gamma and delta are independent kick sliders. The third slider is the
candidate-specific time, phase, drift, or phase-speed listed below.

267 Cross Odd-Even: H_(gamma D_odd), then V_(delta D_even).
    D_odd/even(u)=[D_k(u) minus/plus D_k(u+1/2)]/2. Extra: kappa.
268 Cross Viscous Band: H_(gamma D_k), then V_(delta*(D_(k+1)-D_k)).
    Extra: kappa; the second heat time is constrained to kappa+1.
269 Cross Shear Gradient: H_(gamma D_k), then V_(delta D'_k/(2*pi)).
    Extra: kappa.
270 Cross Double Harmonic: H_(gamma D_0.5), then V_(delta D_1(2*x+phi)).
    Extra: phase phi, measured in cycles.
271 Cross Drift: x'=x+Omega+gamma D_0.5(y), y'=y+delta D_0.5(x').
    Extra: drift Omega.
272 Cross Commutator: H_(gamma D_k) o V_(delta D_k) o
    H_(-gamma D_k) o V_(-delta D_k), where the rightmost map acts first.
    Extra: kappa.
273 Cross Diagonal Currents: (X,Y)=(x,y)+gamma*(1,-1)*D_k(x+y);
    (x',y')=(X,Y)-delta*(1,1)*D_(k+0.5)(X-Y). Extra: kappa.
274 Cross Cat Shear: V_(delta D_(k+0.5)) o A o H_(gamma D_k),
    A=[[2,1],[1,1]]. Extra: kappa.
275 Cross Six-Step Resonance: V_(delta D_(k+0.5)) o A6 o H_(gamma D_k),
    A6=[[1,1],[-1,0]], A6^6=I. Extra: kappa.
276 Cross Phase Driven: x'=x+gamma D_0.5(y+theta),
    y'=y+delta D_1(x'-theta), theta'=theta+omega mod 1. theta starts at 0;
    extra: omega. The renderer iterates individual driven steps, not an
    automatically grouped q-step return map. Tangents hold initial theta fixed.

All maps have determinant-one 2D step Jacobians. The colors represent a
bounded optical mapping of finite-time directional tangent growth from initial
vector (1,0), with normalisation each step to limit overflow. This is not in
general the largest singular-value FTLE and does not prove chaos or fractality.
Some candidates use separate optical scaling to improve contrast, without
changing the map. Fourier coefficients are prepared once per scene. The
finite 16-mode approximation is used directly; it is not an infinite sum.

Open Audio with U, choose the Circle page and MODE: SLIDER CIRCLE to animate
two compatible continuous controls. The three mathematical sliders are gamma,
the listed extra parameter, and delta; choose a pair via the existing slider
selection controls. Selected-complex-c circles do not apply to these maps.
With the circle running, PREREND builds a bounded cache. For settings and the
12-GB GPU cache planning limit, see README_GPU_PRERENDER.txt.

The maps are exploratory synthetic transport systems inspired by periodic
shear data. They are not claims of physical NSE trajectories, NSE proofs,
or proven fractal structure. See VALIDATION_CROSS_TEN.txt for test scope.
