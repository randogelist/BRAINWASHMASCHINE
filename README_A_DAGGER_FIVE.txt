A_DAGGER_FIVE_361 / ENTRIES 357--361
STATUS=FINITE_NORMAL_FORM_CONSTRUCTIONS

PARAMETERS
  lambda,lambda_star in [0,1/2]; delta=lambda-lambda_star; gamma complex.
  P=z^3+delta*z+gamma; D=3*z^2+delta; N=z-P/D.
  Dynamic plane: z0=pixel, gamma=selected c.
  Parameter plane: z0=.37+.19i, gamma=pixel.
  lambda is a scan coordinate, not a relaxation parameter.

357 / A_DAGGER Cusp Halley
  z'=z-2*P*D/(2*D^2-6*z*P).

358 / A_DAGGER Cusp Chebyshev
  r=P/D; z'=z-r-(3*z/D)*r^2.

359 / A_DAGGER Discriminant Lift
  U=delta+z^2; F=-4*U^3-27*gamma^2; F'=-24*z*U^2;
  z'=z-F/F'.

360 / A_DAGGER Reciprocal Cusp
  J=z+.35/z; F=P(J); F'=(3*J^2+delta)*(1-.35/z^2);
  z'=z-F/F'; z=0 excluded.
  Clearing denominators must not replace this map by Newton iteration of P(J)*z^3.

361 / A_DAGGER Inertial Cusp
  (z,w)'=(N(z)+.35*(z-w),z); w0=0 per pixel/frame.
  A root at z with nonzero momentum is not a stationary two-state solution.

DEFAULTS
  Dynamic plane; center=0; span=3.6; lambda=.35; lambda_star=.15.
  gamma=.12+.04i except entry359: .10+.03i.
  Iteration defaults=[144,144,160,160,192].

NUMERICAL STATUS
  CPU-double kernels; existing parallel workers and circular/audio sampling.
  GPU frame storage/playback does not imply live GPU evaluation of these maps.
  Poles, nonfinite cutoffs, finite bailout and budget exhaustion remain distinct.
  Convergence requires root residual and correction checks; entry361 additionally
  requires memory return. Halley/Chebyshev nonroot stationary points are not roots.
  Exact roots precede divisor checks, except entry360's excluded z=0 puncture.
  Angular basin colors do not certify individual roots or global basins.

DERIVATION_AND_REVIEW=workflow/a_dagger_five_contracts.hpp
MATHEMATICAL_TESTS=src/a_dagger_five_tests.hpp
NO_NSE_ENDPOINT_CERTIFICATE; NO_FRACTALITY_PROOF; NO_LEAN_PROMOTION.
