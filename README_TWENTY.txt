FRAKTALFAKTUR: TWENTY ADDITIONAL STRUCTURAL CANDIDATES

This package extends the earlier Structural Six edition. The previous 48
catalogue entries remain; the twenty new entries are numbered 49-68. Each
definition below is a finite numerical dynamical system for visualization,
not a certificate for RH, zeta(5), or an infinite spectral problem.

WINDOWS

Extract the full archive and run run.cmd in Windows CMD. The launcher builds
with an existing x64 MinGW-w64 C++ compiler and runs its bundled self-tests.
FRAKTAL_CXX may specify the compiler executable. Build and test results go
to build.log. The application and its build require no Python.

Tab opens the renderer catalogue. The mouse wheel zooms; dragging pans; P
changes the palette; H opens help; S saves an image. The twenty new modes use
the parallel CPU renderer. Historical GPU-capable modes remain available.
The c and lambda controls are enabled only where the selected formula uses
them. Unless otherwise stated the pixel is the initial complex state z_0.

49. McMullen reciprocal cubic:
    z' = z^3 + lambda/z^2 + c. The pole at zero is disabled if lambda=0.
50. Blaschke cubic pole:
    z' = z^2*(z-c)/(1-conj(c)*z) + lambda.
51. Reciprocal quartic Newton:
    z' = z-P(z)/P'(z), P(z)=z^4+c*z^2+1. Colors classify the four finite
    polynomial roots when numerical convergence is detected.
52. Cubic critical parameter portrait:
    w=pixel, z_0=sqrt(lambda), z'=z^3-3*lambda*z+w. Only this one of the
    two critical starts is tracked; this is a parameter portrait.
53. Rational cubic quotient:
    z'=(z^3+c)/(1+lambda*z^2).

54. Schur-Henon: (z',w')=(c+w-z^2,lambda*z), with w_0=0.
55. Coupled quadratic network:
    (z',w')=(z^2+c+lambda*w,w^2+c-lambda*z), with w_0=0.
56. Alternating degree: z'=z^2+c on even n, conj(z)^3+c on odd n.
57. Complex kicked rotor: p'=p-lambda*sin(z), z'=z+p', with p_0=c.
58. Complex Volterra: (z',w')=(z*exp(lambda*(1-w)),
    w*exp(lambda*(z-1))), with w_0=1+c.
    Both components of coupled maps update from the old state.

59. Thue-Morse transfer matrices: A=[[E-c,-1],[1,0]],
    B=[[E+c,-1],[1,0]], E=pixel; update (A,B)->(AB,BA).
60. Coupled cavity resolvents: (x',y')=(1/(c-lambda*y),1/(c-x^2)),
    with x_0=pixel,y_0=0. Singular denominators are marked numerically.
61. Projective two-pole resolvent: z'=c+lambda*z/(z^2-1), evolved in
    homogeneous projective coordinates. Infinity is a valid point.
62. Period-doubling transfer matrices: the matrices of 59 with
    (A,B)->(AB,AA).
63. Simultaneous Durand-Kerner iteration of z^3-0.5*z^2-2*z+0.5 with
    three coupled estimates seeded at pixel, pixel+0.6i and pixel-0.6i.
    Colors describe the observed finite ordering of approximate roots.

64. Sierpinski inverse: points in the equilateral triangle take the inverse
    branch z'=2z-vertex selected by a barycentric coordinate >=1/2; the
    central gap and outside of the triangle are classified as exits.
65. Four-corner Cantor inverse: z'=3z-2*(sign(Re z)+i*sign(Im z))
    within the square [-1,1]^2, with sign(0)=1 for the branch decision.
66. Golden Sturmian cubic: alpha=(sqrt(5)-1)/2 and
    b_n=floor((n+1)*alpha)-floor(n*alpha); z'=z^3+c+lambda*(2*b_n-1).
    The implemented binary sequence is evaluated in floating point.
67. State-switched cubic: z'=z^3+c when Re z>=0, otherwise conj(z)^3+c.
68. Gaussian continued fraction: u=1/z and
    z'=u-round(Re u)-i*round(Im u). A color represents a finite hash of the
    first 24 quotients; an approximately zero remainder is marked separately.

DEFAULTS AND LIMITATIONS

For entries 54-58 the baseline c=0.2+0.1i. Entries 60 and 61 use
c=0.2+0.05i and lambda=1 and 1.4 respectively. For the other new entries
where c is used, c=-0.5+0.25i; lambda defaults to 0.25 where used. Entry 52
uses its pixel as parameter w; entries 64, 65 and 68 use no c or lambda.

Escape/threshold colors, root proximity, image values, poles, phase bins and
iteration limits are numerical display decisions. In particular, do not
interpret the general cutoff as certified escape for the rational or coupled
systems. Some views are slices of a higher-dimensional or time-dependent
system and finite classifications need not survive increased precision or
iterations. No visual outcome is claimed before the user runs the program.

VALIDATION STATUS

Earlier test logs in this archive belong to earlier versions. This edition's
Windows compilation, GUI execution, hardware GPU execution and self-tests
have not been performed by the package preparer. On first launch run.cmd
requests the native Windows build and its bundled checks.
