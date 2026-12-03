FRAKTALFAKTUR -- TEN MORE NSE-B-INSPIRED CANDIDATES

Entries 257-266 extend the existing 256-entry native renderer. They are CPU
portraits; the previous experimental GPU preview continues to apply to the
previously supported entries 247-254. The circular GPU frame cache stores
completed frames, and the new entries support circular slider animation.
Selected-complex-c circular animation applies only where the chosen mode uses c.
Use run.cmd on Windows. No Python is required on the target computer.

DEFINITIONS
a=exp(-t); default t=1. R_a(z)=[a*z/(1-a*z)+a/(z-a)]/2,
L=z*d/dz. Let U_k(z)=[sum_{j>=1} exp(-j-k*j*j)*(z^j+z^-j)]/2.
s denotes the real coupling slider, c the selected complex parameter.
Each map has a separate extra slider, identified below.

257 Heat-Jet Pole: z'=z*z+c+s*H_a(z), H_a=-(a*d/da)^2 R_a.
    Extra slider: Fourier decay t.
258 Logarithmic Jet: z'=z*z+c+s*(L^2 R_a)/(L R_a).
    Extra slider: Fourier decay t. Removable z=0 is handled analytically.
259 Schwarzian Gate: z'=z*z+c-6*(s+i*t)/(z*z-1)^2.
    Extra slider: imaginary coupling t, default 0. The real-coupling formula
    from the proposal is recovered exactly at t=0.
260 Reciprocal Cayley: z'=z*(1+s*L R_a)/(1-s*L R_a).
    Extra slider: Fourier decay t. This is a starting-z plane with real s;
    the selected complex c is not used.
261 Moving Reciprocal Poles: z'=z+s/(R_a(z)-R_a(c)).
    Extra slider: Fourier decay t. Generic poles are c and 1/c. A stable
    rational continuation handles the original poles of R_a.
262 Quotient Jet: z'=z*z+c+s*a^2*(1-a^2)^2*(z*z-4)/
                     [4*(1+a^2-a*z)^4].
    Extra slider: Fourier decay t; z is the quotient coordinate.
263 Heat Variance: z'=z*z+c+s*(U_k*L^4 U_k-(L^2 U_k)^2)/U_k^2.
    Extra slider: kappa, constrained to [0.1,2.5].
264 Two-Time Gram: z'=z*z+c+s*(U_k*U_3k-U_2k^2)/(U_k*U_3k+U_2k^2).
    Extra slider: kappa, constrained to [0.1,2.5].
265 Tricorn Shear: z'=conj(z)^2+c+s*conj(R_a(z)).
    Extra slider: Fourier decay t.
266 Crossed Shear: x'=x+s*D_k(y), y'=y+s*D_k(x') mod 1.
    D_k(y)=sum_{j=1}^{16} exp(-j)*(1-exp(-k*j*j))*cos(2*pi*j*y)/j^2.
    Extra slider: kappa, constrained to [0,2.5]. This is a synthetic
    composition of two shears, with exact determinant 1 for its Jacobian.

The two heat maps use an adaptive finite sum of at most 128 Fourier modes
with an exact-arithmetic absolute tail estimate; unresolved tails, zeros and
near-cancellations produce numerical cutoffs. Floating-point rounding is not
interval-certified. They are undefined at z=0; their parameter-plane seed is
z=1. These tests do not guarantee relative error after cancellation.
The crossed-shear K=16 displacement and derivative have analytic tails
bounded as recorded in src/nse_b_cross_transport.hpp. Coefficients are
prepared once per scene. Entries 260, 261 (bounded orbits), and 266 use
finite-time tangent-growth coloring; this does not establish asymptotic chaos.

These are constructed numerical complex/torus dynamics inspired by Fourier
data. They are not fluid particle trajectories, NSE solutions, new NSE
counterexamples, or proofs of fractality. GPU preview in the prior edition is
FP32 experimental and only for its first eight NSE-B entries. See its README
for its sampled checks. Native Windows build, GUI, D3D and device behavior
must be verified on the target computer; send build.log on build failure.
