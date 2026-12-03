#pragma once
#include "frk_extra_math.hpp"
// Integration metadata for existing v1.8 catalogue. The host remains the source
// of truth for UI, input bindings, shader dispatch, CPU/GPU work scheduling.
namespace frk_extra {
struct Entry {
  int driver_id;
  const char *label;
  double center_real, center_imag, vertical_span;
  double default_lambda;
  int suggested_iterations;
  bool start_at_pixel;
  bool supports_julia_plane;
};
static constexpr std::array<Entry,172> base_extra_catalogue={{
  {18,"Cayley commutator", 2.2, 1.1, 3.3,.30,160,false,true},
  {19,"Tricorn Cayley",2.1,-1.4,3.6,.30,160,false,true},
  {20,"GP echo memory",0.,0.,4.7,.50,160,false,true},
  {21,"Spectral Newton web",-3.15,0.,5.5,.30,90,true,false},
  {22,"Halley quintic web",0.,0.,3.9,.45,90,true,false},
  {23,"Entire Collatz parity",0.,0.,7.5,.0,100,true,false},
  {24,"Dirichlet eta Newton",.15,11.5,20.,.0,90,true,false},
  {25,"Schwarzian pole web",0.,0.,5.6,.13,160,false,true},
  {26,"QQRH Hilbert overlap",0.,0.,3.,.65,96,true,false},
  {27,"QQRH Hardy shift fractal",0.,0.,3.6,.65,160,false,true},
  {28,"QQRH angular kernel Newton",0.,0.,4.,.65,96,true,false},
  {29,"QQRH projective metric",0.,0.,3.,.65,96,true,false},
  {30,"QQRH overlap kernel Newton",-.6,0.,5.,.65,120,true,false},
  {31,"QQRH kernel feedback fractal",0.,0.,3.6,.65,160,false,true},
  {32,"Zeta5 moment resolvent",0.,0.,4.,.25,160,true,false},
  {33,"Zeta5 moment tricorn",0.,0.,4.,.25,160,true,false},
  {34,"Hankel determinant Newton",3.2,0.,4.,.25,100,true,false},
  {35,"Schur-Pade zeta5",0.,0.,4.,.25,160,true,false},
  {36,"Finite Euler product",0.,0.,4.,.25,160,true,false},
  {37,"Actual-xi jet Newton (scaled)",-.5,0.,5.,.25,100,true,false},
  {38,"QQRH wedge fold",0.,0.,4.,.25,160,true,false},
  {39,"Log-norm spectral poles",0.,0.,4.,.25,160,true,false},
  {40,"Mobius arithmetic",0.,0.,4.,.25,160,true,false},
  {41,"Binary fingerprint poles",0.,0.,4.,.25,160,true,false},
  {42,"Fibonacci trace surface",0.,0.,3.5,.25,128,true,false},
  {43,"Projective sphere dynamics",0.,0.,4.,.25,160,true,false},
  {44,"Reciprocal memory",0.,0.,4.,.25,160,true,false},
  {45,"Thue-Morse driven tricorn",0.,0.,4.,.25,160,true,false},
  {46,"Ktheta-Mo transfer",0.,0.,4.,.25,160,true,false},
  {47,"Binary inverse IFS",.42,.08,1.7,.25,128,true,false},
  {48,"McMullen cubic reciprocal",0.,0.,4.,.25,160,true,false},
  {49,"Blaschke cubic pole",0.,0.,4.,.25,160,true,false},
  {50,"Reciprocal quartic Newton",0.,0.,4.,.25,160,true,false},
  {51,"Cubic critical parameter",0.,0.,4.,.25,160,true,false},
  {52,"Rational cubic quotient",0.,0.,4.,.25,160,true,false},
  {53,"Schur-Henon",0.,0.,4.,.25,160,true,false},
  {54,"Coupled quadratic network",0.,0.,4.,.25,160,true,false},
  {55,"Alternating degree",0.,0.,4.,.25,160,true,false},
  {56,"Complex kicked rotor",0.,0.,4.,.25,160,true,false},
  {57,"Complex Volterra",0.,0.,4.,.25,160,true,false},
  {58,"Thue-Morse transfer matrices",0.,0.,5.,.25,160,true,false},
  {59,"Coupled cavity resolvents",0.,0.,4.,1.,160,true,false},
  {60,"Projective two-pole resolvent",0.,0.,4.,1.4,160,true,false},
  {61,"Period-doubling transfer matrices",0.,0.,5.,.25,160,true,false},
  {62,"Simultaneous Durand-Kerner",0.,0.,4.,.25,160,true,false},
  {63,"Sierpinski inverse",.5,.29,1.5,.25,160,true,false},
  {64,"Four-corner Cantor inverse",0.,0.,2.4,.25,160,true,false},
  {65,"Golden Sturmian cubic",0.,0.,3.5,.25,160,true,false},
  {66,"State-switched cubic",0.,0.,3.5,.25,160,true,false},
  {67,"Gaussian continued fraction",0.,0.,2.5,.25,160,true,false},
  {68,"Magnet seeded parameter",1.,0.,5.,.25,160,true,false},
  {69,"Cubic secant basins",0.,0.,4.,.25,160,true,false},
  {70,"Reciprocal switch",0.,0.,4.,.5,160,true,false},
  {71,"Logistic-driven Julia",0.,0.,4.,.25,160,true,false},
  {72,"Cosine Julia",0.,0.,4.,.75,160,true,false},
  {73,"Cubic Duffing delay",0.,0.,1.1,1.,160,true,false},
  {74,"Cyclic triad",0.,0.,4.,.25,160,true,false},
  {75,"Coupled moving poles",0.,0.,4.,.25,160,true,false},
  {76,"Adaptive phase memory",0.,0.,4.,.25,160,true,false},
  {77,"Alternating exp/sine",0.,0.,4.,1.,160,true,false},
  {78,"Parabolic reciprocal CP1",0.,0.,4.,.30,160,true,false},
  {79,"Triangle spectral cubic",0.,0.,4.,.30,160,true,false},
  {80,"Dyson feedback CP1",0.,0.,4.,.30,160,true,false},
  {81,"Bilinear Rayleigh iteration",0.,0.,4.,.30,160,true,false},
  {82,"Rudin-Shapiro SL2 cocycle",0.,0.,5.,.30,160,true,false},
  {83,"Sierpinski carpet inverse",.5,.5,1.4,.25,72,true,false},
  {84,"Gaussian rotated ternary IFS",.5,.5,2.5,.25,72,true,false},
  {85,"Rudin-Shapiro driven cubic",0.,0.,3.8,.25,100,true,false},
  {86,"Mobius-driven mixed Julia",0.,0.,3.8,.25,100,true,false},
  {87,"Dyadic-valuation Julia",0.,0.,3.8,.25,100,true,false},
  {88,"Burning Ship parameter",-.5,-.5,4.,.25,160,true,false},
  {89,"Exponential Julia",0.,0.,4.,1.,160,true,false},
  {90,"Trigonometric Newton",0.,0.,8.,.25,120,true,false},
  {91,"Chebyshev quotient",0.,0.,4.,.25,160,true,false},
  {92,"Rational-function Newton",0.,0.,4.,.25,120,true,false},
  {93,"Coupled two-variable Newton",0.,0.,4.,1.,120,true,false},
  {94,"Four-node diffusive lattice",0.,0.,4.,.25,160,true,false},
  {95,"Binary orbit fingerprint",0.,0.,4.,.25,160,true,false},
  {96,"Multiplicative resonance",0.,0.,2.,.25,160,true,false},
  {97,"Hyperbolic-addition coupling",0.,0.,4.,.25,160,true,false},
  {98,"Jacobi logdet force",0.,0.,4.,.30,160,true,false},
  {99,"Cayley quadratic CP1",0.,0.,4.,.30,160,true,false},
  {100,"Decimation pole",0.,0.,4.,.30,160,true,false},
  {101,"Gram Aberth four roots",0.,0.,4.,0.,120,true,false},
  {102,"SL2 square renormalization",0.,0.,4.,.30,160,true,false},
  {103,"Forbidden-adjacent ternary dust",.5,.5,1.4,.25,72,true,false},
  {104,"Paperfolding quadratic forcing",0.,0.,3.8,.25,100,true,false},
  {105,"Stern feedback quadratic",0.,0.,3.8,.25,100,true,false},
  {106,"Prime-word switching",0.,0.,3.8,.25,100,true,false},
  {107,"Complex Farey map",.5,0.,2.2,.25,100,true,false},
  {108,"Triple-Pole Quadrupole",0,0,4,0.15,160,true,false},
  {109,"Antiholomorphic Pole Pair",0,0,4,0.18,160,true,false},
  {110,"Cubic Critical Newton",0,0,4,0,120,true,false},
  {111,"Second-Difference Memory",0,0,4,0.25,160,true,false},
  {112,"Golden-Rotation Forcing",0,0,4,0.22,100,true,false},
  {113,"Conjugate Multiplicative Coupling",0,0,4,0.25,160,true,false},
  {114,"Alternating Logistic Quadratic",0.5,0,3,-0.1,160,true,false},
  {115,"Quartic Critical Parameter",0,0,4,0.125,160,true,false},
  {116,"Entire Sine-Square Feedback",0,0,4,0.25,160,true,false},
  {117,"Quadratic Composition Feedback",0,0,4,0.2,160,true,false},
  {118,"Quaternion Slice",0,0,4,0.4,160,true,false},
  {119,"Anti-Phoenix",0,0,4,-0.25,160,true,false},
  {120,"Lambert Newton",0,0,4,1,120,true,false},
  {121,"Quartic Halley",0,0,4,1,120,true,false},
  {122,"Bounded Fold Julia",0,0,4,0.5,160,true,false},
  {123,"Vicsek Inverse",0.5,0.5,1.2,0,72,true,false},
  {124,"Moving-Denominator Memory",0,0,4,0.3,160,true,false},
  {125,"Chebyshev Spectral Poles",0,0,4,0.25,160,true,false},
  {126,"Aitken Quadratic",0,0,4,1,160,true,false},
  {127,"Reciprocal Quadratic",0,0,4,0.5,160,true,false},
  {128,"B Spectral Cantor",.5,.5,1.2,0,72,true,false},
  {129,"B Transported Cantor",.5,.5,1.2,1,72,true,false},
  {130,"B Shear Newton",0,0,5,0,100,true,false},
  {131,"B Jet Newton",0,0,9,0,100,true,false},
  {132,"B Reciprocal Repeller",.3605442861277822,0,.015,0,100,true,false},
  {133,"B Viscous Reciprocal",.286242118521914,.135170712518586,.012,.001,100,true,false},
  {134,"B Quotient Map",3.1341286652894182,0,.025,0,100,true,false},
  {135,"Borel Jet Newton",-.5,0,4,0,100,true,false},
  {136,"D Anisotropic Cantor",.5,.5,1.2,0,32,true,false},
  {137,"D Cylindrical Meridian",0,.5,4.4,0,32,true,false},
  {138,"D Helical Slice",0,0,2.2,.4,32,true,false},
  {139,"D Similarity Newton",0,0,3.2,-.6931471805599453,80,true,false},
  {140,"D Three-Branch Dust",0,0,2.4,0,32,true,false},
  {141,"D Cylindrical 3D Sample",0,.5,4.4,.5,32,true,false},
  {142,"D Helical 3D Sample",0,.5,2.4,.4,32,true,false},
  {143,"A Radial Derivative Newton",-2,0,4.5,2,160,true,false},
  {144,"A Reciprocal Derivative",0,0,1.6875,2,160,true,false},
  {145,"A Q2 Halley",0,0,2.25,0,160,true,false},
  {146,"A Q2 Halley Square",0,0,2.25,0,160,true,false},
  {147,"A Fibonacci Trace",54,0,90,1,100,true,false},
  {148,"A Hamiltonian Kicks",.4,0,1.125,-.2,240,true,false},
  {149,"A Frozen Stream Field",.6,0,1.6875,0,32,true,false},
  {150,"A Q2 Newton",0,0,2.25,0,160,true,false},
  {151,"A Q2 Newton Square",.5,0,1.6875,0,160,true,false},
  {152,"A Gram Tricorn",0,0,2.25,.05,160,true,false},
  {153,"A Borel Sheet Newton",0,0,2.25,0,160,true,false},
  {154,"A Borel Square Quotient",0,0,1.125,0,160,true,false},
  {155,"A Jet Cantor Repeller",1.0313129202109561,0,.0045,0,160,true,false},
  {156,"A Jet Newton",0,0,3.375,0,160,true,false},
  {157,"A Jet Newton Square",0,0,5.625,0,160,true,false},
  {158,"A Schwarzian Orbit Trap",0,0,2.25,0,100,true,false},
  {159,"A Fourier Newton",0,0,9,0,100,true,false},
  {160,"A Fourier Square Quotient",0,0,45,0,100,true,false},
  {161,"A Stream Branch Newton",-.5,0,4.5,-.5,100,true,false},
  {162,"A Stream Collision Parameter",-.6743957187,0,1.125,0,100,true,false},
  {163,"A Gram Density Newton",0,0,9,0,100,true,false},
  {164,"A Gram Density Square",0,0,45,0,100,true,false},
  {165,"A Borel Sheet Mirror",0,0,1.6875,1,120,true,false},
  {166,"A Borel Mirror Product",0,0,1.6875,1,120,true,false},
  {167,"A Thue-Morse Energy Trace",97.53708080661166,0,.1125,1,100,true,false},
  {168,"A Thue-Morse Critical Plane",0,1,4,0,100,true,false},
  {169,"A Discriminant Cantor",0,0,3.375,1,150,true,false},
  {170,"A Jet Gradient",0,0,3.4,.5,160,false,true},
  {171,"A Profile Halley",-2.7,0,5,0,120,true,false},
  {172,"A Schwarzian Cantor",-2,0,.7,0,100,true,false},
  {173,"A Stream Collision Newton",0,0,4,0,120,true,false},
  {174,"A Fourier Log Slope",8,38,10,0,80,true,false},
  {175,"A Three-Node Newton",.8,0,2.5,0,120,true,false},
  {176,"A Three-Node Cantor",1.75103429,0,.001,0,100,true,false},
  {177,"A Schur Cantor",7.201132065,-1.39178292,.4,0,64,true,false},
  {178,"A Projective Symbol",0,0,4,0,100,true,false},
  {179,"A Reciprocal Symbol",0,0,4,0,120,false,true},
  {180,"A Jet Generator Newton",-1,6,16,0,120,true,false},
  {181,"A Borel Branch",0,0,1,0.4,100,false,true},
  {182,"A Borel Fold",0,0,5,.5,100,false,true},
  {183,"A Spectral Cut",0,0,3,.5,100,false,true},
  {184,"A Heat Cumulant",0,0,5,0,100,false,true},
  {185,"A Interpolation Circle",0,0,4,.5,120,false,true},
  {186,"A Majorant Newton",-2.7,0,8,0,120,true,false},
  {187,"A Envelope Essential",0,0,4,0,100,false,true},
  {188,"A Jet Memory",0,0,4,1.5,100,false,true},
  {189,"A Fourier Heat Filter",0,0,4,1,80,false,true}
}};
// WORKFLOW[WF01] Read workflow/worker_entry.hpp; these manual ranges remain active.
// Keep driver IDs, array indices and family-25 generations aligned with
// src/frk_extra_math.hpp::first_driver/driver_count/names/algebra and
// src/catalogue.hpp::builtins/load. Preserve camera span conventions and plane flags.
// Consolidate through an adapter before replacing these loops with a future registry.
static constexpr auto extra_catalogue = []{
  std::array<Entry,driver_count> out{};
  for(int i=0;i<172;++i)out[i]=base_extra_catalogue[i];
  for(int i=0;i<48;++i){
    const auto& s=a48_spec(i);
    out[172+i]={190+i,s.label,s.center_real,s.center_imag,s.vertical_span,
                s.lambda,s.iterations,!s.dual,s.dual};
  }
  for(int i=0;i<gauge_count;++i){
    const auto& s=gauge_spec(i);
    out[220+i]={238+i,s.label,s.center_real,s.center_imag,s.vertical_span,
                s.lambda,s.iterations,true,false};
  }
  for(int i=0;i<nse_b_ten_count;++i){
    const auto& s=nse_b_ten::specs[i];
    out[228+i]={246+i,s.label,s.center_real,s.center_imag,s.vertical_span,
                s.lambda,s.iterations,false,true};
  }
  for(int i=0;i<nse_b_next_count;++i){
    const auto& s=nse_b_next::specs[i];
    out[238+i]={256+i,s.label,s.center_real,s.center_imag,s.vertical_span,
                s.lambda,s.iterations,!s.dual,s.dual};
  }
  for(int i=0;i<torus_cross_count;++i){
    const auto& s=torus_cross_ten::specs[i];
    out[248+i]={266+i,s.label,s.center_real,s.center_imag,s.vertical_span,
                s.lambda,s.iterations,true,false};
  }
  for(int i=0;i<id20_count;++i){
    const auto& s=id20_spec(i);
    out[258+i]={276+i,s.label,s.center_real,s.center_imag,s.vertical_span,
                s.lambda,s.iterations,true,false};
  }
  for(int i=0;i<broad_count;++i){
    const auto& s=broad_spec(i);
    out[278+i]={296+i,s.label,s.center_real,s.center_imag,s.vertical_span,
                s.lambda,s.iterations,!s.dual,s.dual};
  }
  return out;
}();
// WORKFLOW[WF01] Preserve both preceding blocks; the newest append starts at driver 356.
static_assert([] {
  for(int i=0;i<driver_count;++i)
    if(extra_catalogue[i].driver_id!=first_driver+i)return false;
  return extra_catalogue[308].driver_id==326 && extra_catalogue[337].driver_id==355 &&
         extra_catalogue[338].driver_id==356 && extra_catalogue[342].driver_id==360 &&
         extra_catalogue[343].driver_id==361 && extra_catalogue[372].driver_id==390 &&
         extra_catalogue[373].driver_id==391 && extra_catalogue.back().driver_id==440;
}(),"Candidate registration must preserve contiguous legacy and appended IDs");
}
