FRAKTALFAKTUR -- 48 FURTHER A-DERIVED FRACTAL CANDIDATES

CATALOGUE: entries 191-238 add the 48 requested map families. Entries 1-190
remain available. The new iterations are engineered complex dynamical systems;
iteration count is not NSE physical time. Images are finite numerical
portraits, not proofs of fractality, regularity, blow-up, or formal closure.

CONTROLS: Tab catalogue; left-drag pan; wheel zoom; H help; P palette; R reset;
1-4 presets; S bitmap; Ctrl+S / Ctrl+O save/load. In dual-plane modes J selects
the initial-state plane and C/B the parameter plane. Presets 1 and 2 select
the default and opposite planes respectively. Right-click in a c-plane selects
c and opens its initial-state plane. In complex chi/m parameter planes,
right-click inspects the orbit; a complex pixel is not silently reduced to a
real slider value. Sliders are enabled and labeled for each mode's parameters.

NUMERICAL LIMITS: The Borel, spectral, heat and gamma modes use finite complex
quadrature, special-function approximations, or finite series. Two-rule
agreement, cancellation tests and analytic-tail estimates are numerical
checks, not general interval certificates. Branch cuts and near-singular or
unreliable evaluations stop with an indeterminate/cutoff classification. A
finite cutoff or escape-like color does not prove divergence or a true pole.
Some modes use a secondary state and color a finite orbit statistic; zoom and
iteration can expose more structure. Special-function modes can be slower.

BACKEND: all 48 new modes use the existing multithreaded CPU engine and
progressive previews. Existing GPU-capable modes and shader cache are retained.
Native Windows compilation, GUI interaction and D3D execution require testing
on the target machine. The runner performs its native self-tests there.


NEW MODE CATALOGUE:
191  A Vorticity Shell Newton
    Newton: -2z^4-7z^3-5z^2+13z+25
192  A Pressure Pencil Newton
    Newton: L_chi; parameter plane pixel=complex chi
    Planes: initial state + complex model parameter.
193  A Pressure Strain Angles
    c+lambda*chi_Q(T(z)) or chi_D(T(z))
    Planes: initial state + complex c.
    Adjustable Angle: 0=pressure, 1=collision in [0, 1], default 0 (integer).
194  A Strain Collision Newton
    Newton: G_chi; parameter plane pixel=complex chi
    Planes: initial state + complex model parameter.
195  A Projected Triad
    c+lambda*z^2*(z^2+3)/(z^2+5)
    Planes: initial state + complex c.
196  A Triad Direction
    c-lambda*(3z^2+5)/(2z(z^2+3))
    Planes: initial state + complex c.
197  A Pressure Ratio
    c+2lambda/(z^2+3)
    Planes: initial state + complex c.
198  A Transverse Coherence
    c+lambda*z^2/((z^2+w^2)(1+w^2))
    Planes: initial state + complex c.
    Adjustable Gram w in [0.1, 2], default 1.
199  A Heat Time Jet Newton
    Newton: exact finite linear heat jet P_N
    Adjustable Jet order N in [2, 8], default 4 (integer).
200  A Jet Root-Unity Filter
    c+lambda*z^2*D_d(z); roots of unity filter
    Planes: initial state + complex c.
    Adjustable Symmetry d in [2, 8], default 3 (integer).
201  A Jet Switch
    c+lambda*z^2*P_N(z/65568); N=clip(floor(Re(1/z)))
    Planes: initial state + complex c.
    Adjustable Truncation max M in [2, 40], default 16 (integer).
202  A Full Borel Product
    c+lambda*(e^2/4)*(K(z)^2-(1-6z)^2/(1+4z)^7)
    Planes: initial state + complex c.
203  A Stokes Newton
    N(z)=(84z^2-18z-1)/(20(3z-1))
204  A Defect Cut
    c+lambda*int_0^1 t*exp(1-t)/(1-z*t) dt
    Planes: initial state + complex c.
205  A Heat Gradient
    c+lambda*(4+5z)/((1+z)^(5/2)*V(z))
    Planes: initial state + complex c.
206  A Heat Pade
    c+lambda*z^2*(49375+77000z-12037z^2)/(49375+126375z+70098z^2)
    Planes: initial state + complex c.
207  A Mellin Ratio
    c+lambda*z*Gamma(1-z,1)/(4*(3/2-z)*Gamma(2-z,1))
    Planes: initial state + complex c.
208  A Toda Beta2
    c+lambda*(D3(z)*A(z)/D2(z)^2)/beta2(0)
    Planes: initial state + complex c.
