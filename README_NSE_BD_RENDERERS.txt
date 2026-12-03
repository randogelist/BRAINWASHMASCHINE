FRAKTALFAKTUR -- NSE B/D VISUALIZATION CANDIDATES

This edition retains the first 128 entries and the existing persistent shader
cache. Entries 129-143 add the B/D mathematical portraits. They use the parallel
CPU path. These are finite numerical visualizations, not proofs of NSE statements.
The B shear is a smooth global classical flow, while the obstruction in the cited
preprint concerns the stronger analytic B formulation. The D-scale branch uses
illustrative h=1/102, not a verified parameter of the D paper's construction.
The D inverse maps, angular model, and symbolic branches are synthetic. They are
not the paper's fluid velocity, particle flow, vortices, or singular set.

The window is a native Windows C++ application. Extract the archive and run
run.cmd from Windows CMD using your installed x64 MinGW-w64 compiler. The
launcher caches the executable and runs the bundled CPU and available GPU tests.
No Python installation is needed. Tab opens the catalogue; drag pans, wheel
zooms, P changes palette, H displays formulas, S saves BMP, Ctrl+S/O saves/loads
views. Right click provides a finite classification. 1=default, 2=close-up,
3=wide view, 4=alternate palette. B/D modes are CPU-rendered; the older GPU
shaders keep their persistent cache (README_SHADER_CACHE.txt).

Let rho=exp(-1) and beta=4*pi*pi*nu. In the shear q denotes Fourier weights;
it is not a BKQR gauge. A finite escape or convergence is only a numerical
classification. Points surviving the budget are unresolved.

129 B Spectral Cantor: retain four corner squares with variable side ratio
    r_n=exp(-1-kappa*(2*n+1)), n=0,1,... . Lambda slider kappa=beta*t>=0.
    kappa=0 gives the initial-scale Cantor; kappa>0 uses the exact modal ratios.
    The added corner branches are symbolic, not a physical fractal flow.
130 B Transported Cantor: inverse-shear the pixel, then test 129 at kappa=0.
    F_t(y)=sum k=1..64 exp(-k)*(1-exp(-t*k*k))/k^2*cos(2*pi*k*y), beta=1;
    lambda is t>=0. The inverse flow is (x-F_t(y),y). Finite 64-term evaluation.
131 B Shear Newton: Newton map of R(z)=1/2*[rho*z/(1-rho*z)+rho/(z-rho)].
    Its rational Newton continuation treats the original R poles as removable;
    z=+/-1 are Newton poles. Basin indices distinguish the two finite roots.
132 B Jet Newton: H(w)=R(exp(w)); finite Newton basin for w-H/H'. Uses a
    stable rational formula in exp(w); 2*pi*i translations are equivalent.
133 B Reciprocal Repeller: z_next=25+c+R(z); finite survival in |z|<=4.
    c=0 is the established pair of contracting inverse branches; moving either
    c slider is exploratory. Camera starts at the inner pole component.
134 B Viscous Reciprocal: z_next=25+c+R_kappa(z), survival in |z|<=4.
    At kappa=0 the rational R is exact. For kappa>0, R_kappa is the finite
    sum k=1..24 exp(-k-kappa*k^2)*(z^k+z^-k)/2; kappa=beta*t. The 24-term
    truncation can be inaccurate near zero, far from the unit circle, or at
    small positive kappa. The change from the kappa=0 rational continuation
    to a 24-term Laurent polynomial at kappa>0 can be discontinuous in the
    rendered picture. No global error guarantee is asserted.
135 B Quotient Map: J(z)=z+1/z, M(s)=25+c+rho*(s-2*rho)/
    (2*(1+rho^2-rho*s)); s_next=M(s)+1/M(s). It is the rational semiconjugate
    quotient of entry 133, not the Newton quotient.
136 Borel Jet Newton: Newton basins of B_24(x)=sum m=0..24
    (-x)^m J_m/[4^m*(m!)^2], J_m approximated by k=1..256 exp(-k)k^(2m).
    x=4*beta*xi. The polynomial truncation is not the infinite Borel transform.
    Root colors are phase labels and need not uniquely identify distinct roots.

137 D Anisotropic Cantor: inverse rectangles with radial a=1/4 and axial
    b=16^(-1/2+1/102), four added symbolic branches.
138 D Cylindrical Meridian: exact 2D meridian slice Y=0 of the synthetic 3D
    ring set ((1+x)cos(theta),(1+x)sin(theta),y); not a 3D ray-marched view.
139 D Helical Slice: exact axial y=0 slice of the synthetic 3D helical IFS.
    a=1/4, h=1/102, phi_n=kappa/h*(16^h-1)*16^(n*h), and lambda is kappa.
    At level n use inverse disks centered +/-3/4 and undo corresponding rotation.
    Rotation is a modeled scale-phase law; this is not the full D solution.
140 D Similarity Newton: P(w)=w^51-c^2*w-tau, tau=exp(lambda). The Newton
    map is a model obtained by choosing h=1/102; selected c is axial z. A real
    selected z gives a unique positive physical coordinate root, but the other
    roots and complex z are a mathematical complexification. Phase colors are
    numerical bins and can group distinct roots. Use H for the exact formula.
141 D Three-Branch Dust: three inverse similarities z->(z-.75*omega^j)/.25,
    omega=exp(2*pi*i/3), defined inside unit disk. The branches are synthetic.
142 D Cylindrical 3D Sample: tilted orthographic projection of the synthetic
    finite-depth cylindrical set, 64 ray samples, capped at depth 12.
    Lambda sets camera inclination in radians. Ray sampling is approximate.
143 D Helical 3D Sample: tilted orthographic projection of the synthetic
    finite-depth helical set, 64 ray samples and maximum depth 12. Lambda
    sets modeled kappa; camera inclination is fixed at 0.7 radians.

D FULL FLOW -- UNAVAILABLE
The manuscript's actual renormalized Lagrangian flow would require the full
velocity, oscillatory pulse and correction fields. Those data are not supplied
here. Entries 137-143 do not implement or approximate the full D flow.

VALIDATION
The CPU maps have finite cutoffs, threshold and floating-point limitations.
The Windows build, its actual GPU execution, and interactive Windows controls
must be checked on the target computer. See build.log if compilation or
bundled tests fail. Shader cache diagnostics are described in README_SHADER_CACHE.txt.
