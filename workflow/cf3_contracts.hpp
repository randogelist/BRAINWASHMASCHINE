#pragma once
/*
WORKFLOW[WF01..WF08] CLOWNFIESTA THIRD SET / 50 FINITE EXPLORATORY MAPS

k=1..50: display=391+k; driver=390+k; ID=extra_<driver>;
family=25; generation=373+k. Preserve the previous391 entries.
Base interfaces: A(F)=c+s F(z), N(F)=z-s(F(z)-c)/F'(z),
where c is complex, s is real in [-2,2]. Unless separately documented,
dynamic plane starts z0=pixel,c=selected; parameter plane starts z0=.37+.19i,
c=pixel. Numerical parameters are scene constants. Exact defaults and slider
domains are authoritative in src/cf3_a,b,c,d.hpp specs.

Sources and iterations are distinct: the branch motivates finite analytic
models; the iterations below do not establish an NSE solution, regularity,
physical interpretation, or fractality. CPU double calculates new maps. Existing
GPU-resident prerender playback remains capability- and budget-dependent; it is
not live GPU computation of these maps.

1..10: Phi(z)=(exp(z)-1-z)/z², Phi(0)=1/2.
 1 A(Phi(z)-Phi(-z))         2 A(Phi(z)+Phi(-z))
 3 A(Phi'(z))                4 A(Phi'/Phi)
 5 N(Phi')                   6 relaxed Halley for Phi-c
 7 A(z² Phi(z))              8 A(Phi(z)Phi(-z))
 9 A((Phi(z+t)-Phi(z))/t)   10 N(Phi(z)Phi(-z)).
 Auxiliary t in [.1,2] for9, otherwise disabled. Phi(0)=1/2,
 Phi'(0)=1/6 and Phi''(0)=1/12 are entire continuations; Taylor evaluation
 near zero avoids cancellation. Halley uses residual and correction checks.

11..20: six-factor q-clock. 0<q<1,
 f=product_(j=0..5)(1+q^j z)^(-1), a0=1,
 a_(k+1)=q^k a_k/(1-q^(k+1)), Pi_k=a_k z^k f.
 11 A(Pi3)                   12 A(Pi3/(1+Pi2))
 13 A(Pi1²-Pi0 Pi2)         14 A(Pi1 Pi3)
 15 A(z² f(qz))             16 N(Pi1)
 17 N(Pi3)                  18 A((f(q²z)/f(z)-1)/z)
 19 A(Pi2 Pi3/(1+Pi1²))    20 A(Pi1(z)Pi1(-z)).
 q in [.2,.8], default .5. Candidate18 uses the removable z=0 limit
 1+q-q^6-q^7, but retains the original clock product exclusions.

21..30: m_k(z)=sum_(lambda in {1,4,9}) lambda^k exp(-t lambda z),
 m_k'=-t m_(k+1); auxiliary t in [.1,2].
 21 A(m0)                   22 A(m1/m0)
 23 A((m0 m3-m1 m2)/m0²)  24 A(m0 m4-m2²)
 25 A((m1 m3-m2²)/m1²)    26 N(m0)
 27 N(m1/m0)               28 relaxed Halley for m0-c
 29 A(det[m_(i+j)]_(i,j=0..2)/14400) = A(exp(-14 t z))
 30 A(m0(z)m0(2z)-m0(3z)).
 Finite Gram identities allow numerically stable pairwise sums. Denominator
 zeros remain excluded; candidate29 identity uses exactly the three specified
 frequencies and equal unit weights.

31..50: H=e^tau cos z+.3 e^(4tau) cos(2z),
 R_r=(z²+r)/(1+r z²), rho=-.25,
 D=1+sqrt(1+z²)-sqrt(4+z²), K_t=exp(-tD).
 31 A(H²)                   32 A(H'''/H')
 33 A(H H''/(H')²)         34 A((H'/H)²)
 35 (z',w')=(c+s(H'(z)-H'(w)),z)
 36 A(R_r R_rho)            37 A(R_r/R_rho)
 38 A(R_r+R_rho)            39 A(R_r R_r')
 40 (z',w')=(c+s R_r(z)R_r(w),z)
 41 A(D²)                   42 A(D/(1+D))
 43 A(zD)                   44 A(D exp(-tD))
 45 (z',w')=(c+s K_t(z)K_t(w),z)
 46 A(Phi³)                 47 A(z Phi)
 48 A(Phi/(1+z²))          49 A(Phi(z+1)/Phi(z))
 50 (z',w')=(c+s(Phi(z)+Phi(w)),z).
 tau in [-.5,.5], r in [.1,.8], t in [.1,2] for modes using them;
 inactive aux slots are disabled. Principal sqrt branches are used for D;
 poles, branch cuts, overflow, and finite iterations are numerical events.
 For35,40,45,50 memory starts w0=0 per pixel/frame and the map updates both
 components simultaneously; recurrence diagnostics compare the full state.

Keep metadata, views, sliders, audio target eligibility and circle mapping in
sync. Preserve compile flags, precision gates, CPU worker partitioning and cache
contracts. Existing legacy z-only orbit overlays must not misrepresent memory.
Tests: cf3_a_tests,cf3_b_tests,cf3_c_tests,cf3_d_tests,cf3_control_tests;
frk_extra_tests aggregates all36 downstream suites. workflow_check.cmd is an
independent structural gate and does not establish mathematical correctness.
*/
