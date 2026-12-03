FRAKTALFAKTUR QFT SUBCRITICAL TEN / v0.3.34
==========================================
CATALOGUE=487..496
FAMILY=26
GENERATIONS=46..55
MATHEMATICAL_STATUS=! B_TIER (explicit finite-map inequalities only)
NATIVE_WINDOWS_BUILD=NOT_EXECUTED_HERE

SCOPE
-----
Ten different, time-evolvable finite-map subcriticality *systems of diagnostics*.
All read the already validated QFT rational kick. They do not replace the
original phase map, projective memory model, time convention, or QFT audio.
The word "subcritical" refers exclusively to the indicated finite-map
threshold, never to universal Navier-Stokes / QFT / GR regularity.

DYNAMICS AND DERIVATIVE
-----------------------
z_(j+1) = F_eta(z_j,m_(j+1)) using the existing QFT kick.
Adaptive: m_(j+1)=z_j-anchor.
Echo:     m_(j+1)=rho*m_j+(1-rho)*(z_j-anchor).
The accepted step includes the same shaped kick, q, parameters, source and
conjugate operators, domain initialization and fractional time boundary.
For the planar derivative at fixed incoming memory,

    T_j(v)=p_j*v+s_j*conjugate(v).
    L_j=|p_j|+|s_j|, ell_j=abs(|p_j|-|s_j|).
    det(J_j)=|p_j|^2-|s_j|^2.

The equality L_j=sigma_max(J_j) follows from varying the argument of v;
ell_j is the minimum singular value. L_j<1 is an instantaneous local norm
contraction test. It does NOT establish global contractivity on a domain.

TEN SYSTEMS
-----------
487 LOCAL CONTRACTION
  margin(L_j)=(1-L_j)/(1+L_j); mean over computed steps; complex phase of
  normalized spin-2 coefficient reports directional shear.
488 UNIFORM GAIN ENVELOPE
  M_n=max_{j<=n} L_j; report margin(M_n). M_n<1 proves all sampled
  planar steps are contractive, not any unsampled neighborhood.
489 FINITE LYAPUNOV BUDGET
  B_n=sum_j log(L_j), with log(0)=-infinity.
  ||T_n ... T_1|| <= prod_j L_j=exp(B_n). Show tanh(-B_k/k).
  Echo: this is an upper bound for a 2D frozen-memory cocycle, NOT the
  entire coupled 4D echo tangent.
490 TWO-STEP TANGENT COCYCLE
  T_j o T_(j-1) has p'=p_j*p_(j-1)+s_j*conj(s_(j-1)),
                        s'=p_j*s_(j-1)+s_j*conj(p_(j-1)).
  margin(sigma_max(composition)) is exact for the composed PLANAR maps.
491 AREA COMPRESSION
  det J_j=|p_j|^2-|s_j|^2, report margin(abs(det J_j)) and handedness.
  abs(det J_j)<1 reduces area locally; it need not contract every direction.
492 STABLE SINGULAR DIRECTION
  ell_j=abs(|p_j|-|s_j|) and C_j=2 conj(p_j)s_j/(|p_j|^2+|s_j|^2).
  ell_j<1 provides at least one contracting tangent direction.
493 ECHO COUPLED SMALL GAIN
  In Echo, perturbations (dz,dm) have block form
    |dz'| <= L|dz|+B|dm|,
    |dm'| <= (1-rho)|dz|+rho|dm|,
  with B=|d(z')/d(m)|+|d(z')/d(conj m)| evaluated analytically.
  For ||(dz,dm)||_w=max(|dz|,w|dm|), w=1/2,
    L_w=max(L+B/w, rho+w(1-rho)).
  L_w<1 is sufficient for local weighted contraction of the FULL Echo state.
  Adaptive: the independent memory coordinate does not exist, so L_w=L.
494 RESOLVENT SUSCEPTIBILITY
  Only when L<1, the Neumann series (I-J)^-1 exists and
    ||(I-J)^-1|| <= 1/(1-L).
  Exact local norm from sigma_min(I-J)=abs(|1-p|-|s|); never extrapolated
  across noncontracting steps. No samples => UNCOMPUTED.
495 ORBIT INCREMENT ENERGY DECAY
  E_j=|z_(j+1)-z_j|^2; E_j/E_(j-1)<1 tests decay of ACTUAL
  increments. This is an orbit-motion diagnostic, not a norm bound for J.
496 PROJECTIVE DRIFT GATE
  psi_j=(p_j,s_j)/sqrt(|p_j|^2+|s_j|^2) when nonzero.
  d_FS^2=1-|<psi_(j-1)|psi_j>|^2
        =abs(p_(j-1)*s_j-s_(j-1)*p_j)^2/(N_(j-1)*N_j).
  Subcritical projective gate is d_FS^2<1/4 (explicit visualization
  threshold only, not a physical quantum critical value).

DEFINEDNESS, PERFORMANCE, TIME
------------------------------
Each field is recomputed at the requested represented time t, not integrated
from prior displayed frames. Existing QFT plan 0<=t<=120 uses k full kicks
plus one fractional final kick and the same deterministic Echo rho.
Only accepted in-domain, finite steps count. Early escape yields at most a
PARTIAL PREFIX observation; full-horizon certificate remains false.
Undefined denominators, zero required tangent states or overlaps, and missing
prior steps produce UNCOMPUTED; there is no fake-zero completion.
The new fields use the existing CPU-binary64 parallel pixel renderer.
The validated GPU path for existing identities is unchanged.
Existing Sound FX, volume controls, GPU/CPU profiles, Play, Prerender, view
camera, exports, and cache scheduling are reused without modifications.

PERSISTENCE
-----------
NEW_VIEW=FRAKTALFAKTUR_VIEW 28
MATH_REVISION=9; SCHEMA_REVISION=6
READABLE_OLD_QFT_VIEWS=19..27
An old view remains a frozen snapshot of its old family/generation. A forged
version-27 file referring to a new generation >45 is refused.

INTEGRATION VALIDATION
----------------------
PORTABLE_CPP_QFT_SUBCRITICAL_TEN_TEST=PASS 167 checks
PORTABLE_CPP_QFT_MAIN_TEST=PASS 474 checks
PORTABLE_CPP_QFT_TIME_TEST=PASS 106 checks
PORTABLE_CPP_QFT_PRERENDER_TEST=PASS 73 checks
PORTABLE_CPP_EXISTING_QFT_REGRESSION=PASS
CATALOGUE_WORKFLOW_CHECK=PASS ACTUAL=496
VISUAL_HASH_UNIQUENESS=10/10
TIME_CHANGE_HASH_COMPARISON=10/10
NATIVE_WINDOWS_COMPILER_AND_SPEAKER_AUDIT=NOT_EXECUTED_HERE
