#pragma once
// FRAKTALFAKTUR_RH_LAB_GPU v1.8 additive mathematical candidates, C++17.
// Standalone extension API: no modification or assumption about the base renderer.
// Driver IDs are stable 18..31 (base v1.8 has 18 existing drivers, IDs 0..17).
// All systems here are exploratory complex maps, not proofs of RH or Collatz.
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include "qqrh_hilbert_math.hpp"
#include "new_ten_math.hpp"
#include "structural_five.hpp"
#include "twenty_a.hpp"
#include "twenty_b.hpp"
#include "twenty_c.hpp"
#include "twenty_d.hpp"
#include "forty_a.hpp"
#include "forty_b.hpp"
#include "forty_c.hpp"
#include "forty_d.hpp"
#include "sixty_a.hpp"
#include "sixty_b.hpp"
#include "sixty_c.hpp"
#include "sixty_d.hpp"
#include "eighty_a.hpp"
#include "eighty_b.hpp"
#include "nse_b_maps.hpp"
#include "nse_d_new.hpp"
#include "feff_a_radial_maps.hpp"
#include "nse_a_transfer.hpp"
#include "feff_a_extra_maps.hpp"
#include "a_fourier_stream.hpp"
#include "feff_a_borel_mirror.hpp"
#include "a_thue_cantor.hpp"
#include "a_ten.hpp"
#include "borel_ten.hpp"
#include "a48_a.hpp"
#include "a48_b.hpp"
#include "a48_c.hpp"
#include "a48_d.hpp"
#include "gauge_new.hpp"
#include "nse_b_ten.hpp"
#include "nse_b_next.hpp"
#include "torus_cross_ten.hpp"
#include "id20_a.hpp"
#include "id20_b.hpp"
#include "broad_a.hpp"
#include "broad_b.hpp"
#include "a_dagger_evans_ten.hpp"
#include "clown_thirty.hpp"
#include "a_dagger_five.hpp"
#include "cf2_thirty.hpp"
#include "cf3_fifty.hpp"

