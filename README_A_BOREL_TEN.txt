FRAKTALFAKTUR -- TEN FEFFERMAN-A JET AND BOREL CANDIDATES
CATALOGUE=1-190. NEW ENTRIES=181-190.

START: Extract the entire ZIP on Windows. Double-click run.cmd or run it from
Command Prompt. The existing MSYS2 UCRT64/MinGW-w64 x64 g++ builds the C++17
program, executes mathematical self-tests and checks the existing D3D backend.
FRAKTAL_CXX can be set to the full path of a different installed x64 g++.exe.
If the build fails, inspect build.log. No Python or Lean is used by the runner.

CONTROLS: Tab catalogue; left-drag pan; wheel zoom; 1-4 presets; R reset;
H help; P palette; S BMP; Ctrl+S/O save/load view; right-click inspector.
For modes with both planes, J selects the initial-state plane, C or B the
parameter plane. Presets 1 and 2 select the two planes; entries 183, 184, 186 and 188
open in the parameter plane. A parameter-plane
right-click selects c and opens its initial-state plane. The Newton modes use
the initial-state plane only. Relevant sliders show their current meaning.
Entry 186 offers independent interpolation degree d and lambda; entry 190
has independent heat time t and lambda. Selected complex c is adjustable in
initial-state planes. Existing Cantor close-up presets are also corrected.

181 A JET GENERATOR NEWTON: H(z)=(2/3)(z+exp(z)-1)/(z(1-z)); iterate
z -> z-H/H'. The point z=0 is removable; z=1 is a pole. H is generated from
the heat-linear amplitude coefficient, not the full nonlinear jet.
182 A BOREL BRANCH: z -> c+lambda*z^2*B(z), with the exact Borel continuation
B(z)=e/2*((1-6z)/(1+4z)^(7/2)-3h(1+4z)/2). The principal branch is used.
183 A BOREL FOLD: z -> c+lambda*(5-3z)^2/z^7. Squaring the singular part
removes the sign change of the square-root sheet; z=0 is a pole.
184 A SPECTRAL CUT: z -> c+lambda*S(z), S(z)=1/2 integral_1^infinity
exp(1-u)*u/(1-z*u) du. It is evaluated on C excluding [0,1].
185 A HEAT CUMULANT: z -> c+exp(-z+(99/250)z^2). The exponent matches the
first two cumulants of the normalized linear heat datum; it is a model.
186 A INTERPOLATION CIRCLE: z -> c+lambda*F_d(z), with
F_d(z)=sum_{j=1}^d (-1)^(j-1)*binom(d,j)*z^j/j divided by H_d.
187 A MAJORANT NEWTON: Newton map for z(z+4)^2(11z^2+124z+360)/5760.
The polynomial uses a saturated auxiliary majorant, not physical NSE jets.
188 A ENVELOPE ESSENTIAL: z -> c+exp(-1/z), z!=0, rescaling a conditional
truncation-bound profile. It is not an equality for the physical remainder.
189 A JET MEMORY: (Z,W) -> (W,c-delta*Z+W^2/((1-Z)(1-W))). This is a
synthetic two-state map based on the mixed-order majorant generating function.
190 A FOURIER HEAT FILTER: z -> c+lambda*z*exp(-t*z)*g(z)/g(0), where
g(z)=integral_1^infinity exp(1-u)(4*pi*u)^(-3/2)exp(-z/(4*u)) du.
The heat multiplier is exact for the linear datum; discrete iteration is added.

NUMERICAL SCOPE: The Borel evaluator uses a principal branch, a finite
series and cancellation/error guards. The spectral-cut evaluator uses cached
quadrature and adaptive refinement; points on the cut and near an unresolved
integration peak are indeterminate. The Fourier evaluator uses finite
quadrature, agreement checks and an |z|<=80 evaluation domain. These
floating-point estimates are not rigorous interval certificates. Numerical
cutoffs or singularity-proximity classifications do not prove that an orbit
escapes or that the exact mathematical map has a pole at the tested point.
All plots are finite-iteration numerical portraits; their boundaries are not
proofs of fractality, NSE blow-up or regularity. Steps are not NSE time.

The 10 new modes use the inherited multithreaded CPU renderer. Spectral-cut
and Fourier-filter evaluations can be slower because of quadrature. Existing GPU
modes and the D3D11 shader cache remain available. Native Windows compilation,
GUI operation and D3D execution of this package require target-machine tests.
