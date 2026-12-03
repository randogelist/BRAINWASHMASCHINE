FRAKTALFAKTUR -- 20 IDENTITY-INSPIRED PORTRAITS (277-296)

Twenty entries append to the existing 276. Candidates run on CPU; the prior
GPU-resident circular frame cache and its bounded parallel CPU prerender are
available for slider circles. No GPU iteration shader is added for these modes.
The old experimental live GPU path remains limited to its original candidates.

COMMON DATA
K=16, q=exp(-1), b_k(t)=q^k*(1-exp(-t*k*k))/k^2,
D_t(u)=sum b_k(t)*cos(2*pi*k*u). Coordinates are modulo 1.
H_f(x,y)=(x+f(y),y), V_g(x,y)=(x,y+g(x)).
The heat-time slider t is in [0.1,2.5].

277-286: TEN FINITE-TIME DIAGNOSTICS OF ONE EQUAL-KICK MAP
F=V_(gamma D_t) o H_(gamma D_t). These entries color finite quantities along
F-orbits; they are ten different observables, not ten new transport maps.
Controls are detuning or gamma, t, and an optical log2 detail-gain slider.
For 277-280, gamma=gamma_m(t)+detuning, m=3,4,5,6, where gamma_m is obtained
by locating a simple zero r of D_t and 2*sin(pi/m)/abs(D'_t(r)). The default
detuning is zero. This is a LINEAR resonance, not a claim of nonlinear period-m
orbits. The displayed slider reports both detuning and the resulting gamma.

277-280 Return-3/4/5/6: minimum torus separation of F^(n+m)p and F^n p over
    a bounded orbit window. The minimum is a finite near-return diagnostic.
281 Return-2 Nonfixed: same with m=2, filtering steps whose one-step movement
    is at most 1e-5. This is not a proof of prime period 2.
282 Period-2 Residual: orbit minimum of distance to an integer of
    h(y)=f(y)+f(y-f(y)).
283 Period-2 Degeneracy: a joint residual of dist(h,Z) and bounded h'.
284 Period-2 Trace Factor: joint residual of dist(h,Z) and
    (a+c)^2-a^2*c^2, with a=f'(y), c=f'(y-f(y)). This factor equals
    2-tr(DF^2) at the symmetry point (-y,y) ONLY when h(y) is an integer.
    Entries 282-284 sample h using orbit y; the corresponding symmetry point
    (-y,y) need not be the actual current orbit point.
285 Reversing-Line Trap: minimum torus distance to x+y=0 modulo 1.
286 Stretch Gap: finite-time [log sigma_max(DF^N)-log ||DF^N (1,0)||]/N;
    a common matrix rescaling controls overflow and ill-conditioned cases
    are numerical cutoffs. Colors are bounded optical transforms.

287-296: TEN HEAT/GRAM/PARABOLIC TRANSPORT MAPS
Controls: independent gamma, delta, and heat time t. Define
Q_t=2D_t-D_(2t), evaluated with positive coefficients q^k(1-exp(-t*k^2))^2/k^2.
G_t is D_(t+1)-(<D_t,D_(t+1)>/<D_t,D_t>)*D_t, rescaled to the L2 norm of D_t.
P_t(u)=sum b_k(t)^2*sin^2(pi*k*u)/(0.5*sum b_k(t)^2); its torus mean is 1.
Each composition below is area preserving. Compositions act right to left.

287 Heat Cocycle Cross: V_(delta Q) o H_(gamma D).
288 Heat Cocycle Commutator: H_(gamma D) o V_(delta Q) o H_(-gamma D) o V_(-delta Q).
289 Heat Cocycle Harmonic: V_(delta Q(2x+1/8)) o H_(gamma D).
290 Orthogonal Heat Cross: V_(delta G) o H_(gamma D).
291 Orthogonal Heat Commutator: H_(gamma D) o V_(delta G) o H_(-gamma D) o V_(-delta G).
292 Orthogonal Heat Diagonal: (X,Y)=(x,y)+gamma*(1,-1)*D(x+y),
    then (x',y')=(X,Y)-delta*(1,1)*G(X-Y).
293 Parabolic Correlation Cross: V_(delta P) o H_(gamma P).
294 Parabolic Mixed Heat: V_(delta P) o H_(gamma D).
295 Parabolic Correlation Commutator: H_(gamma P) o V_(delta P) o H_(-gamma P) o V_(-delta P).
296 Parabolic Correlation Harmonic: V_(delta P(2x+1/8)) o H_(gamma P).

For 293 and 295 the origin is a parabolic fixed point. This is not asserted
for 294 or 296. Maps 287-296 use bounded coloring of finite-time tangent
growth for a single initial direction; it is not the maximal singular-value
FTLE, a theorem of chaos, or evidence of fractality. Exact interval error
certification is not provided; unresolved numeric values are cutoffs.

All twenty are synthetic numerical visualizations inspired by finite Fourier
shear identities, not solutions, counterexamples, or proofs for the NSE.
Use run.cmd in Windows. Native Win32, GPU, audio, and performance remain
unverified here; see VALIDATION_IDENTITY_TWENTY.txt for portable test scope.
