FRAKTALFAKTUR -- TEN FURTHER FEFFERMAN-A CANDIDATES
CATALOGUE=1-180. NEW ENTRIES=171-180. EXISTING ENTRIES=RETAINED.

START: Extract the complete ZIP and run run.cmd on native Windows with the
existing MSYS2 UCRT64 or MinGW-w64 x64 g++ installed. The launcher builds the
C++17 program, executes its mathematical and GPU self-tests, then opens the
catalogue. No Python, Lean, WSL, or internet connection is required at runtime.
The build uses a local source signature; build.cmd forces a rebuild. If it
fails, inspect build.log. Set FRAKTAL_CXX to the full path to an installed
native Windows g++.exe to override automatic compiler selection.

CONTROLS: Tab catalogue; wheel zoom; left drag pan; P palette; H help; R reset;
1-4 presets; S bitmap; Ctrl+S / Ctrl+O save/load view; right-click inspection.
In entries 171 and 180, C or B selects the parameter plane and J the dynamical
plane. Preset 1 gives the dynamical view; preset 2 gives the parameter view.
Right-click in the reciprocal-symbol parameter plane selects c. For the cubic
parameter plane the complex tau is the pixel; the real tau slider controls the
dynamical view. Preset 2 in the three Cantor modes provides a closer camera.

171 A JET GRADIENT: w -> (1+tau)w-tau*w^3. Real tau is adjustable in the
dynamical plane. The parameter plane uses pixel=tau and a critical starting
point sqrt((1+tau)/(3*tau)) where defined.
172 A PROFILE HALLEY: s -> s+2(s+2)/(s+3). The profile has no finite roots;
this is an escape/iteration portrait, not a root-basin classification.
173 A SCHWARZIAN CANTOR: s -> 59/2-1/(s+2)-3/(2(s+2)^2), with fixed survivor
window |s|<=4. Exact repeller contains two inverse branches.
174 A STREAM COLLISION NEWTON: x -> 2(x^3+1)/(3x^2-1), the Newton map for
x^3-x-2, derived from the exact stream-level collision equation.
175 A FOURIER LOG SLOPE: z(0)=0, z(n+1)=pixel-4*g'(z(n))/g(z(n)), with
 g(s)=integral_1^infinity exp(1-u)(4*pi*u)^(-3/2) exp(-s/(4*u)) du.
Finite quadrature and argument/accuracy safeguards apply. Failure indicates an
indeterminate numerical evaluation, not proof of a pole or mathematical escape.
176 A THREE-NODE NEWTON: Newton dynamics of det(I-z*J3/25), where J3 is the
three-node A-moment Jacobi matrix defined in src/a_ten.hpp.
177 A THREE-NODE CANTOR: z -> 128+e1^T(I-z*J3/25)^(-1)e1, with fixed survivor
window |z|<=3 and three inverse branches.
178 A SCHUR CANTOR: binary self-energy inverse branches for the three-node
A-moment matrix at E=700+100i. The fixed survivor window is |w|<=10.
179 A PROJECTIVE SYMBOL: compose the e0 and e1 transverse-symbol maps on the
[1:z:w] chart. Pixel=z(0); the complex c controls w(0). Both evolve.
Color records a finite terminal chart angle where defined.
180 A RECIPROCAL SYMBOL: z -> -z/(z^2+c^2), c!=0. Pixel=z(0) in the
dynamical plane; pixel=c and z(0)=c in the critical-orbit parameter plane.

Finite orbit classifications are numerical; a numerical singularity, cutoff or
finite-iteration survivor does not itself prove an infinite-orbit statement.
The formulas are synthetic iterations derived from the A datum and finite jet
and moment identities. Their steps are not Navier-Stokes physical time and do
not establish an NSE regularity or blow-up conclusion. No A-tier status follows
from inclusion in this package.

The ten new modes run on the inherited multithreaded CPU renderer. Existing
GPU-capable modes and the D3D11 shader cache remain available. The native Windows
compiler, D3D execution and GUI of this package require verification on the
target computer; inherited validation logs describe their historical versions.
