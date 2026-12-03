#pragma once
/*
WORKFLOW[WF01..WF08] A_DAGGER_FIVE_361 / EXACT_FINITE_MAP_CONTRACTS
STATUS=DOCUMENTATION_ONLY; DECLARATIONS=NONE; PRODUCTION_INCLUDE=NONE
SOURCE=src/a_dagger_five.hpp; src/a_dagger_five_tests.hpp

SCOPE
  Five finite complex-map descendants of the earlier A_DAGGER cubic proposal.
  Algebra below is an exact derivation of the defined maps on their stated
  regular domains. CPU-double evaluation and stopping labels are numerical.
  No Evans zero, NSE kernel, PDE bifurcation, same-datum branching, nonuniqueness,
  global basin theorem or mathematical fractality is established here.
  No Lean compilation, theorem-level axiom audit or A_TIER promotion is claimed.

IDENTITY AND PARAMETERS
  k=1..5: display=356+k; driver=355+k; id="extra_"+driver;
          family=25; generation=338+k; local_mode=k-1.
  lambda in [0,1/2]; lambda_star in [0,1/2]; delta=lambda-lambda_star.
  gamma is complex. lambda is a scan coordinate, not a relaxation factor.
  Dynamic plane: z0=pixel, gamma=selected c.
  Parameter plane: z0=.37+.19i, gamma=pixel.
  Every pixel/frame resets memory w0=0. Only variant 5 uses w.
  Shared defaults: dynamic plane, center=0, vertical span=3.6, lambda=.35,
  lambda_star=.15. gamma=.12+.04i except variant 3 gamma=.10+.03i.
  Iteration defaults: [144,144,160,160,192].
  Fixed constants: beta=kappa=7/20=.35; neither is a new slider.

BASE IDENTITIES
  P(z)=z^3+delta*z+gamma;
  D(z)=P'(z)=3*z^2+delta; P''(z)=6*z.
  N(z)=z-P/D=(2*z^3-gamma)/(3*z^2+delta), where D!=0.
  Disc(P)=-4*delta^3-27*gamma^2.

1 / A_DAGGER Cusp Halley
  H=z-2*P*D/(2*D^2-P*P'')=z-P*D/K,
  K=D^2-3*z*P=6*z^4+3*delta*z^2+delta^2-3*gamma*z.
  Expanded numerator:
    H=(3*z^5-delta*z^3-6*gamma*z^2-delta*gamma)/K.
  Regular domain: K!=0. Roots P=0 are fixed where regular.
  D=0,P!=0,z!=0 can also make H=z; this is NOT root evidence.

2 / A_DAGGER Cusp Chebyshev
  C=z-P/D-P''*P^2/(2*D^3).
  With r=P/D: C=z-r-(3*z/D)*r^2. Regular domain: D!=0.
  Expanded numerator over D^3:
    15*z^7+6*delta*z^5-15*gamma*z^4-delta^2*z^3
    -12*delta*gamma*z^2-3*gamma^2*z-delta^2*gamma.
  Besides P=0, D^2+3*z*P=0 can give nonroot stationary points.

3 / A_DAGGER Discriminant Lift
  U=delta+z^2;
  F=-4*U^3-27*gamma^2=Disc(x^3+U*x+gamma);
  F'=-24*z*U^2.
  L=z-F/F'=z-(4*U^3+27*gamma^2)/(24*z*U^2).
  Equivalent numerator: [4*U^2*(5*z^2-delta)-27*gamma^2]/[24*z*U^2].
  Regular domain: z*U!=0. Root equation: U^3=-27*gamma^2/4.
  This is Newton iteration in z for a discriminant polynomial, not an Evans
  detector or a proof that the original PDE has a multiple solution.

4 / A_DAGGER Reciprocal Cusp
  beta=7/20; J=z+beta/z; J'=1-beta/z^2; z!=0.
  F=P(J); F'=(3*J^2+delta)*(1-beta/z^2).
  R=z-F/F'. Regular domain: z!=0 and F'!=0.
  Denominator-cleared identity, valid ONLY at z!=0:
    B=(z^2+beta)^3+delta*(z^2+beta)*z^2+gamma*z^3;
    F=B/z^3; F'=(z*B'-3*B)/z^4;
    R=z-z*B/(z*B'-3*B).
  Expanded derivative numerator:
    z*B'-3*B=3*z^6+(3*beta+delta)*z^4
              -(3*beta^2+delta*beta)*z^2-3*beta^3.
  R is NOT Newton(B). The rationally cancelled expression must not add z=0
  to the domain: B(0)=beta^3!=0, while P(J) is undefined there.
  If P(r)=0, its preimages satisfy z^2-r*z+beta=0 and have product beta.
  J(beta/z)=J(z), hence F(beta/z)=F(z). This does not assert the same
  reciprocal equivariance for the Newton iteration R itself.
  There is no square-root branch selection in the implemented step.

5 / A_DAGGER Inertial Cusp
  kappa=7/20; (z,w)'=(N(z)+kappa*(z-w),z); w0=0.
  Update both coordinates from the old state. Regular domain: D(z)!=0.
  Equilibria are (r,r) with P(r)=0; P(z)=0 alone does not stop momentum.
  At a simple root, N'(r)=0 and the two-state derivative is
    [[kappa,-kappa],[1,0]].
  Its characteristic polynomial is rho^2-kappa*rho+kappa;
  rho=(7 +/- i*sqrt(511))/40, |rho|=sqrt(7/20)<1.
  This local derivative calculation does not supply a global basin certificate.

INDEPENDENT EXACT FIXTURES (one accepted step; memory initially zero)
  At z=1,delta=0,gamma=1:
    [H,C,L,R,I]=[-1,-1/9,-7/24,748/28431,41/60].
    I second step (z=41/60,w=1)=-2233879/6051600.
  At z=1/2,delta=1/4,gamma=1/2:
    [H,C,L,R,I]=[13/2,-35/32,-23/12,1721/914,-3/40].
  Nonroot stationary points:
    H(1/4;delta=-3/16,gamma=1)=1/4; P=31/32.
    C(1;delta=0,gamma=-4)=1; P=-3.
  Momentum fixture:
    I(z=-1,w=0;delta=0,gamma=1) gives z'=-27/20,w'=-1.
  Degenerate slices, z!=0 and delta=gamma=0:
    H=z/2; C=5*z/9; L=5*z/6; N=2*z/3.

INVARIANCES
  Simultaneous admissible shifts of lambda and lambda_star preserve delta.
  All maps commute with complex conjugation when gamma is conjugated too;
  variant 5 also conjugates w.
  All maps obey sign conjugacy (z,gamma)->(-z,-gamma), with w->-w for I.
  L additionally is unchanged by gamma->-gamma and is odd in z at fixed gamma.

NUMERICAL CONTRACT
  Budget clamp=1..4096; finite bailout clamp=2..1000.
  Nonfinite inputs/intermediates => cutoff. Finite |z|>bailout => escaped,
  including an accepted final-budget endpoint. Finite near-zero divisors => pole.
  Divisor guard=1e-12, applied to 2*D^2-P*P'' for H, to D for C/I,
  to F' for L/R, and additionally to z for R. These are numerical exclusions.
  Exact residual zero is accepted before divisor testing except R's puncture.
  For I this defines the zero Newton correction at the root while momentum
  remains active. Other singular points are not analytically regularized.
  Convergence requires residual <=1e-10*scale, small unrelaxed Newton root
  correction, small actual correction, and (for I) |z-w|<=step_tolerance.
  scale=1+|gamma|, except L uses 1+|27*gamma^2|;
  step_tolerance=1e-9*(1+|z|). Exact residual zero bypasses the root-ratio test.
  Phase bins=16; basin labels and residual flags are finite numerical outcomes.

CONTROLS, CACHE AND BACKEND
  gamma.real/gamma.imag, lambda scan and Critical lambda* retain their meanings.
  A frame depends on candidate, gamma, lambda, lambda_star, initial state,
  camera, iteration/sampling/bailout policy and all baked painting controls.
  Memory is internal to an orbit; audio/circle frame sampling resets it.
  CPU double evaluates all five maps. Existing CPU workers compute prerender
  frames; GPU frame residency/presentation is distinct from live GPU compute.
  No new live GPU shader or CPU/GPU numerical-parity admission is supplied.
*/
