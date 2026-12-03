#pragma once
/*
WORKFLOW[WF01..WF08] CLOWNFIESTA ROUND2 / 30 EXPLORATORY FINITE MAPS
New k=1..30: display=361+k; driver=360+k; family=25;
generation=343+k; ID=extra_<driver>. Existing361 entries are preserved.

A_F(z)=c+s F(z); N_F(z)=z-s(F(z)-c)/F'(z). s is real.
Dynamic plane: z0=pixel,c=selected. Parameter plane: z0=.37+.19i,
c=pixel. Candidate16 is dynamic-plane only, c is unused. Stateful 25,30
start w0=0 independently per pixel and prerender frame; convergence requires
complete state. New maps use CPU double evaluation, not live GPU computation.
Existing frame-cache/GPU presentation paths remain capability-dependent.
All singularities require explicit guards; numerical stop labels do not prove
fractal structure, NSE regularity, or any analytic theorem.

I: H_t(z)=(1-exp(-tz))/z continued at0 by t; H_t'(0)=-t²/2.
  1 A_(H_t²-H_2t); 2 A_(H_t(z)-H_t(-z));
  3 A_(H_t(z)H_t(-z)); 4 A_(H_t'/H_t); 5 N_Ht.
  Auxiliary t in [.1,2]. Cancellation near0 needs a stable entire series.
II: 0<q<1, f_N=product_{j=0}^{N-1}(1+q^j z)^(-1), N=6;
  a0=1, a_(k+1)=q^k a_k/(1-q^(k+1)), Pi_k=a_k z^k f_N.
  6 A_(f_N(qz)/f_N(z)); 7 A_(z f_N'/f_N); 8 N_Pi2;
  9 A_(Pi1 Pi2); 10 A_(Pi2/(1+Pi1)).
  Auxiliary q in [.2,.8]. Preserve original product-domain exclusions for6.
III: m_k=sum_{lambda in {1,4,9}} lambda^k exp(-lambda z).
  11 A_(m0 m2-m1²); 12 A_(m1 m3-m2²);
  13 A_((m0 m2-m1²)/m0²); 14 N_(m0 m2-m1²);
  15 A_(m2/m1-m1/m0). Auxiliary disabled.
IV: H=e^tau cos z+.3 e^(4tau) cos(2z), tau in [-.5,.5].
  16 z+s H''/H' (c unused, dynamic only); 17 c+s H''/H';
  18 A_((H''/H')²); 19 N_(H'); 20 N_((H')²).
  The simple-zero flow identity motivates these maps; pixels do not imply a
  solution on the original simple-zero locus. H' and Newton denominators are
  excluded where zero, including 0/0 points.
V: R_r(z)=(z²+r)/(1+r z²), r auxiliary in [-.9,.9],
   except 24 uses r in [0,.9] to retain r!=rho=-.25.
  21 N_Rr; 22 A_(Rr+1/Rr); 23 A_Rr';
  24 c+s(R_r(R_rho(z))-R_rho(R_r(z))), rho=-.25 fixed;
  25 (z',w')=(c+s(R_r(z)-R_r(w)),z), w0=0.
  All nested rational denominators remain guarded.
VI: D(z)=1+sqrt(1+z²)-sqrt(4+z²), K_t=exp(-tD).
  Principal square roots; t auxiliary in [.1,2] for 27,28,30;
  auxiliary disabled for 26 and 29.
  26 A_D; 27 A_Kt; 28 A_(1-Kt); 29 N_(D');
  30 (z',w')=(c+s(K_t(z)-K_t(w)),z), w0=0.
  Principal square roots are discontinuous on their branch cuts; derivative
  branch points require explicit guards, including at 1+z²=0 or 4+z²=0.
  D comes from the real Poisson transported-product angular defect, then is
  complexified for these numerical maps. This does not identify an NSE orbit.

Implementation sources cf2_a.hpp, cf2_b.hpp, cf2_c.hpp, cf2_thirty.hpp.
Specs in each source own authoritative defaults, enable flags and exact domain.
Self-tests cf2_a_tests, cf2_b_tests, cf2_c_tests, cf2_control_tests.
Run workflow_check.cmd and build.cmd on Windows for real native admission.
*/
