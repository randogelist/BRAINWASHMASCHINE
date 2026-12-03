A_DAGGER / EVANS / C2-PITCHFORK TEN -- ENTRIES 317-326
VERSION=FRAKTALFAKTUR_BROAD_THIRTY_326_A_DAGGER_EVANS_v1_1_0

0. PARAMETER CONVENTION
-----------------------
For all ten maps:

  lambda       := real scan coordinate, 0 <= lambda <= 1/2
  lambda_star  := candidate crossing coordinate, 0 <= lambda_star <= 1/2
  delta        := lambda - lambda_star
  gamma        := complex unfolding parameter
  z            := complex branch-amplitude iterate

The native controls expose:

  gamma.real
  gamma.imag
  lambda scan
  Critical lambda*

In the Julia plane, each pixel is z_0 and gamma is the selected complex
parameter. In the parameter plane, each pixel is gamma and z_0=.37+.19i.
The selected-c circular controls, audio mappings, cache and saved-view system
are inherited from the supplied catalogue runner.

1. CORE NORMAL FORM
-------------------

  P(z;lambda,gamma)=z^3+delta*z+gamma

  N(z)=z-P(z)/P'(z)
      =z-(z^3+delta*z+gamma)/(3*z^2+delta).

The discriminant skeleton is

  Delta(lambda,gamma)=-4*delta^3-27*gamma^2.

2. CATALOGUE REGISTER
---------------------

317 A_DAGGER Evans Cusp Newton
    z' = z-(z^3+delta*z+gamma)/(3*z^2+delta).

318 A_DAGGER C2 Pitchfork
    z' = (1-q)N(z)+q[-N(-z)], q=.55.

319 A_DAGGER Schur Curvature
    E = delta + .72*delta^2/(1+delta^2)
              + .1584*i*delta*(1-delta^2)/(1+delta^2),
    z' = z-(z^3+E*z+gamma)/(3*z^2+E).

320 A_DAGGER Dyadic DSS Phase
    gamma_n = gamma*exp(2*pi*i*.42*(log2(max(|z|,1e-12))+n/4)),
    z' = z-(z^3+delta*z+gamma_n)/(3*z^2+delta).

321 A_DAGGER Evans Memory
    m' = .90*m+.10*z^2,
    E  = delta+.45*m',
    z' = z-(z^3+E*z+gamma)/(3*z^2+E).

322 A_DAGGER Spectral Excision Memory
    m' = .92*m+.08*z^2,
    E  = delta+.65*m',
    projection=.65*m'/(1+|m'|^2),
    with regularized denominator and bounded projection subtraction.

323 A_DAGGER C4 Mode Split
    z' = z-(z^5+delta*z+gamma)/(5*z^4+delta).

324 A_DAGGER Helical Cubic
    P  = z^3+.55*i*z^2+delta*z+gamma,
    z' = z-P/(3*z^2+1.10*i*z+delta).

325 A_DAGGER Twin Cusp Product
    P=(z^3+delta*z+gamma)*(z^3+delta*z-gamma),
    z'=z-P/P'.

326 A_DAGGER Alternating Cusp
    z' = exp(.045*i)*N_(delta,-gamma)(N_(delta,gamma)(z)).

3. RENDERING
------------
The maps use the inherited CPU double-precision evaluator and parallel worker
pool. Existing progressive preview, exact 1x1 refinement, parameter-aware
cache, circular prerender, audio modulation, BMP export and saved-view paths
remain active. No new live Direct3D compute shader was added for these ten
mathematical kernels.

Newton and higher-degree basin colors use angular bins of the numerical limit;
they are not certified root labels. Pole guards, non-finite guards and bounded
iteration limits are numerical safety mechanisms, not mathematical proofs.

4. MATHEMATICAL STATUS
----------------------

  STATUS=STRUCTURALLY_DERIVED_EXPLORATORY_NORMAL_FORMS

Not established by this package:

  E(lambda_star)=0 for an actual NSE Evans/Schur detector;
  a nonzero kernel of the NSE boundary linearization;
  a pitchfork, fold or cusp of actual NSE mild solutions;
  same-datum branching or Leray-Hopf nonuniqueness.
