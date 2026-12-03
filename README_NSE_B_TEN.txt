FRAKTALFAKTUR -- TEN NSE-B SHEAR-INSPIRED ITERATIONS

Entries 247-256 append ten exploratory complex maps to the existing catalogue.
They use the parallel CPU renderer. Previously available audio, circular
animation, circle prerender, output quality, and other catalogue entries remain.
Run run.cmd on Windows with a native x64 MinGW-w64 compiler. See build.log if
the build or self-test fails. No Python is required on the user's computer.

MATHEMATICAL SUBSTRATE
a=exp(-t), R_a(z)=(a*z/(1-a*z)+a/(z-a))/2, R=R_a, S=R_(a*a).
The additional slider controls t in [0.25,2.5], with default t=1 and a=e^-1.
On the unit circle, R_a(exp(i*theta))=sum_{k>=1}a^k*cos(k*theta).
The function extends the Fourier generating series rationally; a*a is a
different Fourier scale, z*z doubles the harmonic and -z alternates signs.

For each map, lambda is a real deformation parameter and c a complex
parameter. The names below are numbered as in the catalogue.

247 B Quadratic Shear:        z -> z*z+c+lambda*R(z)
248 B Cubic Shear:            z -> z*z*z+c+lambda*R(z)
249 B Doubled Harmonic:       z -> z*z+c+lambda*R(z*z)
250 B Scale Difference:       z -> z*z+c+lambda*(R(z)-S(z))
251 B Scale Sum:              z -> z*z+c+lambda*(R(z)+S(z))
252 B Shear Square:           z -> z*z+c+lambda*R(z)*R(z)
253 B Shear Product:          z -> z*z+c+lambda*z*R(z)
254 B Alternating Harmonics:   z -> z*z+c+lambda*R(-z)
255 B Shifted Newton:          z -> z-lambda*(R(z)-c)/R'(z)
256 B Shifted Halley:          z -> z-2*lambda*(R(z)-c)*R'(z)/
                                      (2*R'(z)^2-(R(z)-c)*R''(z))

R'(z)=a/2*((1-a*z)^(-2)-(z-a)^(-2)).
R''(z)=a*(a*(1-a*z)^(-3)+(z-a)^(-3)).
Poles and numerical convergence are classified using finite thresholds.
Iteration budgets and finite-precision arithmetic limit every classification.

These are invented numerical complex dynamical systems inspired by the
periodic-shear Fourier series, not physical fluid particle trajectories,
new Navier-Stokes counterexamples, or mathematical proofs.