namespace frk_extra {
using C = std::complex<double>;
constexpr double pi = 3.141592653589793238462643383279502884;
// WORKFLOW[WF01] Read workflow/worker_entry.hpp before editing registration ranges.
// Preserve legacy identity: driver=first_driver+index; family=25, generation=index+1.
// Reconcile names/algebra, src/frk_extra_catalogue.hpp::extra_catalogue,
// src/catalogue.hpp::builtins/read/load and src/amp_core.hpp::defaults/readView.
// Keep existing IDs and ordering stable; no unified descriptor registry is live here.
constexpr int first_driver = 18;
constexpr int gauge_count = 8;
constexpr int nse_b_ten_count = 10;
constexpr int nse_b_next_count = 10;
constexpr int torus_cross_count = 10;
constexpr int id20_count = 20;
constexpr int broad_count = 30 + clown_thirty::count + a_dagger_five::count + cf2_thirty::count + cf3_fifty::count;
constexpr int driver_count = 220 + gauge_count + nse_b_ten_count + nse_b_next_count + torus_cross_count + id20_count + broad_count;
constexpr int last_driver = first_driver + driver_count - 1;
inline constexpr const a48_common::Spec& id20_spec(int i) { return i<10 ? id20_a::specs[i] : id20_b::specs[i-10]; }
inline constexpr const a48_common::Spec& broad_spec(int i) {
  return i<0 || i>=broad_count ? throw std::out_of_range("Broad candidate index") :
         i<10 ? broad_a::specs[i] : i<20 ? broad_b::specs[i-10] :
         i<30 ? a_dagger_evans_ten::specs[i-20] :
         i<60 ? clown_thirty::spec(i-30) : i<65 ? a_dagger_five::specs[i-60] :
         i<95 ? cf2_thirty::spec(i-65) : cf3_fifty::spec(i-95);
}
inline constexpr double broad_strength_lo(int i) {
  return i>=65 ? -2. : i>=60 ? 0. : i>=30 ? clown_thirty::parameterStrengthLo(i-30) : i>=20 ? 0. : -2.;
}
inline constexpr double broad_strength_hi(int i) {
  return i>=65 ? 2. : i>=60 ? .5 : i>=30 ? clown_thirty::parameterStrengthHi(i-30) : i>=20 ? .5 : 2.;
}
inline constexpr const char* broad_strength_name(int i) {
  return i>=65 ? "Map strength" : i>=60 ? "lambda scan" : i>=30 ? clown_thirty::parameterStrengthName(i-30) : i>=20 ? "lambda scan" : "Map strength";
}
static_assert(broad_count==145 && driver_count==423 && last_driver==440,
              "CF3 append preserves drivers 18..390 and adds 391..440");
inline constexpr const a48_common::Spec& a48_spec(int i) {
  return i<10 ? a48_a::specs[i] : i<20 ? a48_b::specs[i-10] :
         i<36 ? a48_c::specs[i-20] : a48_d::specs[i-36];
}
inline constexpr bool a48_dual(int i){return a48_spec(i).dual;}
inline constexpr bool a48_uses_c(int i){return a48_spec(i).uses_c;}
inline constexpr bool a48_uses_lambda(int i){return a48_spec(i).uses_lambda;}
inline constexpr bool a48_uses_aux(int i){return a48_spec(i).uses_aux;}
// These three maps have stricter fixed evaluator limits or a larger mandatory
// root-search minimum, so a radius below 243 cannot change their result.
inline constexpr bool a48_uses_cutoff(int i){return i!=11 && i!=43 && i!=45;}
inline constexpr bool a48_aux_integer(int i){return a48_spec(i).aux_integer;}
inline constexpr const char* a48_aux_name(int i){return a48_spec(i).aux_name;}
inline constexpr double a48_aux_lo(int i){return a48_spec(i).aux_lo;}
inline constexpr double a48_aux_hi(int i){return a48_spec(i).aux_hi;}
inline constexpr double a48_default_aux(int i){return a48_spec(i).aux_default;}
inline constexpr C a48_default_c(int i){return C(a48_spec(i).c_real,a48_spec(i).c_imag);}
inline constexpr int a48_default_plane(int i){return a48_spec(i).default_plane;}
inline constexpr const a48_common::Spec& gauge_spec(int i){return gauge_new::specs[i];}
inline constexpr bool gauge_uses_lambda(int i){return gauge_spec(i).uses_lambda;}
inline constexpr const char* gauge_aux_name(int i){return gauge_spec(i).aux_name;}
inline constexpr double gauge_aux_lo(int i){return gauge_spec(i).aux_lo;}
inline constexpr double gauge_aux_hi(int i){return gauge_spec(i).aux_hi;}
inline constexpr double gauge_aux_default(int i){return gauge_spec(i).aux_default;}
inline constexpr double gauge_default_lambda(int i){return gauge_spec(i).lambda;}
static constexpr std::array<const char*, 172> base_names = {{
  "19 Cayley commutator", "20 Tricorn Cayley", "21 GP echo memory",
  "22 Spectral Newton web", "23 Halley quintic web",
  "24 Entire Collatz parity", "25 Dirichlet eta Newton",
  "26 Schwarzian pole web", "27 QQRH Hilbert overlap",
  "28 QQRH Hardy shift fractal", "29 QQRH angular kernel Newton",
  "30 QQRH projective metric", "31 QQRH overlap kernel Newton",
  "32 QQRH kernel feedback fractal",
  "33 Zeta5 moment resolvent", "34 Zeta5 moment tricorn",
  "35 Hankel determinant Newton", "36 Schur-Pade zeta5",
  "37 Euler product fractal", "38 Actual-xi jet Newton",
  "39 QQRH wedge fold", "40 Log-norm spectral poles",
  "41 Mobius arithmetic", "42 Binary fingerprint poles",
  "43 Fibonacci trace surface", "44 Projective sphere dynamics",
  "45 Reciprocal memory", "46 Thue-Morse driven tricorn",
  "47 Ktheta-Mo transfer", "48 Binary inverse IFS",
  "49 McMullen cubic reciprocal", "50 Blaschke cubic pole",
  "51 Reciprocal quartic Newton", "52 Cubic critical parameter",
  "53 Rational cubic quotient", "54 Schur-Henon",
  "55 Coupled quadratic network", "56 Alternating degree",
  "57 Complex kicked rotor", "58 Complex Volterra",
  "59 Thue-Morse transfer matrices", "60 Coupled cavity resolvents",
  "61 Projective two-pole resolvent", "62 Period-doubling transfer matrices",
  "63 Simultaneous Durand-Kerner", "64 Sierpinski inverse",
  "65 Four-corner Cantor inverse", "66 Golden Sturmian cubic",
  "67 State-switched cubic", "68 Gaussian continued fraction",
  "69 Magnet seeded parameter", "70 Cubic secant basins",
  "71 Reciprocal switch", "72 Logistic-driven Julia", "73 Cosine Julia",
  "74 Cubic Duffing delay", "75 Cyclic triad", "76 Coupled moving poles",
  "77 Adaptive phase memory", "78 Alternating exp/sine",
  "79 Parabolic reciprocal CP1", "80 Triangle spectral cubic",
  "81 Dyson feedback CP1", "82 Bilinear Rayleigh iteration",
  "83 Rudin-Shapiro SL2 cocycle", "84 Sierpinski carpet inverse",
  "85 Gaussian rotated ternary IFS", "86 Rudin-Shapiro driven cubic",
  "87 Mobius-driven mixed Julia", "88 Dyadic-valuation Julia",
  "89 Burning Ship parameter", "90 Exponential Julia",
  "91 Trigonometric Newton", "92 Chebyshev quotient",
  "93 Rational-function Newton", "94 Coupled two-variable Newton",
  "95 Four-node diffusive lattice", "96 Binary orbit fingerprint",
  "97 Multiplicative resonance", "98 Hyperbolic-addition coupling",
  "99 Jacobi logdet force", "100 Cayley quadratic CP1",
  "101 Decimation pole", "102 Gram Aberth four roots",
  "103 SL2 square renormalization", "104 Forbidden-adjacent ternary dust",
  "105 Paperfolding quadratic forcing", "106 Stern feedback quadratic",
  "107 Prime-word switching", "108 Complex Farey map",
  "109 Triple-Pole Quadrupole",
  "110 Antiholomorphic Pole Pair",
  "111 Cubic Critical Newton",
  "112 Second-Difference Memory",
  "113 Golden-Rotation Forcing",
  "114 Conjugate Multiplicative Coupling",
  "115 Alternating Logistic Quadratic",
  "116 Quartic Critical Parameter",
  "117 Entire Sine-Square Feedback",
  "118 Quadratic Composition Feedback",
  "119 Quaternion Slice",
  "120 Anti-Phoenix",
  "121 Lambert Newton",
  "122 Quartic Halley",
  "123 Bounded Fold Julia",
  "124 Vicsek Inverse",
  "125 Moving-Denominator Memory",
  "126 Chebyshev Spectral Poles",
  "127 Aitken Quadratic",
  "128 Reciprocal Quadratic",
  "129 B Spectral Cantor", "130 B Transported Cantor", "131 B Shear Newton", "132 B Jet Newton",
  "133 B Reciprocal Repeller", "134 B Viscous Reciprocal", "135 B Quotient Map", "136 Borel Jet Newton",
  "137 D Anisotropic Cantor", "138 D Cylindrical Section", "139 D Helical Slice", "140 D Similarity Newton", "141 D Three-Branch Dust", "142 D Cylindrical Projection", "143 D Helical Projection",
  "144 A Radial Newton", "145 A Reciprocal Newton", "146 A Halley Basins", "147 A Halley Square Quotient", "148 A Fibonacci Trace", "149 A Hamiltonian Kicks", "150 A Frozen Stream",
  "151 A Q2 Newton", "152 A Q2 Newton Square", "153 A Gram Tricorn", "154 A Borel Sheet Newton", "155 A Borel Square Quotient", "156 A Jet Repeller", "157 A Jet Newton", "158 A Jet Newton Square", "159 A Schwarzian Orbit Trap",
  "160 A Fourier Newton", "161 A Fourier Square Quotient", "162 A Stream Branch Newton", "163 A Stream Collision Parameter", "164 A Gram Density Newton", "165 A Gram Density Square", "166 A Borel Sheet Mirror", "167 A Borel Mirror Product", "168 A Thue-Morse Energy Trace", "169 A Thue-Morse Critical Plane", "170 A Discriminant Cantor",
  "171 A Jet Gradient", "172 A Profile Halley", "173 A Schwarzian Cantor", "174 A Stream Collision Newton", "175 A Fourier Log Slope", "176 A Three-Node Newton", "177 A Three-Node Cantor", "178 A Schur Cantor", "179 A Projective Symbol", "180 A Reciprocal Symbol",
  "181 A Jet Generator Newton", "182 A Borel Branch", "183 A Borel Fold", "184 A Spectral Cut", "185 A Heat Cumulant", "186 A Interpolation Circle", "187 A Majorant Newton", "188 A Envelope Essential", "189 A Jet Memory", "190 A Fourier Heat Filter"
}};
// WORKFLOW[WF01] Keep names and algebra indexed identically to extra_catalogue.
// For a future registry migration, derive all three views from one declaration;
// first demonstrate identical legacy labels, formulas, IDs and default views.
static constexpr auto names = []{
  std::array<const char*,driver_count> out{};
  for(int i=0;i<172;++i)out[i]=base_names[i];
  for(int i=0;i<48;++i)out[172+i]=a48_spec(i).label;
  for(int i=0;i<gauge_count;++i)out[220+i]=gauge_spec(i).label;
  for(int i=0;i<nse_b_ten_count;++i)out[228+i]=nse_b_ten::specs[i].label;
  for(int i=0;i<nse_b_next_count;++i)out[238+i]=nse_b_next::specs[i].label;
  for(int i=0;i<torus_cross_count;++i)out[248+i]=torus_cross_ten::specs[i].label;
  for(int i=0;i<id20_count;++i)out[258+i]=id20_spec(i).label;
  for(int i=0;i<broad_count;++i)out[278+i]=broad_spec(i).label;
  return out;
}();
static constexpr std::array<const char*,172> base_algebra = {{
  "M(z)=A B A^-1 B^-1(z); z_next=M(z)^2+c",
  "z_next=K(conj(z))^2+c+0.14*lambda*K(conj(z))",
  "z_next=z^2+c+lambda*(1+0.22i)*(z-z_previous)",
  "z_next=z-1/sum_j 1/(z-r_j); r_j=-(gamma_j/gamma_1)^2",
  "z_next=z-2*P(z)*P'(z)/(2*P'(z)^2-P(z)*P''(z)), P=z^5-1+0.30*lambda*z^2",
  "z_next=z/2+(z+1/2)*sin(pi*z/2)^2+lambda*sin(pi*z)/8",
  "z_next=z-eta9(z)/eta9'(z), eta9=sum_n=1..9 (-1)^(n-1)n^(-z)",
  "z_next=z^2+c+lambda*S(z^3-3z), S=(-4z^2-2)/(z^2-1)^2",
  "coherence=|<v,v(z)>|^2/(||v||^2*||v(z)||^2); v_n=b_n*R^n, n=0..12",
  "c_k=<B^k v,v>; A(z)=sum_(k=1..12) c_k*z^k/c_1; z_next=z^2+c-.35*A/A'",
  "F(x)=sum_(k=1..12) k*c_k*U_(k-1)(x)/sum k^2*c_k; z_next=z-F/F'",
  "g(z)=partial_z partial_conj(z) log K(z,z); K=sum v_n^2*|z|^(2n); color=g/(1+g)",
  "H(z)=<w(z),v>=sum v_n^2*z^n; z_next=z-H/H'; kernel-orthogonality basins",
  "H(z)=sum v_n^2*z^n; z_next=z^2+c-.35*H/H'; finite Hilbert kernel feedback",
  "R(z)=sum j^-5/(1-z/j), j=1..3; z_next=z^2+c+lambda*(R(z)-R(0))",
  "R(z)=sum j^-5/(1-z/j), j=1..3; z_next=conj(z)^2+c+lambda*(R(conj(z))-R(0))",
  "D=S0*S2-S1^2; Sk=sum j^(-5-k)/(1-z/j), j=1..4; z_next=z-D/D'",
  "G=1/[1-z/32-(781/248832)*z^2/(1-(5971/24992)*z)]; z_next=z^2+c+lambda*(G-1)",
  "E=prod_p(1-z*(2/p)^5)^-1, p=2,3,5; z_next=z^2+c+lambda*z*(E-1)",
  "Q(w)=Theta_6(200w), floating coefficients; w_next=w-Q/Q'",
  "z_next=z^2+c+lambda*max(0,(4*x^2-y^2)/(1+x^2+y^2))",
  "L=0.5*(1/(z-log(2))+1/(z-log(3))); z_next=z^2+c+lambda*L",
  "M=z-z^2-z^3-z^5+z^6; z_next=z^2+c+lambda*z*M",
  "B=1+z+z^3 (toy bits 110100); z_next=z^2+c+lambda*z*B/(1+z^6)",
  "x=pixel, y=pixel-V/2, z=2*x*y-1; (x,y,z)_next=(2*x*y-z,x,y); invariant V^2/4",
  "[p:q]_next=[p^2+c*q^2:p^2+(1+lambda)*q^2] on CP1",
  "z_next=z^2+c+lambda*h; h_next=z/(1+h); h_initial=0",
  "b_n=popcount(n) mod 2; z_next=(b_n?conj(z):z)^2+c",
  "N=prod j=9..40 (1+z/j^2); D=(1+z)(1+z/4)^6(1+z/9)^6; z_next=z^2+c+lambda*z*(N-D)/(N+D)",
  "a0=(1+i)/6, a1=(1-i)/6, t=1-a1; z_next=(|z|<=|z-t|)?z/a0:(z-t)/a1",
  "z_next=z^3+lambda/z^2+c",
  "z_next=z^2*(z-c)/(1-conj(c)*z)+lambda",
  "P=z^4+c*z^2+1; z_next=z-P/P'",
  "w=pixel; z0=sqrt(lambda); z_next=z^3-3*lambda*z+w",
  "z_next=(z^3+c)/(1+lambda*z^2)",
  "(z,w)_next=(c+w-z^2,lambda*z); w0=0",
  "(z,w)_next=(z^2+c+lambda*w,w^2+c-lambda*z); w0=0",
  "z_next=(even n ? z^2 : conj(z)^3)+c",
  "p_next=p-lambda*sin(z); z_next=z+p_next; p0=c",
  "(z,w)_next=(z*exp(lambda*(1-w)),w*exp(lambda*(z-1))); w0=1+c",
  "A=[E-c,-1;1,0], B=[E+c,-1;1,0]; A_next=AB, B_next=BA",
  "x_next=1/(c-lambda*y), y_next=1/(c-x^2); x0=pixel,y0=0",
  "z_next=c+lambda*z/(z^2-1), evaluated in homogeneous coordinates",
  "A=[E-c,-1;1,0], B=[E+c,-1;1,0]; A_next=AB, B_next=AA",
  "Simultaneous Durand-Kerner roots of z^3-.5z^2-2z+.5",
  "Sierpinski inverse: barycentric membership then z_next=2z-vertex",
  "Four-corner Cantor inverse: z_next=3z-2*(sign Re z+i sign Im z)",
  "b_n=floor((n+1)*alpha)-floor(n*alpha), alpha=(sqrt(5)-1)/2; z_next=z^3+c+lambda*(2*b_n-1)",
  "z_next=(Re z>=0 ? z^3 : conj(z)^3)+c",
  "z_next=1/z-round(Re(1/z))-i*round(Im(1/z)); finite itinerary hash",
  "w=pixel; z0=0; z_next=((z^2+w-1)/(2*z+w-2))^2",
  "P(z)=z^3-1; (u,v)_next=(v,v-P(v)*(v-u)/(P(v)-P(u))); u0=pixel, v0=pixel+c",
  "g=z^2+c; z_next=|z|<=1 ? g : lambda/g",
  "z_next=z^2+w, w_next=(2.8+0.5*lambda)*w*(1-w); w0=c",
  "z_next=lambda*cos(z)+c",
  "z_next=(2-lambda)*z-z^3-h+c; h_next=z; h0=0",
  "x_next=x^2+c+lambda*(y-z); y_next=y^2+c+lambda*(z-x); z_next=z^2+c+lambda*(x-y)",
  "x_next=(x^2+c)/(1+lambda*y^2); y_next=(y^2+c)/(1+lambda*x^2)",
  "z_next=exp(i*theta)*(z^2+c); theta_next=remainder(theta+lambda*Re(z),2*pi)",
  "even n: z_next=exp(lambda*z)+c; odd n: z_next=sin(z)+c",
  "z_next=z+c+lambda/z on CP1",
  "z_next=(z^3-(2+lambda^2)*z-2*lambda)/2+c",
  "z_next=1/(c-z-lambda*z^2) on CP1",
  "J=[0,1;1,1]; inverse-projective Rayleigh update and damped shift",
  "Rudin-Shapiro selected SL2 transfer matrices; pixel E",
  "Sierpinski carpet inverse ternary digit map",
  "Three inverse similarities: iz/4, 1-z/4, i-iz/4",
  "z_next=z^3+c+lambda*(-1)^adjacent11(n)",
  "z_next=z^2+c+lambda*mu(n+1)*conj(z)",
  "z_next=z^2+c+lambda*2^(-v2(n+1))*conj(z)",
  "w=pixel; z0=0; z_next=(|Re z|+i*|Im z|)^2+w",
  "z_next=exp(lambda*z)+c",
  "f=sin(z)-c; z_next=z-f/cos(z)",
  "z_next=(4*z^3-3*z+lambda)/(2*z^2-1)+c",
  "f=(z^3-1)/(z^3-c); z_next=z-((z^3-1)*(z^3-c))/(3*z^2*(1-c))",
  "F=(z^2+w^2-1,2*z*w-c); damped simultaneous Newton step; w0=.1+.2i",
  "u_j_next=(1-lambda)*u_j^2+(lambda/2)*(u_(j-1)^2+u_(j+1)^2)+c (periodic j mod 4)",
  "z_next=z^2+c; h_next=h/2+[Re z>=0]/2; h0=0",
  "z_next=z*w+c; w_next=z+w+lambda; w0=0",
  "z_next=(z+w+c)/(1+z*w); w_next=(w+z^2)/(1+lambda*z*w)",
  "z_next=z+c-lambda*(1/(z+sqrt(2))+1/z+1/(z-sqrt(2)))",
  "z_next=(z^2+lambda*z+c-i)/(z^2+lambda*z+c+i) on CP1",
  "z_next=z^2-2+c+lambda/(z-1)",
  "P4=35*z^4-30*z^2+3; simultaneous damped Aberth updates",
  "T0=[[E-lambda,-1],[1,0]], A=[[1,c],[0,1]], T_next=A*T^2",
  "inverse ternary digits 0 and 2; forbid adjacent upper-third digits in either coordinate",
  "q=(n+1)/2^v2(n+1), s=(q mod 4==1 ? 1 : -1); z_next=z^2+c+lambda*s*z",
  "Stern a(0)=0, a(1)=1, r_n=a_n/(a_n+a_(n+1)); z_next=z^2+c+lambda*r_n*conj(z)",
  "if prime(n+1), z_next=z^2+c; otherwise z_next=conj(z)^2+c+lambda",
  "if Re(z)<=1/2, z_next=z/(1-z); else z_next=(1-z)/z",
  "z_next=z^2+c+lambda*(1/(z-1)+1/(z+1)-2/z)",
  "q=conj(z); z_next=q^2+c+lambda/(1+q^2)",
  "f=z^3-3*z+c; z_next=z-f/(3*z^2-3)",
  "z_next=z^2+c+lambda*(z_(n-1)-z_(n-2)); z_(-1)=z_(-2)=0",
  "alpha=(sqrt(5)-1)/2; z_next=z^2+c+lambda*exp(2*pi*i*n*alpha)",
  "z_next=z^2+c+lambda*conj(w); w_next=z*w+c-lambda*w; w0=.2i",
  "even n: z_next=c*z*(1-z); odd n: z_next=z^2+lambda",
  "p=pixel,z0=c; z_next=z^4-4*lambda*z+p",
  "z_next=sin(z)^2+c+lambda*z",
  "q=z^2+c; z_next=q^2+lambda*z",
  "q=z+w*j; z_next=z^2-|w|^2+c; w_next=2*Re(z)*w+.1*lambda; w0=.2i",
  "z_next=conj(z)^2+c+lambda*w; w_next=z; w0=0",
  "f=z*exp(z)-c; z_next=z-lambda*f/(exp(z)*(z+1))",
  "f=z^4+c*z+1; z_next=z-lambda*2*f*fprime/(2*fprime^2-f*fsecond)",
  "z_next=z^2+c+lambda*conj(z)/(1+|z|^2)",
  "inverse ternary Vicsek map retaining center and four corner cells",
  "z_next=(z^2+c)/(1+lambda*w); w_next=z/(1+z^2); w0=0",
  "z_next=z^3-3*z+lambda/(z^2-c)",
  "g(z)=z^2+c; z1=g(z),z2=g(z1); z_next=z-lambda*(z1-z)^2/(z2-2*z1+z)",
  "z_next=1/(z^2+c)+lambda*z",
  "B spectral inverse squares: r_n=exp(-1-lambda*(2*n-1)); lambda=4*pi^2*nu*t",
  "Inverse actual periodic shear applied to B spectral Cantor at t=0; beta=1, t=lambda",
  "R(z)=1/2*[q*z/(1-q*z)+q/(z-q)], q=exp(-1); z_next=z-R/Rprime",
  "H(w)=R(exp(w)); w_next=w-H/Hprime; finite Newton classification",
  "F(z)=25+c+R(z); finite survival in |z|<=4",
  "F(z)=25+c+R_t(z); lambda=4*pi^2*nu*t; t>0 finite Fourier cutoff",
  "J(z)=z+1/z, M(s)=25+c+q*(s-2*q)/(2*(1+q^2-q*s)); G(s)=M(s)+1/M(s)",
  "Newton basins of finite degree-24 Borel jet polynomial; not the exact infinite transform",
  "Synthetic D anisotropic inverse Cantor, factors a=1/4,b=16^(-1/2+h)",
  "Synthetic D cylindrical ring meridian section from anisotropic inverse Cantor",
  "Synthetic D helical slice with scale-phase symbolic branches",
  "D coordinate inversion model: y_next=((m-1)*y^m+tau)/(m*y^(m-1)-z^2), m=51",
  "Synthetic D scale-inspired three-branch triangular inverse fractal",
  "Finite sampled 3D orthographic projection of cylindrical D-scale Cantor set; ray samples and depth bounded",
  "Finite sampled 3D orthographic projection of modeled helical D-scale IFS; ray samples and depth bounded",
  "phi(s)=exp(-s)/(1+s); Newton map of phi^(n), n=2..12",
  "z=1/(1+s); reciprocal conjugate of the Newton map of phi^(n), n=2..12",
  "Halley map of normalized Q2(w)=w^3-w: w_next=w^3*(3*w^2+1)/(6*w^4-3*w^2+1)",
  "s=w^2; s_next=s^3*(3*s+1)^2/(6*s^2-3*s+1)^2",
  "Trace map T(x,y,z)=(2*x*y-z,x,y); initial point from A-jet Jacobi data; lambda scales Fibonacci coupling",
  "X_next=X-kappa*A'(z); z_next=z+tau*B'(X_next); A(z)=phi(z^2), B(X)=4*X*phi'(2*X)",
  "Frozen A initial stream field H0=4*c*X*phi'(2*X+z^2); direct scalar field",
  "Newton of normalized Q2(w)=w^3-w: w_next=2*w^3/(3*w^2-1)",
  "s=w^2; Newton quotient s_next=4*s^3/(3*s-1)^2",
  "z_next=conj(z)^2+c+lambda*z*(G2(z)-1), finite Jacobi-moment G2",
  "Uniformized Borel singular-part Newton: y_next=y*(40-18*y^2)/(35-15*y^2)",
  "xi=(y^2-1)/4; xi_next=((1+4*xi)*((11-36*xi)/(10-30*xi))^2-1)/4",
  "H_A(z)=(2/3)*z*(z^2+exp(z^2)-1)/(1-z^2); z_next=32+H_A(z)",
  "Newton iteration of H_A(z), the normalized linear A-jet generator",
  "x=z^2; square-plane quotient of Newton iteration of H_A",
  "Halley iteration of Q2; color by finite orbit proximity to Schwarzian critical points +/-i/sqrt(6)",
  "F(z)=-z^2 G(z), G(z)=integral_1^infty e^(1-u)(4*pi*u)^(-3/2) exp(-z^2/(4*u)) du; z_next=z-F/Fprime; finite quadrature",
  "s=z^2; quotient of Newton map for F(z)=-z^2 G(z), finite quadrature",
  "D_sigma(s)=s+(sigma/2)*exp(s)*(s+1)^2/(s+2); Newton s_next=s-D/Dprime; lambda=sigma",
  "Parameter plane sigma=pixel; Newton of D_sigma from selected complex initial seed c",
  "Analytic lift z^3 G(z) of the A Gram density; Newton map using finite quadrature",
  "s=z^2; square quotient of the Newton map of z^3 G(z), finite quadrature",
  "w_next=w^2+lambda*w^7*h(w^2)+c; h(s)=E((s-1)/4)/(6e), finite entire-series evaluation",
  "s_next=s^2-lambda^2*s^7*h(s)^2+c; mirror-product map, not the sheet map's second iterate",
  "Thue-Morse E trace: tau1=eta(eta-v)-2, tau2=tau1^2-v^2-2, tau_next=tau_prev^2*(tau_current-2)+2",
  "Real trace-plane slice T(x,y)=(y,x^2*(y-2)+2), critical lines x=0 or y=2",
  "Iterated period-two discriminant z_next=z^2-[2+14045*lambda^2/8019]; lambda=1 uses A-jet compression",
  "Normalized A jet residual: w_next=(1+lambda)*w-lambda*w^3",
  "Halley map of phi(s)=exp(-s)/(1+s): s_next=s+2*(s+2)/(s+3)",
  "Schwarzian repeller F(s)=29.5-1/(s+2)-1.5/(s+2)^2; survive |s|<=4",
  "Newton basins for A stream-level collision polynomial x^3-x-2",
  "Parameter pixel c, z0=0, z_next=c-4*gprime(z)/g(z); finite quadrature",
  "Newton basins of P3(z)=det(I-z*J3/25), three A-jet spectral nodes",
  "F(z)=128+G3(z), G3=e1^T*(I-z*J3/25)^(-1)*e1; survive |z|<=3",
  "Two-branch inverse Schur system from A Jacobi data, survive |w|<=10",
  "Composition of rotated transverse symbols: two complex states, initial second state c",
  "Reinserted transverse symbol z_next=-z/(z^2+c^2), c nonzero",
  "Newton map of the meromorphic factorial-normalized jet generator H",
  "Principal-sheet Borel map z_next=c+lambda*z^2*B(z)",
  "Squared Borel singularity z_next=c+lambda*(5-3z)^2/z^7",
  "Spectral slit map z_next=c+lambda*S(z), S defined outside [0,1]",
  "Two-cumulant model z_next=c+exp(-z+99*z^2/250)",
  "Interpolation polynomial z_next=c+F_d(z), degree d is adjustable",
  "Newton basins for saturated mixed-jet majorant polynomial a4",
  "Bound-envelope iteration z_next=c+exp(-1/z)",
  "Two-state jet memory (Z,W) -> (W,c-delta*Z+W^2/[(1-Z)(1-W)])",
  "Heat-filtered Fourier map z_next=c+lambda*z*exp(-t*z)*g(z)/g(0)"
}};
static constexpr auto algebra = []{
  std::array<const char*,driver_count> out{};
  for(int i=0;i<172;++i)out[i]=base_algebra[i];
  for(int i=0;i<48;++i)out[172+i]=a48_spec(i).formula;
  for(int i=0;i<gauge_count;++i)out[220+i]=gauge_spec(i).formula;
  for(int i=0;i<nse_b_ten_count;++i)out[228+i]=nse_b_ten::specs[i].formula;
  for(int i=0;i<nse_b_next_count;++i)out[238+i]=nse_b_next::specs[i].formula;
  for(int i=0;i<torus_cross_count;++i)out[248+i]=torus_cross_ten::specs[i].formula;
  for(int i=0;i<id20_count;++i)out[258+i]=id20_spec(i).formula;
  for(int i=0;i<broad_count;++i)out[278+i]=broad_spec(i).formula;
  return out;
}();
inline bool finite(C a) { return std::isfinite(a.real()) && std::isfinite(a.imag()); }
inline C divide(C a, C b) {
  const double n=std::norm(b);
  if(!(n>1e-26) || !std::isfinite(n)) return {1e12,1e12};
  return a/b;
}
struct Mat { C a,b,c,d; };
inline Mat multiply(const Mat &x,const Mat &y) {
  return {x.a*y.a+x.b*y.c, x.a*y.b+x.b*y.d,
          x.c*y.a+x.d*y.c, x.c*y.b+x.d*y.d};
}
inline Mat inverse_projective(Mat m) { return {m.d,-m.b,-m.c,m.a}; }
inline Mat cayley_commutator(double lambda) {
  C a=C(.48,.13)*(1.+.20*lambda);
  C b=C(-.26,.43)*(1.+.15*lambda);
  Mat A{1.,a,std::conj(a),1.}, B{1.,b,std::conj(b),1.};
  Mat R=multiply(multiply(multiply(A,B),inverse_projective(A)),inverse_projective(B));
  double s=std::max({std::abs(R.a),std::abs(R.b),std::abs(R.c),std::abs(R.d),1e-12});
  R.a/=s;R.b/=s;R.c/=s;R.d/=s;
  return R;
}
inline C apply(Mat M,C z) { return divide(M.a*z+M.b,M.c*z+M.d); }
inline C cayley(C z,C a) { return divide(z-a,1.-std::conj(a)*z); }
inline C collatz(C z, double lambda=0.) {
  C s=std::sin((pi*.5)*z);
  return z*.5 + (z+.5)*s*s + (lambda*.125)*std::sin(pi*z);
}
inline C schwarzian(C z) {
  const C z2=z*z;
  return divide(-4.*z2-2.,(z2-1.)*(z2-1.));
}
inline C eta9(C z,C *deriv=nullptr) {
  C s(0.,0.), ds(0.,0.);
  for(int j=1;j<=9;++j){
    const double logj=std::log(double(j)), sign=(j&1)?1.:-1.;
    C t=sign*std::exp(-z*logj);
    s+=t; ds-=logj*t;
  }
  if(deriv) *deriv=ds;
  return s;
}
inline double spectral_root(int j) {
  constexpr double g[5]={14.134725141734694,21.022039638771555,
                 25.010857580145688,30.424876125859514,32.93506158773919};
  const double q=g[std::max(0,std::min(4,j))]/g[0];
  return -q*q;
}
inline C spectral_newton(C z) {
  C ld(0.,0.);
  for(int j=0;j<5;++j) ld+=divide(C(1.,0.),z-C(spectral_root(j),0.));
  return z-divide(C(1.,0.),ld);
}
inline C halley(C z,double lambda) {
  const C z2=z*z,z3=z2*z,z4=z2*z2;
  const C P=z4*z-1.+(.30*lambda)*z2;
  const C d=5.*z4+(.60*lambda)*z;
  const C dd=20.*z3+(.60*lambda);
  return z-divide(2.*P*d,2.*d*d-P*dd);
}
struct State {
  C z, previous, c;
  int n=0;
};
// WORKFLOW[WF03] Preserve scene-level preparation in src/amp_core.hpp::scene and
// the evaluatePrepared/standalone fallbacks in evaluate. State each prepared value's
// parameter dependencies; never recompute scene constants per pixel or iteration.
// A future typed prepared payload belongs at scene/tile dispatch, not in a virtual
// orbit step; retain fixed-size candidate state and allocation-free inner loops.
struct Params {
  double lambda=.3;
  double auxiliary=4.;
  C julia_c={-.16,.19};
  bool julia=false;
  int iterations=160;
  double bailout=64.;
  C gauge_phase={0.,0.};
  // Explicitly opt in: legacy callers use Params.julia_c for unrelated maps.
  bool gauge_controls=false;
  // Renderer scenes may precompute the same branch decode once per frame.
  bool gauge_branches_prepared=false;
  gauge_new::PreparedBranches gauge_branches;
  // Prepared once per renderer scene; negative requests standalone computation.
  double nse_b_a=-1.;
  nse_b_cross_transport::Prepared nse_transport{};
  bool nse_transport_prepared=false;
  torus_cross_ten::Prepared torus_cross{};
  bool torus_cross_prepared=false;
  id20_a::Prepared id20_a_prepared{};
  id20_b::Prepared id20_b_prepared{};
  bool id20_prepared=false;
  clown_thirty::Prepared clown{};
  bool clown_prepared=false;
  a_dagger_five::Prepared dagger_five{};
  bool dagger_five_prepared=false;
  cf2_thirty::Prepared cf2{};
  bool cf2_prepared=false;
  cf3_fifty::Prepared cf3{};
  bool cf3_prepared=false;
};
inline bool is_field_driver(int driver){return driver==26 || driver==29;}
// WORKFLOW[WF02] Specify pixel-to-state and pixel-to-parameter assignments explicitly.
// Keep start, candidate-local evaluate seed rules, Spec::dual/default_plane,
// amp::defaults and amp::readView consistent; a plane label alone is not a seed rule.
inline bool seed_at_pixel(int driver){
  if(driver>=296 && driver<296+broad_count)return !broad_spec(driver-296).dual;
  if(driver>=276 && driver<276+id20_count)return true;
  if(driver>=266 && driver<266+torus_cross_count)return true;
  if(driver>=256 && driver<256+nse_b_next_count)return !nse_b_next::specs[driver-256].dual;
  if(driver>=246 && driver<246+nse_b_ten_count)return false;
  if(driver>=190 && driver<=237)return !a48_dual(driver-190);
  return (driver>=32 && driver!=170 && driver!=179 && !(driver>=181 && driver<=185) && !(driver>=187 && driver<=189)) || (driver>=21 && driver<=24) || is_field_driver(driver) || driver==28 || driver==30;
}
inline State start(int driver,C pixel,const Params &p) {
  const bool seed=seed_at_pixel(driver);
  C z=(seed || p.julia) ? pixel : C(0.,0.);
  C c=seed ? C(0.,0.) : (p.julia ? p.julia_c : pixel);
  return {z,C(0.,0.),c,0};
}
inline State step(int driver,State s,double lambda) {
  const C z=s.z;
  switch(driver) {
    case 18: { C t=apply(cayley_commutator(lambda),z);s.z=t*t+s.c; break; }
    case 19: { C a=C(.28,.22)*(1.+.17*lambda);
               C t=cayley(std::conj(z),a);
               s.z=t*t+s.c+(.14*lambda)*t; break; }
    case 20: {s.z=z*z+s.c+C(lambda,.22*lambda)*(z-s.previous);
              s.previous=z;break;}
    case 21: s.z=spectral_newton(z);break;
    case 22: s.z=halley(z,lambda);break;
    case 23: s.z=collatz(z,lambda);break;
    case 24: {C d;C f=eta9(z,&d);s.z=z-divide(f,d);break;}
    case 25: s.z=z*z+s.c+lambda*schwarzian(z);break;
    case 26: break; // Direct field: evaluate() has no orbit.
    case 27: {C d;const C a=qqrh_hilbert::cached(lambda).correlation(z,&d);
              s.z=z*z+s.c-.35*divide(a,d);break;}
    case 28: {C d;const C f=qqrh_hilbert::cached(lambda).angular(z,&d);
              s.z=z-divide(f,d);break;}
    case 29: break;
    case 30: {C d;const C h=qqrh_hilbert::cached(lambda).kernel(z,&d);
              s.z=z-divide(h,d);break;}
    case 31: {C d;const C h=qqrh_hilbert::cached(lambda).kernel(z,&d);
              s.z=z*z+s.c-.35*divide(h,d);break;}
    default: s.z=z*z+s.c;break;
  }
  ++s.n;
  return s;
}
// WORKFLOW[WF03] Preserve every result field when adapting a candidate evaluator.
// Distinguish convergence, escape, pole, cutoff, field output and budget exhaustion;
// define root residuals, singularity guards and branch conventions per candidate.
// A finite numerical portrait does not certify an analytic NSE implication.
struct Result {
  int iterations=0, basin=-1;
  bool escaped=false,converged=false,pole=false,cutoff=false;
  C final_z=0.;
  double trap=1e12;
  bool field=false;
  double value=0.;
};
inline bool is_root_driver(int driver){return driver==34 || driver==37 || driver==21 || driver==22 || driver==24 || driver==28 || driver==30;}
inline bool twenty_uses_c(int i) {
  if(i<0 || i>=20)return false;
  switch(i/5) {case 0:return twenty_a::uses_c(i%5); case 1:return twenty_b::uses_c(i%5);
    case 2:return twenty_c::uses_c(i%5); default:return twenty_d::uses_c(i%5);}
}
inline bool twenty_uses_lambda(int i) {
  if(i<0 || i>=20)return false;
  switch(i/5) {case 0:return twenty_a::uses_lambda(i%5); case 1:return twenty_b::uses_lambda(i%5);
    case 2:return twenty_c::uses_lambda(i%5); default:return twenty_d::uses_lambda(i%5);}
}
inline bool forty_uses_c(int i) {
  if(i<0 || i>=20)return false;
  switch(i/5) {case 0:return forty_a::uses_c(i%5); case 1:return forty_b::uses_c(i%5);
    case 2:return forty_c::uses_c(i%5); default:return forty_d::uses_c(i%5);}
}
inline bool forty_uses_lambda(int i) {
  if(i<0 || i>=20)return false;
  switch(i/5) {case 0:return forty_a::uses_lambda(i%5); case 1:return forty_b::uses_lambda(i%5);
    case 2:return forty_c::uses_lambda(i%5); default:return forty_d::uses_lambda(i%5);}
}
inline bool sixty_uses_c(int i) {
  if(i<0 || i>=20)return false;
  switch(i/5) {case 0:return sixty_a::uses_c(i%5);case 1:return sixty_b::uses_c(i%5);
    case 2:return sixty_c::uses_c(i%5);default:return sixty_d::uses_c(i%5);}
}
inline bool sixty_uses_lambda(int i) {
  if(i<0 || i>=20)return false;
  switch(i/5) {case 0:return sixty_a::uses_lambda(i%5);case 1:return sixty_b::uses_lambda(i%5);
    case 2:return sixty_c::uses_lambda(i%5);default:return sixty_d::uses_lambda(i%5);}
}
inline bool eighty_uses_c(int i) {
  return i>=0 && i<20 && (i<10 ? eighty_a::uses_c(i) : eighty_b::uses_c(i-10));
}
inline bool eighty_uses_lambda(int i) {
  return i>=0 && i<20 && (i<10 ? eighty_a::uses_lambda(i) : eighty_b::uses_lambda(i-10));
}
inline bool nse_uses_c(int i) {
  return i>=0 && i<15 && (i<8 ? nse_b_maps::uses_c(i) : nse_d_new::uses_c(i-8));
}
inline bool nse_uses_lambda(int i) {
  return i>=0 && i<15 && (i<8 ? nse_b_maps::uses_lambda(i) : nse_d_new::uses_lambda(i-8));
}
inline bool feff_a_uses_c(int i) {
  return i>=4 && i<15 && (i<7 ? a_transfer::uses_c(i-4) : feff_a_extra_maps::uses_c(i-7));
}
inline bool feff_a_uses_lambda(int i) {
  return i>=0 && i<15 && (i<4 ? feff_a_radial::uses_lambda(i) : i<7 ? a_transfer::uses_lambda(i-4) : feff_a_extra_maps::uses_lambda(i-7));
}
inline bool jet_extra_uses_c(int i) {
  return i>=0 && i<11 && (i<6 ? a_fourier_stream::uses_c(i) : i<8 ? feff_a_borel_mirror::uses_c(i-6) : a_thue_cantor::uses_c(i-8));
}
inline bool jet_extra_uses_lambda(int i) {
  return i>=0 && i<11 && (i<6 ? a_fourier_stream::uses_lambda(i) : i<8 ? feff_a_borel_mirror::uses_lambda(i-6) : a_thue_cantor::uses_lambda(i-8));
}
// WORKFLOW[WF03] Legacy dispatch occurs per pixel through amp::renderColor.
// Preserve arithmetic order, iteration count, termination order and result mapping
// while introducing adapters. Support memory/parity/nonholomorphic states explicitly;
// do not force them through the scalar legacy State/step protocol.
// A future specialized tile entry may bind a typed evaluator once; do not introduce
// per-iteration virtual dispatch or claim acceleration without matched benchmarks.
inline Result evaluate(int driver,C pixel,const Params &p) {
  Result o;
  if(driver>=296 && driver<296+broad_count) {
    const int i=driver-296;
    const auto r=i<10 ? broad_a::evaluate(i,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout,p.nse_b_a) :
       i<20 ? broad_b::evaluate(i-10,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout) :
       i<30 ? a_dagger_evans_ten::evaluate(i-20,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout) :
       i<60 ? (p.clown_prepared && p.clown.mode==i-30 ? clown_thirty::evaluatePrepared(pixel,p.clown,p.iterations,p.bailout) :
        clown_thirty::evaluate(i-30,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout)) :
       i<65 ? (p.dagger_five_prepared && p.dagger_five.mode==i-60 ?
        a_dagger_five::evaluatePrepared(pixel,p.dagger_five,p.iterations,p.bailout) :
        a_dagger_five::evaluate(i-60,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout)) :
       i<95 ? (p.cf2_prepared && p.cf2.mode==i-65 ? cf2_thirty::evaluatePrepared(pixel,p.cf2,p.iterations,p.bailout) :
        cf2_thirty::evaluate(i-65,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout)) :
       (p.cf3_prepared && p.cf3.mode==i-95 ? cf3_fifty::evaluatePrepared(pixel,p.cf3,p.iterations,p.bailout) :
        cf3_fifty::evaluate(i-95,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout));
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.cutoff=r.cutoff;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=276 && driver<276+id20_count) {
    const int i=driver-276;
    const auto r=i<10 ? (p.id20_prepared ? id20_a::evaluatePrepared(pixel,p.id20_a_prepared,p.iterations) :
       id20_a::evaluate(i,pixel,p.lambda,p.gauge_phase.real(),p.auxiliary,p.iterations)) :
       (p.id20_prepared ? id20_b::evaluatePrepared(pixel,p.id20_b_prepared,p.iterations) :
       id20_b::evaluate(i-10,pixel,p.lambda,p.gauge_phase.real(),p.auxiliary,p.iterations));
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.cutoff=r.cutoff;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=266 && driver<266+torus_cross_count) {
    const auto r=p.torus_cross_prepared ? torus_cross_ten::evaluatePrepared(pixel,p.torus_cross,p.iterations) :
      torus_cross_ten::evaluate(driver-266,pixel,p.lambda,p.gauge_phase.real(),p.auxiliary,p.iterations);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.cutoff=r.cutoff;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=256 && driver<256+nse_b_next_count) {
    const auto r=driver==265 && p.nse_transport_prepared ?
      nse_b_cross_transport::evaluatePrepared(pixel,p.nse_transport,p.iterations) :
      nse_b_next::evaluate(driver-256,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout,p.nse_b_a);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.cutoff=r.cutoff;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=246 && driver<246+nse_b_ten_count) {
    const auto r=nse_b_ten::evaluate(driver-246,pixel,p.julia_c,p.julia,p.lambda,p.auxiliary,p.iterations,p.bailout,p.nse_b_a);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.cutoff=r.cutoff;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=238 && driver<238+gauge_count) {
    const auto r=gauge_new::evaluate(driver-238,pixel,p.gauge_controls?p.julia_c:C(0.,0.),p.lambda,p.auxiliary,p.iterations,p.bailout,p.julia,p.gauge_controls?p.gauge_phase:C(0.,0.),p.gauge_branches_prepared?&p.gauge_branches:nullptr);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.cutoff=r.cutoff;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=190 && driver<=237) {
    const int i=driver-190;
    const auto r=i<10 ? a48_a::evaluate(i,pixel,p.julia_c,p.lambda,p.auxiliary,p.iterations,p.bailout,p.julia) :
      i<20 ? a48_b::evaluate(i-10,pixel,p.julia_c,p.lambda,p.auxiliary,p.iterations,p.bailout,p.julia) :
      i<36 ? a48_c::evaluate(i-20,pixel,p.julia_c,p.lambda,p.auxiliary,p.iterations,p.bailout,p.julia) :
             a48_d::evaluate(i-36,pixel,p.julia_c,p.lambda,p.auxiliary,p.iterations,p.bailout,p.julia);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.cutoff=r.cutoff;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=180 && driver<=189) {
    const auto r=borel_ten::evaluate(driver-180,pixel,p.julia_c,p.lambda,p.auxiliary,p.iterations,p.bailout,p.julia);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.cutoff=r.cutoff;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=170 && driver<=179) {
    const auto r=a_ten::evaluate(driver-170,pixel,p.julia_c,p.lambda,p.iterations,p.bailout,p.julia);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=159 && driver<=169) {
    const int i=driver-159;
    const auto r=i<6 ? a_fourier_stream::evaluate(i,pixel,p.julia_c,p.lambda,p.iterations,p.bailout)
                     : i<8 ? feff_a_borel_mirror::evaluate(i-6,pixel,p.julia_c,p.lambda,p.iterations,p.bailout)
                           : a_thue_cantor::evaluate(i-8,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver==158) {
    const auto r=feff_a_radial::evaluate(4,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=143 && driver<=157) {
    const int i=driver-143;
    const auto r=i<4 ? feff_a_radial::evaluate(i,pixel,p.julia_c,p.lambda,p.iterations,p.bailout)
                     : i<7 ? a_transfer::evaluate(i-4,pixel,p.julia_c,p.lambda,p.iterations,p.bailout)
                           : feff_a_extra_maps::evaluate(i-7,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=128 && driver<=142) {
    const int i=driver-128;
    const auto r=i<8 ? nse_b_maps::evaluate(i,pixel,p.julia_c,p.lambda,p.iterations,p.bailout)
                     : nse_d_new::evaluate(i-8,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=108 && driver<=127) {
    const int i=driver-108;
    const auto r=i<10 ? eighty_a::evaluate(i,pixel,p.julia_c,p.lambda,p.iterations,p.bailout)
                      : eighty_b::evaluate(i-10,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=88 && driver<=107) {
    const int i=driver-88;twenty_common::Result r;
    switch(i/5) {
      case 0:r=sixty_a::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      case 1:r=sixty_b::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      case 2:r=sixty_c::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      default:r=sixty_d::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
    }
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=68 && driver<=87) {
    const int i=driver-68;twenty_common::Result r;
    switch(i/5) {
      case 0:r=forty_a::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      case 1:r=forty_b::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      case 2:r=forty_c::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      default:r=forty_d::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
    }
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=48 && driver<=67) {
    const int i=driver-48;
    twenty_common::Result r;
    switch(i/5) {
      case 0:r=twenty_a::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      case 1:r=twenty_b::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      case 2:r=twenty_c::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
      default:r=twenty_d::evaluate(i%5,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);break;
    }
    o.iterations=r.iterations;o.basin=r.basin;o.escaped=r.escaped;o.converged=r.converged;
    o.pole=r.pole;o.field=r.field;o.value=r.value;o.final_z=r.final_z;o.trap=r.trap;
    return o;
  }
  if(driver>=42 && driver<=47) {
    const auto r=structural_five::evaluate(driver-42,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);
    o.iterations=r.iterations; o.basin=r.basin; o.escaped=r.escaped;
    o.converged=r.converged; o.pole=r.pole; o.final_z=r.final_z; o.trap=r.trap;
    return o;
  }
  if(driver>=32 && driver<=41) {
    const auto r=new_ten::evaluate(driver-32,pixel,p.julia_c,p.lambda,p.iterations,p.bailout);
    o.iterations=r.iterations; o.basin=r.basin; o.escaped=r.escaped;
    o.converged=r.converged; o.pole=r.pole; o.final_z=r.final_z; o.trap=r.trap;
    return o;
  }
  if(is_field_driver(driver)) {
    o.field=true;
    if(driver==29) {const double g=qqrh_hilbert::cached(p.lambda).projective_metric(pixel);o.value=g/(1.+g);}
    else o.value=qqrh_hilbert::cached(p.lambda).coherence(pixel);
    o.final_z=pixel;return o;
  }
  State s=start(driver,pixel,p);
  const int limit=std::max(1,std::min(4096,p.iterations));
  const double bail=(driver==23)?72.:(is_root_driver(driver)?2e4:p.bailout);
  for(int n=0;n<limit;++n){
    if(!finite(s.z) || std::norm(s.z)>bail*bail ||
       (driver==23 && std::abs(s.z.imag())>16.) ||
       (driver==24 && (s.z.real() < -24. || s.z.real() > 28.))){
      o.iterations=n;o.escaped=true;break;
    }
    o.trap=std::min(o.trap,std::abs(s.z));
    if(driver==21){
      int closest=-1;double best=1e90;
      for(int j=0;j<5;++j){
        double d=std::abs(s.z-C(spectral_root(j),0.));
        if(d<best){closest=j;best=d;}
      }
      if(best<1e-6){o.iterations=n;o.basin=closest;o.converged=true;break;}
    } else if(driver==22){
      C f=std::pow(s.z,5)-1.+(.30*p.lambda)*s.z*s.z;
      if(std::abs(f)<1e-6){o.iterations=n;o.converged=true;
        o.basin=int(std::floor((std::arg(s.z)+pi)/(2*pi)*5.));break;}
    } else if(driver==24){
      C f=eta9(s.z);
      if(std::abs(f)<1e-6){o.iterations=n;o.converged=true;
        o.basin=int(std::floor((std::arg(s.z)+pi)/(2*pi)*8.));break;}
    } else if(driver==28 || driver==30){
      C d;const auto& model=qqrh_hilbert::cached(p.lambda);
      const C f=driver==28 ? model.angular(s.z,&d) : model.kernel(s.z,&d);
      if(finite(f) && finite(d) && std::norm(d)>1e-26 && std::abs(f)<1e-6 &&
         std::abs(f/d)<1e-6*(1.+std::abs(s.z))){o.iterations=n;o.converged=true;
        o.basin=driver==30 ? -2 : int(std::floor((std::arg(s.z)+pi)/(2*pi)*12.));break;}
    }
    s=step(driver,s,p.lambda);
    o.iterations=n+1;
  }
  o.final_z=s.z;
  return o;
}
inline uint32_t color(Result o, int palette=0, int driver=-1) {
  if(o.cutoff) { // numerical stopping time; not a proof of escape
    const double t=.061*o.iterations+.07*std::arg(o.final_z);
    auto ch=[&](double a){return uint32_t(std::lround(255.*std::clamp(.5+.46*std::cos(2*pi*t+a),0.,1.)));};
    return 0xff000000u|(ch(0.)<<16)|(ch(2.1)<<8)|ch(4.2);
  }
  if(o.pole) return 0xffff00ffu; // singular or numerically indeterminate
  if(driver==141 || driver==142) {
    if(o.escaped || (o.field && o.iterations<=0))return 0xff071a2du;
    if(o.field) {
      constexpr uint32_t projected[]={0xff1bc9d5u,0xffffa640u,0xffbd75ffu,
                                       0xfff9e956u,0xff4fe2a1u,0xfffa6586u,0xffc9e9ffu};
      const int shift=palette==1 ? 2 : palette==2 ? 4 : 0;
      return projected[(o.iterations-1+shift)%7];
    }
  }
  // New scale/cascade views commonly exit after only 0-3 levels. Contrast
  // those discrete outcomes without changing finite classification itself.
  const bool nseSurvival=driver==128 || driver==129 || (driver>=132 && driver<=134) ||
                         (driver>=136 && driver<=138) || driver==140 || driver==147 || driver==155 || (driver>=167 && driver<=169) || driver==172 || driver==176 || driver==177;
  if(nseSurvival && o.escaped) {
    constexpr uint32_t bands[]={0xff071a2du,0xff1bc9d5u,0xffffa640u,0xffbd75ffu,
                                 0xfff9e956u,0xff4fe2a1u,0xfffa6586u,0xffc9e9ffu};
    const int shift=palette==1 ? 2 : palette==2 ? 4 : 0;
    const int index=o.iterations<=0 ? 0 : 1+((o.iterations-1+shift)%7);
    return bands[index];
  }
  if(o.field) {
    const double q=std::clamp(o.value,0.,1.);
    double red=.035+.90*q,green=.08+.65*std::sqrt(q),blue=.16+.75*(1.-q);
    const double stripe=.78+.22*std::cos(12.*pi*q);
    red*=stripe;green*=stripe;blue*=stripe;
    if(palette==1){const double t=red;red=green;green=blue;blue=t;}
    if(palette==2)std::swap(red,blue);
    auto byte=[](double t){return uint32_t(std::lround(255.*std::clamp(t,0.,1.)));};
    return 0xff000000u|(byte(red)<<16)|(byte(green)<<8)|byte(blue);
  }
  if(!o.converged&&!o.escaped) return 0xff061321;
  const double phase=finite(o.final_z)?std::arg(o.final_z):0.;
  const double mag=finite(o.final_z)?std::abs(o.final_z):0.;
  double t=o.converged?(.173*o.basin+.009*o.iterations+.05*phase):
    (.023*o.iterations+.16*phase/(2*pi)+.012*std::log1p(mag));
  // Continuous endpoint colour for overlap roots: avoid an artificial branch
  // cut on the negative real axis where several of these roots lie.
  if(o.converged && o.basin==-2)t=.47*std::log1p(mag)+.10*std::sin(phase)+.006*o.iterations;
  if(palette==1)t+=.19;
  if(palette==2)t=-t;
  const double light=o.converged ?(.69+.25*std::exp(-o.iterations/25.)):
                   (.42+.52*(1.-std::exp(-o.iterations/30.)));
  auto channel=[&](double off){
    double v=light*(.54+.46*std::cos(2*pi*t+off));
    return uint32_t(std::lround(255*std::max(0.,std::min(1.,v))));
  };
  return 0xff000000u | (channel(.1)<<16) |(channel(2.1)<<8)|channel(4.2);
}
} // namespace frk_extra
