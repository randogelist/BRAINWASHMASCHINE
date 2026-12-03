FRAKTALFAKTUR -- FEFFERMAN A FRACTAL CANDIDATES

CATALOGUE 1-143: retained. NEW CATALOGUE 144-159: CPU parallel double.
Existing Direct3D shader cache remains available for older GPU-capable modes.
The new maps are exploratory constructions from the Fefferman-A datum and
finite / amplitude-linear jets. Their iteration index is not NSE physical time.
They do not establish classical A, analytic endpoint closure, or blow-up.

The application is native Windows C++17, built via run.cmd using an installed
x64 MinGW-w64 compiler. No Python is required. Tab opens the catalogue; drag
pans; wheel zooms; P cycles palettes; H displays formulas and scope; S exports
BMP; Ctrl+S/O save/load views; right click inspects finite classification.
Keys 1-4 select default, close-up, wide, palette shift. Poles and convergence
are finite-precision classifications, never proofs of exact membership.

phi(s)=exp(-s)/(1+s); E_n(x)=sum(j=0..n) x^j/j!;
phi^(n)(s)=(-1)^n n! exp(-s) E_n(1+s)/(1+s)^(n+1).

144 A Radial Derivative Newton: N_n(s)=s+(1+s)E_n(1+s)/[(n+1)E_(n+1)(1+s)].
    Slider: integer n in 2..12. Each pixel is complex s; physical s>=0.
145 A Reciprocal Derivative: reciprocal chart z=1/(1+s), P_n(z)=z^n E_n(1/z),
    z'=z*(n+1)*P_(n+1)/[(n+1)*P_(n+1)+z*P_n]. Same n slider.
146 A Q2 Halley: w'=w^3(3w^2+1)/(6w^4-3w^2+1).
147 A Q2 Halley Square: s'=s^3(3s+1)^2/(6s^2-3s+1)^2, s=w^2.
    146-147: scaled Q2=-8960c+B c^3 with 1167<B<1173; B cancels.
    Gold markers are Schwarzian zeros +/-i/sqrt(6), and -1/6 in square view.
148 A Fibonacci Trace: eta=(E-25)/sqrt(495), v=(530/(27sqrt(55)))*lambda.
    Triple ((eta-v)/2,eta/2,1), update T(x,y,z)=(2xy-z,x,y). Pixel E.
    Lambda=1 uses the two-level A-jet Jacobi data; the infinite Fibonacci
    extension is synthetic. Finite threshold crossings are not certified escape.
149 A Hamiltonian Kicks: X'=X-kappa*A'(z); z'=z+tau*B'(X'),
    A(z)=phi(z^2), B(X)=4Xphi'(2X). Pixel=X+i*z; lambda=kappa;
    c.real=tau; c.imag unused. Finite threshold and X'<0 terminate.
    The map is synthetic; its exact area-preserving determinant is 1.
150 A Frozen Stream: H0=4cXphi'(2X+z^2). c.real=c; direct field, not fractal.
151 A Q2 Newton: w'=2w^3/(3w^2-1).
152 A Q2 Newton Square: s'=4s^3/(3s-1)^2, s=w^2.
153 A Gram Tricorn: z'=conj(z)^2+c+lambda*z*(G2(z)-1), with
    G2=(12375-41525z)/(12375-53900z+31724z^2). Two-level Jacobi model.
154 A Borel Sheet Newton: y'=y(40-18y^2)/(35-15y^2).
155 A Borel Square Quotient: xi'=((1+4xi)((11-36xi)/(10-30xi))^2-1)/4.
    154-155 use the isolated singular part of the amplitude-linear Borel data;
    they do not iterate the full Borel transform.
156 A Jet Cantor Repeller: H=(2/3)z(z^2+exp(z^2)-1)/(1-z^2), F=32+H;
    finite survival in |z|<=1.5. Key 2 selects deep zoom near +1.
157 A Jet Newton: Newton map of H, using its meromorphic continuation.
158 A Jet Newton Square: exact square-plane quotient of 157; x=z^2.
159 A Schwarzian Orbit Trap: Q2 Halley orbit colored by finite proximity to
    the critical points +/-i/sqrt(6). It is not proof of a limiting set.

All new maps are CPU rendered; only mode 148 lambda=1 reproduces the chosen
A-jet Jacobi numbers. Numerical flags are cutoff-dependent. Some views use
phase bins rather than unique root IDs. Right-click and report data reflect
finite classifications. FIX1's Windows macro-safe comparison identifiers remain.

VALIDATION: portable tests may be run independently. Native Windows compilation,
interactive behavior, and GPU hardware execution require the target machine.
