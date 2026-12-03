FRAKTALFAKTUR QFT v0.3.12 — Visual Sound Dynamics

Open Sound FX > Dynamics (third tab) to select four new input controls:
- Noise Gate: x0.0625..16 absolute motion dead zone (neutral x1).
- Impact Curve: exponent 0.25..4 (neutral ^1); higher concentrates response on strong visual changes.
- Attack: 0..100%; emphasizes new increases in frame-to-frame image activity and reduces steady movement.
- Pitch Kick: 0..100%; raises pitch at the onset of increasing image activity.

Defaults (50%,50%,0%,0%) reproduce the exact v0.3.11 sound transfer.
The existing Output FX, Visual Input, Volume, Play Sample and F10/F6 controls remain.
The sample tone bypasses image input dynamics and confirms output sound only.
The Dynamics page responds only when two valid, presented images are compared.
Unchanged frames remain fully silent. No image rerender, QFT evolution,
prerender, GPU policy, frame cache, history, or timeline data is changed.

Portable C++ analysis tests are provided in visual_sonification_tests.hpp.
The native Windows compile, self-test, GPU admission and cached receipt
are performed by run.cmd on the user's Windows compiler.
