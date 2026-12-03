FRAKTALFAKTUR v0.3.8 / native UI sample button

- New [Play sample F6] button beside [Sound ON/OFF F10], with 10 px gap.
- Available in catalogue, QFT and every other renderer; no Space binding changed.
- Uses the existing 392 Hz PCM test-tone output; same operation as F6.
- A 900 ms UI-level hold prevents frame-based sonification from replacing
  the sample immediately. Existing visual-change audio resumes afterward.
- If sound was OFF, clicking Play sample starts the existing sound output.
- Unmodified: renderer math, QFT prerender, 120 s cursor, saved views,
  GPU/CPU rendering policy, playback and cache identities.
- Native Windows compilation/testing delegated to run.cmd/build.cmd.
