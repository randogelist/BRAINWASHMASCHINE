FRAKTALFAKTUR: TWENTY ADDITIONAL DYNAMICS, 88 TOTAL

This package extends the earlier Structural Twenty edition. Its prior 68
catalogue entries remain and the new entries are numbered 69-88. The images
are finite numerical dynamical experiments; they are not certificates of RH,
zeta(5) irrationality or an infinite spectral statement.

WINDOWS

Extract the complete archive and call run.cmd in Windows CMD. The launcher
builds with an existing x64 MinGW-w64 C++ compiler and runs its bundled
self-tests. FRAKTAL_CXX may specify the compiler executable. Build and test
details go to build.log. The application and build do not need Python.

Tab opens the catalogue; wheel zooms, drag pans, P changes palette, H opens
help, and S saves an image. The twenty additions run on the parallel CPU path.
The older GPU-capable engine modes remain in the catalogue. Sliders are active
only when the selected system uses their parameters. A pixel supplies the
initial complex state unless the definition specifies a parameter portrait.

69. Magnet seeded parameter. Pixel w is the parameter, z0=0, and
    z'=[(z^2+w-1)/(2z+w-2)]^2. Near-zero denominators are marked singular.
70. Cubic secant basins. P(z)=z^3-1; start u=pixel and v=pixel+c, then
    (u',v')=(v, v-P(v)*(v-u)/(P(v)-P(u))). Colors identify approximate roots.
71. Reciprocal switch. g=z^2+c; z'=g for |z|<=1 and z'=lambda/g outside.
72. Logistic-driven Julia. (z',w')=(z^2+w,(2.8+0.5*lambda)*w*(1-w)), w0=c.
73. Cosine Julia. z'=lambda*cos(z)+c.

74. Cubic Duffing delay. (x',y')=((2-lambda)*x-x^3-y+c,x), with y0=0.
75. Cyclic triad. x'=x^2+c+lambda*(y-z), y'=y^2+c+lambda*(z-x),
    z'=z^2+c+lambda*(x-y). Start x=pixel, y=0, z=0.2i.
76. Coupled moving poles. x'=(x^2+c)/(1+lambda*y^2),
    y'=(y^2+c)/(1+lambda*x^2), x0=pixel,y0=0.
77. Adaptive phase memory. z'=exp(i*theta)*(z^2+c),
    theta'=remainder(theta+lambda*Re(z),2*pi), theta0=0.
78. Alternating exponential/sine. Even n: z'=exp(lambda*z)+c;
    odd n: z'=sin(z)+c.
    Each coupled recurrence updates all new states from the old state.

79. Parabolic reciprocal CP1. z'=z+c+lambda/z, in homogeneous coordinates.
80. Triangle spectral cubic. z'=(z^3-(2+lambda^2)*z-2*lambda)/2+c;
    the cubic is the characteristic polynomial of the real-symmetric
    triangle matrix [[0,1,lambda],[1,0,1],[lambda,1,0]].
81. Dyson feedback CP1. z'=1/(c-z-lambda*z^2), in homogeneous coordinates.
    Infinity is a valid projective point in 79 and 81.
82. Bilinear Rayleigh iteration. Start v=(1,pixel), sigma=c. Let
    J=[[0,1],[1,1]] and replace v by a normalized adjugate(J-sigma*I)*v;
    sigma'=(1-lambda)*sigma+lambda*(v^T J v)/(v^T v). The update uses the
    new vector in the quotient. This is bilinear, not Hermitian, Rayleigh.
83. Rudin-Shapiro SL2 cocycle. Starting with I, left-multiply transfer matrices
    [[pixel+(b_n?c:-c),-1],[1,0]], where b_n is the parity of overlapping
    adjacent 11 pairs in the binary expansion of n. Matrices are normalized
    and scale accumulation supplies the finite growth classification.

84. Sierpinski carpet inverse. In [0,1]^2 select ternary digit squares,
    remove the center square, and map each retained square back to [0,1]^2.
    On shared boundaries the larger digit is chosen; boundaries can therefore
    be classified differently from exact set membership.
85. Gaussian rotated ternary IFS. For the nearest center among 0,1,i, use
    the corresponding inverse of iz/4, 1-z/4, or i-iz/4. The finite disk
    cutoff is |z|>3/2; numerical nearest-branch choices govern the picture.
86. Rudin-Shapiro driven cubic. z'=z^3+c+lambda*(-1)^b_n with b_n from 83.
87. Mobius-driven mixed Julia. z'=z^2+c+lambda*mu(n+1)*conj(z), with a
    finite precomputed Mobius table and n=0 on the first iteration.
88. Dyadic-valuation Julia. z'=z^2+c+lambda*2^(-v2(n+1))*conj(z), n>=0.

DEFAULT PARAMETERS

69: parameter pixel w, no c or lambda controls. 70: c=0.3+0.1i.
71: c=-0.5+0.25i, lambda=0.5. 72: c=0.3+0.1i, lambda=0.25.
73: c=-0.5+0.25i, lambda=0.75. 74: c=0, lambda=1.
75-77: c=0.2+0.1i, lambda=0.25. 78: c=0.2+0.1i, lambda=1.
79-82: c=0.2+0.35i, lambda=0.3. 83: c=0.2+0.35i; lambda unused.
84-85: no c or lambda. 86-88: c=-0.5+0.25i, lambda=0.25.

VALIDATION AND INTERPRETATION

Threshold colors, roots, phase bins, symbolic boundaries, poles and iteration
limits are finite floating-point display decisions. A threshold crossing is
not generally certified escape, especially for coupled and rational systems.
Some portraits project higher-dimensional or time-dependent state spaces.
Earlier logs refer to older versions. This edition's Windows compilation,
bundled self-tests, GUI and hardware GPU execution have not been run here.
