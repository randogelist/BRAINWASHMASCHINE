FRAKTALFAKTUR -- A-JET IDENTITY FRACTAL CANDIDATES

Catalogue entries 1-159 are retained. Entries 160-170 add numerical portraits
constructed from five A-jet identities. They are synthetic iterations; their
iteration counter is not physical Navier-Stokes time. These pictures do not
establish regularity, blow-up, an analytic endpoint, or any closure claim.

START: Extract the complete package in Windows and run run.cmd. An installed
native x64 MinGW-w64 C++17 compiler is required. The launcher builds and runs
self-tests before opening the catalogue. No Python or Lean is required.
Tab: catalogue; drag: pan; wheel: zoom; 1-4: presets; P: palette; H: help;
S: bitmap export; Ctrl+S/O: save/load view; right-click: finite evaluation.
All eleven new entries use CPU rendering; the existing shader cache and older
GPU-capable modes remain available.

160-161 FOURIER NEWTON / SQUARE QUOTIENT
Let g(s)=integral_1^infinity exp(1-u)(4*pi*u)^(-3/2) exp(-s/(4*u)) du.
F(z)=-z^2 g(z^2). Entry 160 applies its numerical Newton map; entry 161
iterates the induced square coordinate s=z^2. Quadrature and its derivative
are finite sums. A second quadrature rule is used as an agreement check in
sensitive regions. Agreement is not a global error bound. |s|>80 terminates
as a numerical cutoff, not a demonstrated escape to infinity. Preset 2 for
the square quotient focuses on an approximate nonzero Fourier root near
8.75585+37.77796i; this root is numerical, not certified.

162-163 STREAM BRANCH / COLLISION PARAMETER
D_sigma(s)=s+(sigma/2) exp(s) (s+1)^2/(s+2). Entry 162 uses Newton iteration
with the real sigma slider in [-2,0]. Entry 163 uses pixel=sigma and the
complex c sliders as the Newton starting seed. The default seed is near
0.5213797068; the real branch collision is near sigma=-0.6743957187. Newton
maps are numerical; the continuation at -2 is not a zero of D_sigma.

164-165 GRAM DENSITY / SQUARE QUOTIENT
For x>=0 the A Gram spectral density is rho_A(x)=(pi/6)x^(3/2)g(x). Entry
164 uses the analytic lift z^3 g(z^2), and 165 uses its induced square
coordinate Newton map. Quadrature limitations are the same as in 160-161.
Preset 2 focuses on the same approximate nonzero root.

166-167 BOREL SHEET / MIRROR PRODUCT
h(s)=(2/3) sum_{n>=0} [(5/2)_n/(n!)^2] (1-s)^n
                    * integral_0^1 u^(n+1)e^(-u) du.
With real lambda and complex c, entry 166 iterates w'=w^2+lambda*w^7*h(w^2)+c;
entry 167 iterates s'=s^2-lambda^2*s^7*h(s)^2+c. The latter is the product
of the unshifted opposite sheet values, with an added c; it is not the second
iterate of 166. lambda=1 gives the proposed normalized sheet. The evaluation
uses a finite adaptive series (at most degree 96) and an analytic truncation
estimate; this estimate is not a rigorous floating-point error bound. The
orbit magnitude is capped at 4 and the evaluation has additional accuracy
and argument guards. A numerical failure is flagged as indeterminate; h is
entire, so such a flag does not assert a pole of h.

168-169 THUE-MORSE TRACE / CRITICAL PLANE
For entry 168, eta=(E-25)/sqrt(495), v=530*lambda/(27*sqrt(55)),
tau1=eta*(eta-v)-2, tau2=tau1^2-v^2-2, and
(tau_n,tau_(n+1))->(tau_(n+1),tau_n^2*(tau_(n+1)-2)+2).
The energy pixel is E; lambda=1 selects the A-jet calibrated transfer data.
Entry 169 displays the real plane T(x,y)=(y,x^2*(y-2)+2). Gold lines mark
the critical loci x=0 and y=2; the red cross marks the fixed point (2,2).
Finite threshold crossings in either trace mode are observations, not proofs
of unbounded trace growth. Preset 2 gives a focused energy-trace close-up.

170 DISCRIMINANT CANTOR
z'=z^2-gamma, gamma=2+(14045/8019)*lambda^2. At lambda=1 the parameter uses
the A-jet calibrated two-site compression; continued iteration is synthetic.
For exact arithmetic |z|>(1+sqrt(1+4*gamma))/2 implies divergence. The program
uses a small floating-point margin and finite iteration, so the displayed
classification is numerical. Preset 2 focuses on the positive fixed point for
the selected coupling.

Convergence, basin labels, survival and singular/undefined flags are finite
numerical classifications. Windows compilation, GUI interaction, and GPU
execution must be verified on the target computer; portable checks alone do
not establish these native results. The separately supplied older validation
files are historical and are not test receipts for this version.
