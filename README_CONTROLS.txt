FRAKTALFAKTUR -- CONTROLS 246

The action-button rows have been removed to increase the image area. Existing
actions remain available from the keyboard:

  Tab          catalogue                  H          help
  R / Home     reset camera               Shift+R    reset all
  S            save bitmap                Shift+S    save high-quality image
  Ctrl+S       save view                  Ctrl+O     load view
  Shift+O      save orbit / statistics
  E / B        explore selected point / return
  F11          fullscreen                 Escape     close help / cancel export

Left-drag pans; the mouse wheel zooms. Drag a slider, or use the wheel over it
for finer adjustment. Only controls applicable to a selected extra candidate
are displayed.

For gauge optical modes 239-241, the sliders adjust branch amplitudes a,b,
phase offsets alpha,beta, and depth N. The raw-intensity mode also adjusts
log10(B). Each dyadic factor is 1+a*exp(i*(2^k*x+alpha))
+b*exp(i*(2^k*y+beta)); the normalization is (1+a*a+b*b)^(-N/2).
Defaults a=2,b=3,alpha=beta=0 reproduce the original canonical model.
Mode 244 has a,b and depth controls and recalculates the address weights as
(1,a*a,b*b)/(1+a*a+b*b). Phase offsets do not affect these weights. Modes
245-246 retain the canonical fixed interval-product construction.

Additional hue and contrast controls apply to extra candidates that use the
CPU color path. GPU-capable earlier candidates retain their existing color
behavior. Previously saved views with non-default hue or contrast can change
appearance where those settings were previously ignored. The numerical-cutoff
slider is shown in applicable A-profile modes;
it controls numerical termination and is not a proof of divergence. Its
default radius is 64. Preset changes retain the new gauge and cutoff settings.

README_GAUGE.txt describes the canonical gauge model and its scope. Its stated
canonical intensity maxima and fixed-interval dimensions apply to the listed
default model; changing a,b or the phases produces a generalized optical
model, while the fixed interval views are unchanged. The model is not a
physical Navier-Stokes simulation.
