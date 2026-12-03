FRAKTALFAKTUR v0.3.22 — five QFT-GR finite-map candidates (452–456)

SCOPE
These fields retain the exact existing adaptive/echo QFT rational kick.  They
add only local differential observables inspired by the spin-2 structure of
linearized gravity.  They are not solutions of the Einstein equations, not a
quantum-gravity model, and not predictions for physical gravitons.

BASE MAP
  F(z,g) = N/D
  N = z + eta*u*g - eta*b*conj(g)*z^2
  D = 1 - (eta/u)*conj(g)*z
  u = sqrt(1-q),  b = sqrt(q)/sqrt(1-q^2).

For the direct planar differential at one accepted step, incoming echo memory
is held fixed.  The updated kick source is affine in z:
  g = A*z + B,
  A = 1                         (adaptive),
  A = 1-rho_k                   (echo).

The analytic Wirtinger derivatives are
  N_z      = 1 + eta*u*A - 2*eta*b*conj(g)*z,
  N_zbar   = -eta*b*A*z^2,
  D_z      = -(eta/u)*conj(g),
  D_zbar   = -(eta/u)*A*z,
  p        = (N_z*D-N*D_z)/D^2,
  s        = (N_zbar*D-N*D_zbar)/D^2.

The anti-holomorphic differential s is the complex encoding of the symmetric
trace-free part of the real 2x2 Jacobian.  Its real and imaginary components
are the two planar plus/cross shear components.  The bounded spin-2 sample is
  gamma = s / (1 + |p| + |s|).

With r_k=z_k-anchor and m_k the actual adaptive/echo kick memory:

452 QFT-GR / spin-2 graviton shear
  G = mean_k gamma_k.
  Phase shows the plus/cross orientation; brightness shows bounded magnitude.

453 QFT-GR / tidal energy proxy
  E = mean_k |gamma_k|^2.
  This is a nonnegative finite-map shear-energy diagnostic only.

454 QFT-GR / quantum-metric phase lock
  Q = mean_k gamma_k*conj(r_k)^2/(0.04+|r_k|^2).
  The local spin-2 shear is resolved in the radial QFT state frame.

455 QFT-GR / memory-curvature coupling
  M = mean_k gamma_k*conj(m_k)^2/(0.04+|m_k|^2).
  Adaptive and echo panes use their own native memory state.

456 QFT-GR / polarization transport
  P = mean_{k>=1} conj(gamma_(k-1))*gamma_k.
  Phase records finite-step polarization rotation; magnitude records coherence.

NUMERICAL CONTRACT
- Every pixel restarts z_0=pixel and m_0=pixel-anchor.
- Existing pole and escape guards terminate accumulation.
- Static and 0–120 second fractional-time laws are unchanged.
- Prerender, playback, visual sound, export and Max/Responsive controls are reused.
- These five fields are CPU binary64; no new D3D11 kernel is admitted.
- No particles, trails or persistent trajectory state are introduced.

VALIDATION
- Analytic p,s checked against independent centered real-coordinate differences.
- Static and fractional-time endpoint parity checked against qft::portrait.
- Zero kick gives exact identity and zero QFT-GR diagnostics.
- All five identities, panes, overlays, view serialization and prerender paths are tested.
- Native Windows compiler/D3D execution remains performed by run.cmd.
