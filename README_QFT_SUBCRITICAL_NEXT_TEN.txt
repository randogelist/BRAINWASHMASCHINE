FRAKTALFAKTUR QFT SUBCRITICAL-II / v0.3.36
================================================
CATALOGUE=497..506
FAMILY=26; GENERATIONS=56..65
MATHEMATICAL_SCOPE=finite accepted-step inequalities, not PDE or quantum-gravity closure

497 SCHUR SPECTRAL DISK
  Frozen planar real J: trace=2*Re(p),det=|p|^2-|s|^2.
  Eigenvalue radius r(J)<1 is a frozen linearization Schur condition;
  it does not certify arbitrary nonautonomous products.
498 QUADRATIC LYAPUNOV P2
  P2=I+J^TJ+(J^2)^T J^2 is positive definite.
  P2-J^T P2 J=I-(J^3)^T J^3, so ||J^3||_2<1 is sufficient
  for a strict frozen quadratic Lyapunov decrement.
499 OPTIMIZED ECHO PERRON BOUND
  M=[[L,B],[1-rho,rho]] for a full Echo derivative upper bound.
  spectral radius(M)<1 gives an adapted weighted max-norm contraction
  (with irreducibility qualifications) of the same sampled 4D step.
  Adaptive has no independent memory state and reduces to L.
500 TWO-STEP ECHO MAJORANT
  Bound ||D(X_{j+1}) D(X_j)|| by M_{j+1} M_j; Perron root <1
  is a weighted two-step sufficient condition, not a single uniform
  common-metric bound when the weights depend on time.
501 BELTRAMI DISTORTION
  For p!=0, mu=s/p. Gate K=(|p|+|s|)/(|p|-|s|)<3,
  equivalently 3|s|/(|p|+|s|)<1; requires orientation preservation.
502 HALF-RELAXED GATE
  Alternative map G(z)=(z+F(z))/2 has derivative
  ((1+p)/2)v+(s/2)conj(v); gain <1 is for G, not the native F.
503 TWO-AXIS FINITE SECANTS
  Independently perturb the current planar state by +/-h and +/-ih,
  recompute full native kick and Echo update with incoming memory fixed;
  sampled two-axis secant gain <1 is not a global Lipschitz certificate.
504 RADIAL ORBIT DECAY
  |z_next-anchor|/|z_current-anchor|<1 is a sampled radial gate,
  distinct from derivative contraction or increment-energy decay.
505 MEMORY ALIGNMENT
  |m_next-(z_next-anchor)|/(1+|m_next|+|z_next-anchor|)<0.12.
  The 0.12 threshold is explicitly a visualization parameter.
506 HALF-STEP CONSISTENCY
  Compare one full kick eta,rho with two half kicks eta/2,sqrt(rho)
  including memory. A normalized finite-step defect <0.02 is an
  explicitly chosen numerical accuracy gate, not a semigroup theorem.

All evaluations start from the same raw camera seed and use native
phaseDomainSeed, identical shaped kick/parameters, exact represented
fractional time, binary64 CPU parallelism, fixed input and cache identity.
Early escapes give partial-prefix diagnostics, never full certificates.
Uncomputed singularities or insufficient steps remain UNCOMPUTED.
No change to prior renderers, audio, QFT map, GPU admission, controls,
pre-render/play, or source-key build workflow.
VIEW=29 / MATH_REVISION=10 / SCHEMA_REVISION=6
OLD_QFT_VIEWS=19..28 readable with version-specific generation guards.
NATIVE_WINDOWS_BUILD=external run.cmd
