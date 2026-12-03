#pragma once
#include "eighty_a.hpp"
#include "eighty_b.hpp"
#include <cmath>
#include <complex>
#include <ostream>

// Small independent checks on one-step maps, singularities and invariants.
// These are numerical sanity checks, not claims about infinite-time sets.
namespace eighty_tests {
inline bool run(std::ostream& out) {
  using C=std::complex<double>;
  bool ok=true; int checks=0;
  auto check=[&](bool good,const char* label) {
    ++checks; if(!good) {ok=false;out<<"EIGHTY_TEST_FAIL="<<label<<'\n';}
  };
  auto close=[](C a,C b){return std::abs(a-b)<1e-10;};
  const C zero(0.,0.);
  auto a=[](int i,C z,C c,double l,int n=1){return eighty_a::evaluate(i,z,c,l,n,64.);};
  auto b=[](int i,C z,C c,double l,int n=1){return eighty_b::evaluate(i,z,c,l,n,64.);};
  check(a(0,zero,zero,1.).pole,"triple_pole");
  auto removable=a(0,zero,C(2.,0.),0.);
  check(!removable.pole && close(removable.final_z,C(2.,0.)),"triple_pole_zero_coupling");
  check(close(a(0,C(2.,0.),zero,1.).final_z,C(13./3.,0.)),"triple_pole_value");
  check(a(1,C(0.,1.),zero,1.).pole,"tricorn_pole");
  check(!a(1,C(0.,1.),zero,0.).pole && close(a(1,C(0.,1.),zero,0.).final_z,C(-1.,0.)),"tricorn_removable");
  check(a(2,zero,zero,1.).converged && a(2,C(1.,0.),zero,1.).pole,"cubic_newton_root_derivative");
  check(close(a(3,C(1.,0.),zero,1.,2).final_z,C(2.,0.)),"two_lags_order");
  check(close(a(4,zero,zero,1.).final_z,C(1.,0.)),"rotation_first_phase");
  check(close(a(5,zero,zero,1.).final_z,C(0.,-.2)),"coupled_old_state");
  check(close(a(6,C(.5,0.),C(2.,0.),0.).final_z,C(.5,0.)),"alternating_first_map");
  check(close(a(7,C(1.,0.),C(.5,0.),.125).final_z,C(.8125,0.)),"quartic_critical_seed_parameter_plane");
  check(close(a(8,zero,C(1.,0.),1.).final_z,C(1.,0.)),"sine_feedback");
  check(close(a(9,zero,C(1.,0.),1.).final_z,C(1.,0.)),"quadratic_composition");
  check(close(b(0,zero,zero,0.).final_z,C(-.04,0.)),"quaternion_slice");
  check(close(b(1,C(1.,0.),zero,1.,2).final_z,C(2.,0.)),"antiphoenix_delay_order");
  check(b(2,zero,zero,1.).converged && b(2,C(-1.,0.),zero,1.).pole,"lambert_newton_root_pole");
  check(b(3,C(1.,0.),C(-2.,0.),1.).converged && b(3,zero,zero,1.).pole,"quartic_halley_root_pole");
  check(close(b(4,C(1.,0.),zero,.5).final_z,C(1.25,0.)),"bounded_fold_value");
  check(!b(5,C(.5,.5),zero,0.,8).escaped && b(5,C(.5,.1),zero,0.).escaped,"vicsek_cell_selection");
  check(!b(6,C(0.,1.),zero,0.).pole && close(b(6,C(0.,1.),zero,0.).final_z,C(-1.,0.)) && b(6,C(0.,1.),zero,1.).pole,"memory_removable_pole");
  check(!b(7,C(2.,0.),C(4.,0.),0.).pole && close(b(7,C(2.,0.),C(4.,0.),0.).final_z,C(2.,0.)) && b(7,C(2.,0.),C(4.,0.),1.).pole,"trace_removable_pole");
  check(b(8,zero,zero,1.).converged && b(8,zero,C(1.,0.),1.).pole,"aitken_fixed_and_singular");
  check(close(b(9,C(1.,0.),zero,.5).final_z,C(1.5,0.)) && b(9,zero,zero,1.).pole,"reciprocal_feedback");
  check(b(9,C(1.,0.),zero,0.,4).converged,"reciprocal_fixed_point_detection");
  for(int i=0;i<10;++i) {
    check(eighty_a::uses_c(i) && (eighty_a::uses_lambda(i)==(i!=2)),"group_a_parameter_flags");
    check((eighty_b::uses_c(i)==(i!=5)) && (eighty_b::uses_lambda(i)==(i!=5)),"group_b_parameter_flags");
  }
  out<<"EIGHTY_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
  return ok;
}
} // namespace eighty_tests
