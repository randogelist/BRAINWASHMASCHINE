FRAKTALFAKTUR v0.3.19 — five appended QFT fields (447–451)

These are new finite-orbit diagnostics of the existing low-shell
encode-kick-decode QFT rational operator, not claims about a continuum
quantum field theory or proof of global dynamics. No new operator law is
introduced. For each pixel, initialize z_0=pixel, m_0=z_0-anchor.
At step k, define r_k=z_k-anchor, d_k=r_(k+1)-r_k.

447 QFT / orbital winding:
  H_N = sum_{k accepted} Arg(conj(r_k) r_(k+1)) radians;
  phase/brightness rendering of the accumulated finite turning.
448 QFT / echo-memory torque:
  M_N = (1/n) sum Im(conj(m_k) d_k)/(.03+|m_k| |d_k|).
449 QFT / kick interference:
  I_N = (1/n) sum conj(r_k) d_k/(.03+|r_k| |d_k|), complex.
450 QFT / four-kick recurrence:
  R_N = (1/(n-3)) sum_{k>=3} exp[-5|r_(k+1)-r_(k-3)|/(.05+|r_(k+1)|)].
451 QFT / finite path action:
  A_N = (1/n) sum log[1+|d_k|/(.05+|r_k|)].

n is the number of accepted kicks; accumulation stops on the native pole
or escape guard. The ring buffer holds exactly 4 local complex values per
pixel; no global phase-particle trajectories are drawn. Both adaptive and
echo panes use the same diagnostics applied to their own native states.
Static N / matched-step and timed 0–120 seconds preserve established rules.
The five new fields are double-precision CPU workers, intentionally gated
away from the historical FP32 QFT shader until separate parity admission.
Existing QFT 442–446 and all other renderer identities remain unchanged.
All previous sound, prerender, zoom, export and playback controls are reused.

Run: run.cmd
Self tests: run_qft_tests.cmd
Validation: native Windows C++ compiler and D3D runtime remain external.
