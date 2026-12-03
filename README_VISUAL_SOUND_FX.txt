FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_10

Sound FX: new persistent button beside Volume on every renderer and catalogue.
Click Sound FX to open/close a temporary control-area popover (click outside to close).
Four native sliders: Sensitivity (image-change response); Pitch (x0.5..x2);
Texture (sine to bright three-part harmonic triad); Sustain (short to long decay).
Click/drag the tracks; mouse wheel over a control adjusts it by 4%.
Default positions reproduce v0.3.9 numerical sound settings; press Play sample [F6]
to hear timbre, pitch and decay. Sensitivity affects changes between frames.
Zero image change remains mathematically silent at every sensitivity.
Existing volume is independent and still affects both sample and live sound.
Audio synthesis executes on the existing bounded waveOut output thread.
Image data, QFT time cursor/prerender, GPU/CPU policy, saved views,
WASAPI input capture, and render cache identities are untouched.
Windows compilation and output-device playback validation are external.
