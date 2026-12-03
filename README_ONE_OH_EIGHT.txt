FRAKTALFAKTUR: TWENTY NEW DYNAMICS, 108 CATALOGUE ENTRIES

This native Windows C++ package extends the Structural Eighty-Eight edition.
The previous 88 entries remain; the twenty additions are numbered 89-108.
Their finite numerical images are explorations, not proofs of RH, zeta(5)
irrationality, or any infinite-dimensional spectral claim.

WINDOWS

Extract the full archive and call run.cmd in Windows CMD. It uses an existing
x64 MinGW-w64 compiler and runs bundled self-tests. FRAKTAL_CXX can specify
the compiler executable. Read build.log on failure. Python is not required.
Tab opens the catalogue. Wheel zooms, drag pans, P changes palette, H opens
help, and S saves an image. The twenty additions use parallel CPU rendering;
older GPU-capable modes remain available. Parameter sliders are enabled only
where the selected model uses them. In the definitions below the pixel is
the initial z, unless otherwise stated. Finite cutoff, pole, convergence and
field colors are numerical classifications, not certified invariant sets.

89. Burning Ship parameter: w=pixel, z0=0,
    z'=(|Re(z)|+i*|Im(z)|)^2+w.
90. Exponential Julia: z'=exp(lambda*z)+c.
91. Trigonometric Newton: z'=z-(sin(z)-c)/cos(z).
92. Chebyshev quotient: z'=(4z^3-3z+lambda)/(2z^2-1)+c.
93. Rational-function Newton: f=(z^3-1)/(z^3-c);
    z'=z-((z^3-1)*(z^3-c))/(3z^2*(1-c)). Original-function singularities
    are marked separately, even where a simplified expression is removable.

94. Coupled two-variable Newton for F=(z^2+w^2-1, 2zw-c), initial w=.1+.2i;
    lambda damps the simultaneous Newton update and roots are colored.
95. Four-node diffusive quadratic lattice: each u_j starts at
    (pixel,0,0.2i,-0.2i) and updates simultaneously by
    u_j'=(1-lambda)*u_j^2+(lambda/2)*(u_(j-1)^2+u_(j+1)^2)+c, indices mod 4.
96. Binary orbit fingerprint: z'=z^2+c and h'=h/2+[Re(z)>=0]/2, h0=0;
    the surviving finite orbit's h is displayed as a field. It is not a
    claimed digit sequence of zeta(5) or an irrationality criterion.
97. Multiplicative resonance: (z',w')=(z*w+c,z+w+lambda), w0=0.
98. Hyperbolic-addition coupling: z'=(z+w+c)/(1+z*w),
    w'=(w+z^2)/(1+lambda*z*w), w0=0.

99. Jacobi logdet force: z'=z+c-lambda*(1/(z+sqrt(2))+1/z+1/(z-sqrt(2))).
100. Cayley quadratic CP1: z'=(z^2+lambda*z+c-i)/(z^2+lambda*z+c+i),
     using homogeneous coordinates where infinity is valid.
101. Decimation pole: z'=z^2-2+c+lambda/(z-1).
102. Gram Aberth four roots: simultaneous damped Aberth iteration of
     P(z)=35z^4-30z^2+3 from pixel+c shifted by 0.8, 0.8i, -0.8, -0.8i;
     damping is 1+lambda. Permutation colors indicate numerical ordering.
103. SL2 square renormalization: T0=[[E-lambda,-1],[1,0]], E=pixel,
     A=[[1,c],[0,1]], T'=A*T^2. Matrix norm threshold colors are finite.

104. Forbidden-adjacent ternary dust: inverse ternary digits 0 and 2 in
     each coordinate, rejecting two adjacent upper-third digits.
105. Paperfolding quadratic forcing: z'=z^2+c+lambda*s_n*z; s_n is +1 if
     the odd part of n+1 is 1 mod 4 and -1 otherwise.
106. Stern feedback quadratic: Stern a0=0,a1=1, r_n=a_n/(a_n+a_(n+1));
     z'=z^2+c+lambda*r_n*conj(z).
107. Prime-word switching: if n+1 is prime, z'=z^2+c; otherwise
     z'=conj(z)^2+c+lambda. The finite prime table covers the iteration cap.
108. Complex Farey map: z'=z/(1-z) when Re(z)<=1/2, otherwise
     z'=(1-z)/z. The color is a finite itinerary field for nonterminated
     orbits, with numerical denominator and magnitude termination guards.

DEFAULTS

89: parameter pixel w; c and lambda unused. 90: c=-1+0.2i, lambda=1.
91: c=.2+.1i. 92: c=-.5+.25i, lambda=.25. 93: c=.2+.1i.
94: c=.2+.1i, lambda=1. 95: c=.2+.1i, lambda=.25.
96: c=-.5+.25i, lambda unused. 97: c=-.05, lambda=.25.
98: c=.2+.1i, lambda=.25. 99: c=-.5+.25i, lambda=.30.
100-101: c=.2+.35i, lambda=.30.
102: c=.2+.35i, lambda=0. 103: c=.2+.35i, lambda=.30.
104: c and lambda unused. 105-107: c=-.5+.25i, lambda=.25.
108: c and lambda unused. Defaults can be changed where controls are active.

VALIDATION STATUS

Older logs in this archive are historical and refer to earlier editions.
This edition has not been built or run on Windows, and its bundled self-tests,
GUI and hardware GPU execution have not been verified by the preparer.
