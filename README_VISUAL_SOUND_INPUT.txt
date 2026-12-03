FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_11
VISUAL INPUT SOUND MIXER

Use the Sound FX button. Choose the Visual Input tab.
- RGB change: gain 0..2 applied to the original frame RGB delta energy.
- Brightness: gain 0..2 on luminance changes.
- Color change: gain 0..2 on differences between RGB channels.
- Edge motion: gain 0..2 on changes in spatial color gradients.

Default: RGB change x1, others x0. This exactly preserves v0.3.10 sound.
All gains x0 silence the image-to-audio link, not the Play Sample button.
A static frame produces zero sound at all gains; F6 sample ignores input.
The output page retains Sensitivity, Pitch, Texture, and Sustain unchanged.

Input controls change only audio analysis of subsequently presented images.
No changes to rendering, QFT timelines, prerendered frames, GPU admission,
cache fingerprints, audio capture, or view serialization.
The original native Windows compiler, self-test and GPU test gates remain.
Native audio/device execution must be verified by run.cmd on Windows.
