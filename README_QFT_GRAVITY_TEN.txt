FRAKTALFAKTUR v0.3.27 — ten further QFT-GR finite-map candidates (457–466)

SCOPE
The new fields are exact algebraic observables of the existing finite QFT map.
They use the cross-branch linearized-gravity identities only as a structural
source. They are not Einstein-equation solutions, a quantum-gravity theory,
or predictions for physical gravitons.

CROSS-BRANCH BASE IDENTITIES
1. Linearized gravity reference identities:
     g_(mu nu) = eta_(mu nu) + kappa h_(mu nu),
     delta h_(mu nu) = partial_mu xi_nu + partial_nu xi_mu.
   Gauge invariance fixes the massless Fierz-Pauli coefficient relation
     b=-2a, c=2a, d=-a.
   In de Donder/TT reduction, box bar(h)=0, k^2=0, and the surviving
   polarizations have helicity +2 and -2.  The corresponding free mode identity
     d^2 H_(q,s)/dt^2 + omega_q^2 H_(q,s) = 0,  omega_q=c|q|,
   is used below only as motivation for finite differences.  None of these
   spacetime equations is asserted for the renderer map.

2. Existing finite-map differential:
     dF(v) = p v + s conjugate(v),
     p = partial_z F,  s = partial_conjugate(z) F.
   Under a simultaneous planar rotation, p is scalar and s has spin +2.

3. Exact pullback metric.  If J is the real 2x2 Jacobian of F, then
     G = J^T J,
     tr G = 2(|p|^2+|s|^2),
     det J = |p|^2-|s|^2,
     STF(G) = 2 conjugate(p) s
   where STF(G) is encoded as (G_xx-G_yy)/2 + i G_xy.

4. Define the normalized pullback-metric perturbation
     h = (G-I)/D,  D = 1+|p|^2+|s|^2.
   Its exact components are
     H = 2 conjugate(p) s / D,
     Theta = (|p|^2+|s|^2-1)/D,
     A = (|p|^2-|s|^2-1)/D.
   H is bounded spin +2; Theta and A are bounded scalars.  The identity map
   p=1,s=0 gives H=Theta=A=0 exactly.

5. Since tr(h)=2 Theta and H=(h_xx-h_yy)/2+i h_xy, the planar algebraic
   shadow of one half of the Fierz-Pauli quadratic combination is
     FP = |H|^2 - Theta^2.
   This is not the Lorentzian spacetime Fierz-Pauli action or Hessian.

6. A spin-2 field is resolved in a direction v by
     frame(v) = conjugate(v)^2/(0.04+|v|^2).
   Hence H frame(v) is rotationally scalar.

7. The cross-branch massless helicity mode equation motivates only a discrete
   sequence diagnostic here: first and second finite differences of the
   radially resolved H.  No spacetime wave equation is asserted.

8. The BKQR form factor
     f_q(x) = product_{n>=0}(1+q^n x)^(-1),  f_q(0)=1
   is used only through the finite eight-factor response
     H [product_{n=0}^7(1+q^n|H|^2)^(-1)-1].
   Because the product is scalar in |H|^2, the spin-2 phase is preserved.

NEW CANDIDATES
457  QFT-GR / pullback metric shear
     mean H.

458  QFT-GR / metric trace perturbation
     mean Theta.

459  QFT-GR / oriented area defect
     mean A.

460  QFT-GR / Fierz-Pauli density
     mean (|H|^2-Theta^2).

461  QFT-GR / TT radiation projection
     mean H frame(delta z).

462  QFT-GR / helicity current
     mean Im(conjugate(H_(k-1)) H_k).

463  QFT-GR / covariant helicity drift
     U_k = H_k frame(r_k),
     mean (U_k-U_(k-1))/2.

464  QFT-GR / TT wave residual
     mean (U_k-2U_(k-1)+U_(k-2))/4.

465  QFT-GR / memory-geometry slip
     mean H_k[frame(r_k)-frame(m_k)]/2.

466  QFT-GR / BKQR q-dressing response
     mean H_k[f_(q,8)(|H_k|^2)-1].

NUMERICAL CONTRACT
- The existing adaptive/echo kick, time cursor, two-minute interval, renderer
  selection, prerender cache, playback, export, visual sound, Max/Responsive
  mode, and all parameter pages are unchanged.
- Every pixel restarts from z_0=pixel and m_0=pixel-anchor.
- Only accepted finite-map steps contribute.
- All ten candidates use CPU binary64.
- No particles, trails, persistent trajectories, field equation, or new
  serialized parameter is introduced.
- View format 25 changes the math revision to 6 while retaining schema 6.
