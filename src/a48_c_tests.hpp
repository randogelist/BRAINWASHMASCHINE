#pragma once
#include "a48_c.hpp"
#include <ostream>
namespace a48_c_tests {
inline bool run(std::ostream& log){
 using a48_c::C;bool ok=true;int checks=0;
 auto ck=[&](bool value,const char* name){++checks;if(!value){ok=false;log<<"A48_C_FAIL="<<name<<"\n";}};
 auto eq=[](C a,C b,double eps=1e-9){return std::abs(a-b)<=eps*(1.+std::abs(b));};
 ck(sizeof(a48_c::specs)/sizeof(a48_c::specs[0])==16,"COUNT");
 auto step=[](int i,C z,C c,double l,double a,bool j=true){return a48_c::evaluate(i,z,c,l,a,1,100,j);};
 auto r=step(0,C(1.5),0.,0.,0.,false);ck(r.pole,"CUBIC_PARAMETER_FREE_CRITICAL_POLE");
 r=step(0,C(1.),0.,0.,0.,false);ck(r.converged,"CUBIC_PARAMETER_FIXED_ROOT");
 r=step(1,C(.1209046190),0.,0.,0.);ck(r.converged || std::abs(r.final_z-C(.1209046190))<1e-6,"VORTEX_SEXTIC");
 r=step(2,C(0.),0.,0.,0.);ck(eq(r.final_z,C(5./23.)),"STRETCH_QUARTIC");
 r=step(3,C(0.),0.,0.,0.);ck(eq(r.final_z,C(6.)),"LAPLACE_CUBIC");
 r=step(4,C(0.),0.,0.,0.);ck(eq(r.final_z,C(1.)),"AXIAL_PENCIL");
 r=step(5,C(1.),0.,1.,0.);ck(eq(r.final_z,C(-.8)),"ENERGY_RATIO");
 auto er1=step(6,C(.2),0.,1.,0.);auto er2=step(6,C(-.2),0.,1.,0.);ck(!er1.cutoff&&!er2.cutoff&&eq(er1.final_z*er2.final_z,C(1.),1e-7),"ERFC_RECIPROCAL");
 r=step(7,C(.4),C(.5),.2,1.3);ck(eq(r.final_z,C(.4+.2*(.4*.4/4.-(1.5*.4+1.-.5)/1.3))),"RICCATI");
 r=step(8,C(2.),0.,1.,0.);ck(eq(r.final_z,C(-.5)),"TRIAD_INVOLUTION");
 C e,de;ck(a48_special::E_with_derivative(C(-1.),e,de)&&std::abs(e)<1e-12&&std::abs(de)>1e-4,"JET_INDEX_NEGATIVE_ONE");
 C g;ck(a48_c::spectral_resolvent(C(-1.),g)&&g.real()>0.&&g.real()<1.&&std::abs(g.imag())<1e-10,"RESOLVENT_NEGATIVE_AXIS");
 ck(!a48_c::spectral_resolvent(C(.3),g),"RESOLVENT_CUT");
 std::array<C,4> v;ck(a48_c::heat(C(.0001),v)&&std::abs(v[0].real()-(1.-.0025+.0000056))<2e-7,"HEAT_JET");
 ck(!a48_c::heat(C(-.01),v),"HEAT_CUT");
 r=step(12,C(0.,a48_c::pi),0.,1.,0.);ck(eq(r.final_z,C(0.,2./a48_c::pi),1e-8),"MIRROR_CRITICAL_VALUE");
 r=step(13,C(0.),0.,1.,0.);ck(eq(r.final_z,C(-20.)),"STOKES_LOG");
 r=step(14,C(0.),0.,0.,0.);ck(eq(r.final_z,C(.05)),"UNIFORMIZED_NEWTON");
 r=step(15,C(0.),0.,0.,0.);ck(eq(r.final_z,C(-.8)),"FACTORIAL_SECTION");
 for(int i=0;i<16;++i){const auto& sp=a48_c::specs[i];auto x=a48_c::evaluate(i,C(sp.center_real,sp.center_imag),C(sp.c_real,sp.c_imag),sp.lambda,sp.aux_default,10,16,sp.default_plane==1);ck(a48_c::finite(x.final_z),sp.label);}
 log<<"A48_C_CHECKS="<<checks<<" STATUS="<<(ok?"PASS":"FAIL")<<"\n";return ok;
}
}
