FRAKTALFAKTUR RH LAB GPU - NEW TEN v1.0.0

This package extends the recovered RH Lab GPU v1.8.6 native C++ renderer.
The existing catalogue and engine are retained. The ten entries below are
exploratory dynamical systems built from the proposed finite mathematical
objects. The original engine validation records are historical; they do not
validate these new entries or this package's Windows/GPU build.

RUN ON WINDOWS

Extract the whole package and call run.cmd in Windows CMD. The existing native
x64 MinGW-w64 C++ compiler is used; its path can be given in FRAKTAL_CXX.
The launcher builds the executable and reports build/self-test errors in
build.log. No Python is needed by the application or its build.

  call run.cmd

Open the catalogue with Tab and scroll to entries 33-42. Mouse wheel zooms
and dragging pans; P cycles palettes; H displays help; S saves a BMP. The c
and lambda sliders apply to the eight non-Newton maps; their initial point
is the pixel. The two Newton maps do not use these parameters. The baseline
complex parameter is c = -1/2 + i/4 and perturbation amplitude lambda = 1/4.
The two Newton views colour finite-time convergence by the identified root.
Pixels that do not meet a stopping test remain unresolved. The escape-time
images use a finite threshold; for rational maps this is a visual heuristic,
not a certified escape radius. Near-singularity classification is numerical.

NEW CANDIDATES

  1. Zeta(5) moment-resolvent Julia: finite j^(-5) rational moment sum.
  2. Zeta(5) moment tricorn: conjugate version of the moment-resolvent map.
  3. Hankel determinant Newton: Newton basins of the finite moment determinant.
  4. Schur-Pade Zeta(5): a two-level rational approximation from four moments.
  5. Finite Euler-product map: three Euler factors for primes 2, 3 and 5.
  6. Xi jet Newton: Newton basins of a degree-six approximation to a Xi jet.
  7. QQRH wedge fold: non-holomorphic fold at y = +/-2x.
  8. Log-norm spectral poles: two-pole log(2), log(3) toy resolvent.
  9. Mobius arithmetic map: six-term finite Mobius sequence polynomial.
 10. Binary fingerprint pole web: fixed sample bits 110100, read in the order
     b_0...b_5, so B(z)=1+z+z^3 and the denominator is 1+z^6.

XI COEFFICIENTS

The sixth-degree polynomial is an approximate truncation of
Theta(200w)/Theta(0), where Theta(z)=xi(1/2+sqrt(z)). Its numerical
coefficients were computed from a theta-series integral; they are not certified
intervals. The roots rendered are roots of that approximate polynomial and
need not be zeros of the full Xi function. This is a visualization model.

BACKEND AND INTERPRETATION

The ten new maps use the native parallel CPU path. The existing D3D11 GPU
backend and historical GPU-capable catalogue entries remain part of the base;
these new maps do not claim GPU acceleration. Pole and non-finite handling
are numerical safeguards, not proofs. The finite moment, Euler and binary
models do not prove Zeta(5) irrationality; the Xi and wedge images do not
prove RH or QQRH. No visual outcome is guaranteed before an actual run.

MANIFEST_BASE_v1_8_6_HISTORICAL.sha256 records the older base package; it
does not validate this modified version.
