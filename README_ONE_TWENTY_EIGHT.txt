FRAKTALFAKTUR - NEW STRUCTURAL TWENTY / 128 CATALOG ENTRIES

This version retains entries 1-108 and the persistent Direct3D shader cache,
and adds entries 109-128. The new entries run on the parallel CPU path.

Extract the full archive and call run.cmd in Windows CMD. It uses an installed
x64 MinGW-w64 compiler, compiles the native C++ application, and runs bundled
self-tests. FRAKTAL_CXX may specify an existing compiler executable. Python is
not required. Tab opens the catalogue, drag pans, wheel zooms, P changes the
palette, H opens help, S exports an image. Right-click inspects a new map's
finite classification. Saved views are supported.

The pixel is the initial complex z unless otherwise specified. w, when present,
is carried as extra state and updates simultaneously. A numerical threshold,
pole, colour or finite root convergence does not certify an infinite set.
For Newton and Halley basins, phase bins are visual labels, not guaranteed
unique root identifiers. At singular denominators, a small numerical tolerance
is used. c and lambda are the selected sliders when used by the model.

109 Triple-Pole Quadrupole
  z'=z^2+c+lambda*(1/(z-1)+1/(z+1)-2/z).
  c=-.5+.25i, lambda=.15. Zero lambda suppresses the pole term.
110 Antiholomorphic Pole Pair
  q=conj(z); z'=q^2+c+lambda/(1+q^2).
  c=-.3+.15i, lambda=.18. Zero lambda suppresses the pole term.
111 Cubic Critical Newton
  f=z^3-3z+c; z'=z-f/(3z^2-3). c=.2+.1i.
112 Second-Difference Memory
  z'=z^2+c+lambda*(z_(n-1)-z_(n-2)); initial lag values both zero.
  c=-.5+.25i, lambda=.25.
113 Golden-Rotation Forcing
  alpha=(sqrt(5)-1)/2; z'=z^2+c+lambda*exp(2*pi*i*n*alpha).
  c=-.5+.25i, lambda=.22.
114 Conjugate Multiplicative Coupling
  z'=z^2+c+lambda*conj(w); w'=z*w+c-lambda*w; w0=.2i.
  c=-.3+.2i, lambda=.25.
115 Alternating Logistic Quadratic
  even n: z'=c*z*(1-z); odd n: z'=z^2+lambda.
  c=2.7+.1i, lambda=-.1.
116 Quartic Critical Parameter
  p=pixel, z0=c; z'=z^4-4*lambda*z+p. c=.5, lambda=.125.
  With these default values z0 is a critical point; after adjusting c it may
  be any chosen seed.
117 Entire Sine-Square Feedback
  z'=sin(z)^2+c+lambda*z. c=-.4+.2i, lambda=.25.
118 Quadratic Composition Feedback
  q=z^2+c; z'=q^2+lambda*z. c=-.4+.2i, lambda=.2.
119 Quaternion Slice
  q=z+w*j; z'=z^2-|w|^2+c; w'=2*Re(z)*w+.1*lambda; w0=.2i.
  c=-.5+.25i, lambda=.4.
120 Anti-Phoenix
  z'=conj(z)^2+c+lambda*w; w'=z; w0=0.
  c=-.5+.25i, lambda=-.25.
121 Lambert Newton
  f=z*exp(z)-c; z'=z-lambda*f/(exp(z)*(z+1)).
  c=.3+.1i, lambda=1.
122 Quartic Halley
  f=z^4+c*z+1; z'=z-lambda*2*f*f'/(2*f'^2-f*f'').
  c=.2+.1i, lambda=1.
123 Bounded Fold Julia
  z'=z^2+c+lambda*conj(z)/(1+|z|^2).
  c=-.5+.25i, lambda=.5.
124 Vicsek Inverse
  Subdivide [0,1]^2 into a ternary grid; retain the center and four corners,
  then rescale the chosen cell. No c or lambda parameters.
125 Moving-Denominator Memory
  z'=(z^2+c)/(1+lambda*w); w'=z/(1+z^2), w0=0.
  c=-.5+.25i, lambda=.3. At lambda=0 the memory is inactive.
126 Chebyshev Spectral Poles
  z'=z^3-3z+lambda/(z^2-c). c=.2+.1i, lambda=.25.
  Zero lambda suppresses the pole term.
127 Aitken Quadratic
  z1=z^2+c, z2=z1^2+c; z'=z-lambda*(z1-z)^2/(z2-2*z1+z).
  c=-.5+.25i, lambda=1. A fixed point is handled explicitly.
128 Reciprocal Quadratic
  z'=1/(z^2+c)+lambda*z. c=.2+.35i, lambda=.5.
  Colours include numerical near fixed-point and two-cycle classifications.

GPU SHADER CACHE

See README_SHADER_CACHE.txt for cache location, invalidation and diagnostics.
It reduces repeated shader compilation work on the existing GPU path. It does
not change the new CPU models into GPU models or guarantee higher frame rate.

VALIDATION

The included tests cover the numerical maps and integration. A C++17 portable
build/tests are run separately where available. This Windows package has not
been built or run on the target Windows machine or its Direct3D hardware.
