#pragma once
/*
WORKFLOW[WF01..WF08] CLOWNFIESTA_356 / FINITE_MAP_CONTRACTS / CF01..CF30
STATUS=DOCUMENTATION_ONLY; DECLARATIONS=NONE; PRODUCTION_INCLUDE=NONE
SOURCE=src/clown_a.hpp;src/clown_b.hpp;src/clown_c.hpp;src/clown_thirty.hpp

IDENTITY
  k in {1,...,30}:
    display=326+k; driver=325+k; id="extra_"+driver;
    family=25; generation=308+k; local_mode=k-1.
  Catalogue=356; legacy prefix=326; extra drivers=18..355.
  workflow/legacy_catalogue.tsv is immutable: legacy IDs/order/titles/family/
  generation are pinned. The release gate also pins the new30 IDs/order/family/
  generation. New30 titles are validated but not pinned by the legacy TSV.

SCOPE
  These are explicitly proposed finite complex iterations motivated by source
  identities. Neither their definition nor a rendered portrait is a proof of
  fractality, an NSE solution, an NSE counterexample, or an analytic PDE premise.
  Exact expressions below specify the maps. Implementations use finite CPU-double
  arithmetic, guarded transcendental evaluation and finite stopping diagnostics.
  N_c[f](z)=z-s*(f(z)-c)/f'(z) denotes relaxed Newton, with s the active strength.
  A converged flag is a numerical coloring/classification result, not a theorem.

COMMON PARAMETER/PLANE CONTRACT
  z,c complex; s,h,r,t,alpha,tau,d,kappa,lambda real; m integer.
  Integrated strength domain=[-2,2] unless overridden below. An unused control
  does not enter the map. Active auxiliaries have the exact domains listed below.
  Dynamic plane: z0=pixel; c=selected complex parameter.
  Parameter plane: z0=.37+.19i; c=pixel.
  Exception CF13: dynamic-only; z0=pixel; c unused.
  All current defaults select the dynamic plane. Camera, selected-c, iteration
  defaults and preset spans remain the values in each group's specs array.
  Each pixel/evaluation resets all memory, previous-state trackers and parity.
  A new prerender frame also starts fresh; no hidden state crosses frames.
  sqrt=principal std::sqrt, including signed-imaginary branch-side conventions.
  No continuous branch lifting or lifted logarithm is present in these30 maps.

CF01 / Heat-Gram Poles
  z'=c+s*(5*z^2+1)/(2*z^2*(1+z^2)).
  strength=s; default=.3; auxiliary=unused.
  Nonzero-strength poles: z=0,+i,-i. At s=0 use z'=c before division.

CF02 / Heat-Slab Entire
  z'=c+s*H_t(z); H_t(z)=(1-exp(-t*z))/z; H_t(0)=t.
  strength=s; default=-1.8; auxiliary=t in [.05,2], default=1.
  H_t is entire. For |t*z|<.5 use the implemented18-term removable-point series.
  At s=0 use z'=c; real(-t*z)>700 is a numerical cutoff.

CF03 / Ordered Barrier
  z'=c+z+h*z/(1-z).
  strength=h; default=.5; auxiliary=unused.
  At h=0 use z'=c+z; otherwise z=1 is a pole.

CF04 / Heat-Order Defect
  z'=c+s*d/((1-z-d)*(1-z)).
  strength=s; default=1.61; auxiliary=d in [-1,1], default=.375.
  At s=0 or d=0 use z'=c. Otherwise poles occur at z=1 and z=1-d.

CF05 / Slab-Margin Newton
  p_j(z)=(z-d_j)*(1-z)-h_j*z; z'=N_c[p_1*p_2](z).
  Fixed: d1=1/12; h1=1/4; h2=1/3.
  strength=s; default=1; auxiliary=d2 in [-.5,.5], default=1/6.
  Residual f=p1*p2-c; derivative df=p1'*p2+p1*p2'.
  Residual convergence precedes the derivative-pole test; see GROUP_A_STOP.

CF06 / Defect Exponential
  z'=c+s*z^2*exp(t*z^2).
  strength=s; default=.65; auxiliary=t in [.05,2], default=.45.
  At s=0 use z'=c. real(t*z^2)>700 is a numerical cutoff.

CF07 / Implicit Barrier Sheet
  v=z+c; a=1+v-h; z'=(a-sqrt(a^2-4*v))/2.
  strength=h in [.05,.95], default=.25; auxiliary=unused.
  Stable rationalization 2*v/(a+sqrt(a^2-4*v)) is used only for the same
  minus/principal sheet where it avoids cancellation. Discriminant0 is finite.

CF08 / Young Optimum Sheet
  z'=c+s*(sqrt(z^2+4*z)-z)/2.
  strength=s; default=-2; auxiliary=unused.
  Same-sheet rationalization uses 2*z/(sqrt(z^2+4*z)+z) where appropriate.
  At z=0 the sheet value is0; at s=0 use z'=c. Discriminant0 is not a pole.

CF09 / Rational Amplification
  z'=c+s*(m/(m-z))^m.
  strength=s; default=.7; auxiliary=m in {3,...,8}, default=4.
  Native controls quantize; saved views reject fractional m. Direct group prepare
  range-checks [3,8], then lround once per preparation. Integer power is exact in
  its exponent, with floating arithmetic. At s=0 use z'=c; otherwise z=m is a pole.

CF10 / Cubic Comparison Sheet
  z'=c+s*z/sqrt(1-tau*z^2).
  strength=s; default=.9; auxiliary=tau in [.05,2], default=.4.
  Principal square root. At s=0 use z'=c; a vanishing denominator is a pole.

CF11 / Phi Exponential Clock
  Phi(z)=(exp(z)-1-z)/z^2; Phi(0)=1/2; Phi'(0)=1/6.
  z'=c+s*Phi(z).
  strength=s; default=1.5; auxiliary=unused.
  Phi and its derivative use a joint series for |z|<.5; no finite differences.
  At s=0 use z'=c; real(z)>700 is a guarded exponential cutoff.

CF12 / Phi Newton
  z'=N_c[Phi](z), with the entire Phi from CF11.
  strength=s; default=1; auxiliary=unused.
  Derivative singularities and residual convergence follow GROUP_B_STOP.

CF13 / Planar Cubic Newton
  E=2; G=1; q(z)=alpha*z^3-2*alpha*z^2+(2*alpha+1)*z-1.
  z'=N_0[q](z).
  strength=s; default=1; auxiliary=alpha in [.05,4], default=1.
  c unused; dynamic-plane only; z0=pixel irrespective of a passed plane flag.

CF14 / Transcendental Budget Newton
  E=2; G=1; Q(z)=2-2*z+z^2; q as in CF13.
  z'=z-s*(Q(z)-c*exp(-alpha*z^2))/(2*q(z)).
  Equivalently N_c[exp(alpha*z^2)*Q(z)] after exact exponential cancellation.
  strength=s; default=1; auxiliary=alpha in [.05,4], default=1.
  real(-alpha*z^2)>700 is a numerical cutoff; no alternate pole regularization.

CF15 / Gram Eigen Sheet
  T(z)=1+t+z^4; z'=c+(T(z)+sqrt(T(z)^2-4*t))/2.
  strength=unused; auxiliary=t in [.05,4], default=.6.
  Principal square root; no relaxation multiplier and no auxiliary sheet memory.

CF16 / Two-State Secant Kick
  (z',w')=(c+z-s*(z^2+1)/(z+w),z).
  strength=s; default=1; auxiliary=t in [-2,2], default=.3.
  Reset w0=t+.1i per pixel; both coordinates update from the same old state.
  At s=0 use (z',w')=(c+z,z). Otherwise z+w is the guarded divisor.

CF17 / Closest-Plane Switching
  b=(0,1,.5+i*sqrt(3)/2); omega=exp(2*pi*i/3).
  l=min argmin_j |z-b_j|^2, j in {0,1,2}.
  z'=c+b_l+omega^l*(z-b_l)^2.
  strength=unused; auxiliary=unused. Strict '<' comparisons retain the smallest
  anchor index on ties. The selector is Euclidean, not holomorphic.

CF18 / Mixed Projected Cubic
  z'=c+s*(-3*z^3/sqrt(5)+i*(z^2+2*c*z)).
  strength=s; default=.7; auxiliary=unused.
  The c-dependent quadratic contribution belongs to the supplied map.

CF19 / Caloric Gram Newton
  A(z)=30+40*z+45*z^2+24*z^3+10*z^4; z'=N_c[A](z).
  strength=s; default=1; auxiliary=unused.
  Polynomial/derivative coefficients are exact; GROUP_B_STOP applies.

CF20 / Schur Rational
  z'=c+s*(((z-1)*(z-2))/((z+1)*(z+2)))^2.
  strength=s; default=.8; auxiliary=unused.
  At s=0 use z'=c; otherwise z=-1,-2 are poles.

CF21 / C Gram Gradient
  H_ij=delta_ij/(4*pi)-1/(8*pi^3*(i*j)^(1/4)*(i+j)), i,j in {1,2,3}.
  z'=c+z-2*s*(0,1,2*conj(z))*H*(1,z,z^2)^T.
  strength=s; default=1.2; auxiliary=unused. Conjugation is retained exactly;
  this is a nonholomorphic map. H is prepared once per scene. At s=0 use c+z.

CF22 / C Theta Log Jet
  P(z)=1+6*z+12*z^2+8*z^3+6*z^4+24*z^5; z'=c+s*z*P'(z)/P(z).
  strength=s; default=-.04; auxiliary=unused.
  This is a rational logarithmic derivative, with no logarithm branch or lift.
  At s=0 use z'=c. Division classification follows GROUP_C_STOP.

CF23 / C Hyperbolic Reciprocal
  z'=c+s/(2*cosh(z)).
  strength=s; default=1.4; auxiliary=unused.
  At s=0 use z'=c. |real(z)|>700 is a numerical cosh cutoff.

CF24 / C Projective Squared
  z'=c+(z^2+r)/(r*z^2+1).
  strength=r in [-.95,.95]; auxiliary=unused.
  Source ratio r=(d1-d2)/(d1+d2), d_j=sqrt(sqrt(j)-5/(4*pi)), j=1,2.
  Stored default r=-.13013411773679970; the slider varies this real parameter.

CF25 / C Moving Projector Cayley
  w=z^2+c; R=|z|^2; Q=1+R; D=Q^2+h^2*R;
  a=(Q^2-h^2*R)/D; b=2*h*Q/D;
  z'=(b*z+a*w)/(a-b*conj(z)*w).
  strength=h; default=.35; auxiliary=unused.
  Common normalization D cancels algebraically in the ratio. Preserve conjugation.
  At h=0 use z'=w. Nonfinite/nonpositive D is a numerical cutoff.

CF26 / C Cotangent Feedback
  p'=p/(1+h*(2*z-1)); z'=z+h*(z^2-z+c+kappa*p').
  strength=h; default=.4; auxiliary=kappa in [-2,2], default=.4.
  Reset p0=.3+.1i; z uses the new momentum p'. At h=0 both states stay unchanged.

CF27 / C Damped Shear Kick
  dt=1/4; rho=exp(-lambda*dt); alpha=(1-rho)/lambda;
  q'=q+alpha*v; v'=rho*v+s*sin(q')+c.
  strength=s; default=.8; auxiliary=lambda in [.05,3], default=.6.
  q0 follows the common z0 rule; reset v0=0. Prepare alpha with -expm1(-lambda/4)/lambda.
  The kick uses new q'; |imag(q')|>700 with nonzero s is a numerical sine cutoff.

CF28 / C Leray Null Cone
  z'=((z^2+c)*(z^2+z^4)-t*z-z^3)/(1+z^2+z^4).
  Equivalently (z^2+c)-(z^2+c+t*z+z^3)/(1+z^2+z^4).
  strength=unused; auxiliary=t in [-2,2], default=1.
  Complex bilinear powers remain powers; replacing them by norms changes the map.

CF29 / C Piola Quartic Heat
  z'=c+z*exp(-h*(1+z^2+t^2*z^4)).
  strength=h in [.01,1], default=.2; auxiliary=t in [.05,2], default=.7.
  The complex bilinear quartic is retained. Exponent real part>700 is a cutoff.

CF30 / C Reciprocal Stretch Sheets
  z_(n+1)=c+s*(1+z_n^2/2+(-1)^n*sqrt(z_n^4+4*z_n^2)/2).
  strength=s; default=1.4; auxiliary=unused.
  Reset n=0: plus sheet first, then alternate. Evaluate principal sqrt each step;
  no continued sheet tracking. Finite return classification requires period2.
  At s=0 use z'=c before evaluating the discriminant.

GROUP_A_STOP / CF01..10
  Pole threshold |denominator|<1e-12 after explicit removable/zero-strength cases.
  CF05: |f|<1e-10*(1+|c|) and [f=0 or (|df|>1e-12 and
  |f/df|<1e-6*(1+|z|))] is the numerical residual convergence test.
  At s=0 a CF05 nonroot remains stationary without becoming residual-converged.
  Other A maps: fixed/period2 near-return test starts at n>=4, tolerance
  1e-10*(1+|next|). This is finite coloring, not a periodic-orbit certificate.

GROUP_B_STOP / CF11..20
  Pole threshold |denominator|<1e-12; invalid/nonfinite intermediates => cutoff.
  Newton modes12,13,14,19: |residual|<=1e-10*scale and [residual=0 or
  (|derivative|>=1e-12 and |residual/derivative|<=1e-7*(1+|z|))].
  scale:12/19=1+|c|;13=1;14=1+|Q|+|c*exp(-alpha*z^2)|.
  Relaxation s=0 alone is never Newton convergence evidence.
  Other B maps: one-step near-return tolerance1e-9*(1+|z|).
  CF16 requires both z and w to return; memory is never shared between pixels.

GROUP_C_STOP / CF21..30
  |denominator|<1e-12 with |numerator|>=1e-12 => pole;
  both magnitudes<1e-12 => cutoff; nonfinite intermediates => cutoff.
  Near-return tests begin at n>=7, tolerances1e-9*(1+|next|) and, where applicable,
  1e-9*(1+|nextMemory|). CF26/27 require complete companion-state return.
  CF30 tests period2 only. No return test proves attraction or root existence.

COMMON_EXECUTION
  Iterations clamp to [1,4096]; finite bailout clamps to [2,1000].
  Escape checks include accepted final-budget steps; CF26/27 also bound memory.
  Nonfinite values, exponential/trigonometric guards and singular guards remain
  distinct from finite escape. Preserve exact evaluation/stop ordering in sources.
  Phase coloring uses12 numerical bins; no basin or fractality theorem follows.
  Preparation computes scene constants once; per-pixel state remains concrete.

CONTROLS / AUDIO / CIRCLES
  Shared domains/labels: src/clown_thirty.hpp and native broad-family adapters.
  Inactive controls remain disabled. CF09 m is integer; continuous circle routing
  excludes integer targets. Other continuous axes retain the existing circular
  admissibility, path validation, pair rollback and re-anchoring rules.
  Audio controls/circular timing run on CPU. Explicit prerender slots are still
  materialized when their canonical parameter equals the base value.

BACKENDS / PRERENDER
  New30 evaluator computation=CPU double. No new live GPU compute shader is admitted.
  Existing parallel CPU trajectory prerender and GPU-resident frame presentation
  remain available through broad-family dispatch, subject to existing capabilities.
  GPU residency/playback is distinct from GPU fractal computation.
  Preserve upload limits, cancellation, precision gates and actual memory budget;
  the configurable12GB ceiling does not guarantee a12GB allocation.
  Changing trajectory axes/domain/parameters invalidates the relevant frame cache;
  changing audio playback speed can reuse an unchanged precomputed path.

VALIDATION
  Mathematical fixtures: src/clown_a_tests.hpp;src/clown_b_tests.hpp;src/clown_c_tests.hpp.
  Control fixtures: src/clown_controls_tests.hpp; all4 registered downstream in
  src/frk_extra_tests.hpp. Existing21 suites remain, producing25 downstream suites.
  Current executed evidence=workflow/validation.log. Source inclusion or portable
  compilation is not native Windows/GPU runtime validation or an NSE theorem audit.
*/