209  A Toda Cosh
    c+lambda/(cosh(z)+a*sinh(z))^2
    Planes: initial state + complex c.
210  A Conic Memory
    (X,Y)->(Y,c+lambda*(1-Y)/((1-Y)^2-X))
    Planes: initial state + complex c.
    Adjustable Initial Y in [-2, 2], default 0.2.
211  A Jacobian Cubic
    Newton of (u+1)(u^2-u-2+2m)
    Planes: initial state + complex model parameter.
212  A Vorticity Sextic
    Newton of vorticity-strength sextic
213  A Stretch Quartic
    Newton of 2s^4+11s^3+25s^2+23s-5
214  A Laplacian Cubic
    Newton of 2s^3+5s^2+s-6
215  A Axial-Angle Newton
    Newton of axial-velocity zero pencil
    Planes: initial state + complex model parameter.
    Adjustable angle chi in [0, 1], default 0.3.
216  A Energy Angle
    c+lambda[1+A^2/(B(B-2A))]
    Planes: initial state + complex c.
217  A Erfc Reciprocal
    c+lambda exp(-2z) erfc(1-z/2)/erfc(1+z/2)
    Planes: initial state + complex c.
218  A Fourier Riccati
    Euler(R,H), s0 fixed; pixel R, c=H0
    Adjustable Fourier s0 in [0.1, 4], default 1.
219  A Triad Direction
    c-lambda*((1+2h)z^2+B)/((h+1)z(z^2+h^2+2))
    Planes: initial state + complex c.
    Adjustable triad h in [-2, 2], default 0.6.
220  A Jet-Index Newton
    Newton of e Gamma(z+1,1)/Gamma(z+1)
221  A Full Resolvent
    c+lambda int rho(x)/(1-zx) dx
    Planes: initial state + complex c.
222  A Heat Schwarzian
    c+lambda (25/6636) S(A)(z/25)
    Planes: initial state + complex c.
223  A Jet Mirror
    c+lambda (cosh z-1)/(z+sinh z)
    Planes: initial state + complex c.
224  A Stokes Log Jump
    c+20 lambda (3z-1)/((1-6z)(1+4z))
    Planes: initial state + complex c.
225  A Borel Sheet Newton
    Newton of (1-8z+z^2)(1-z)^5/(1+z)^7
226  A Factorial Section
    Newton of 48+60z+64z^2+65z^3
227  A Radial Maximum Newton
    N[P], P=(z^2+2z-1)(z^2+3z+5)
228  A Axial Velocity Newton
    N[x] of -4 exp(-x^2)(x^2+2)/(x^2+1)^2
229  A Strain Vorticity Ratio
    z_next=c+lambda*(-(5-2T)/(3-2T(1-2chi)))
    Planes: initial state + complex c.
    Adjustable chi in [0, 1], default 0.5.
230  A Coplanar Triad Five
    z_next=c+lambda*z*(z^2-1)^2/(z^2+2z+5)
    Planes: initial state + complex c.
231  A Jet Logarithmic
    z_next=c+lambda*(z/(1-exp(-z))-1)
    Planes: initial state + complex c.
232  A Jet Coth Lattice
    z_next=c+lambda*(z/2*coth(z/2)-1)
    Planes: initial state + complex c.
233  A Gamma Jet Cross Ratio
    z_next=c+lambda*E(z-1)E(z+1)/E(z)^2
    Planes: initial state + complex c.
234  A Second Borel Entire
    z_next=c+lambda*z*C(z), C=sum (-1)^n m_n z^n/(n!)^3
    Planes: initial state + complex c.
235  A Spectral Echo
    z_next=c+lambda*(125/99)*(A3(2z/25)-A3(z/25)^2)
    Planes: initial state + complex c.
236  A Christoffel Jet Newton
    N[K4], three positive Christoffel-weighted roots
237  A Three Node Memory
    dimensionless Euler R''=(3R-s1)R'-R^3+s1R^2-s2R+s3
238  A Moment Gamma Index
    z_next=c+lambda*(2e/(3sqrt(pi)))*4^z*Gamma(z+5/2)*Gamma(z+2,1)
    Planes: initial state + complex c.

SCOPE NOTES:
208 uses the fixed beta_2 determinant ratio, not arbitrary Toda index n.
225 has an attracting fixed point at xi=1 corresponding to infinite original
Borel coordinate; it is a chart-boundary feature, not a finite Borel root.
Finite spectral nodes, Pade approximations and truncated jets do not establish
zeros or singularities of the complete nonlinear NSE solution.
