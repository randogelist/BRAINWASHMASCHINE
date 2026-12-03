#pragma once
#include "a48_a.hpp"
#include <ostream>
namespace a48_a_tests {
using a48_a::C;
inline bool close_value(C a,C b,double tol=1e-9){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& os){
 bool ok=true;int checks=0;auto ck=[&](bool b,const char* s){++checks;if(!b){ok=false;os<<"A48_A_FAIL="<<s<<'\n';}};
 using a48_a::evaluate;
 ck(close_value(evaluate(0,0.,0.,0.,0.,1,100.,true).final_z,-25./13.),"VORTICITY_NEWTON");
 ck(close_value(evaluate(1,0.,0.,0.,0.,1,100.,true).final_z,-5.),"PRESSURE_EQUATOR");
 {C z(.3,.2),chi(.4,-.1),p=z*z+4.*z+5.,q=z*z*z+6.*z*z+15.*z+16.;C v,d;double scale;
  a48_a::polynomial(a48_a::pressure(chi),4,z,v,d,scale);
  ck(close_value(v,(7.*chi-4.)*(z+1.)*p+2.*(1.-chi)*z*q),"PRESSURE_PENCIL_IDENTITY");
  a48_a::polynomial(a48_a::collision(chi),4,z,v,d,scale);
  ck(close_value(v,(25.*chi-16.)*(z+1.)*p+8.*(1.-chi)*z*q),"COLLISION_PENCIL_IDENTITY");}

 ck(close_value(evaluate(3,0.,0.,.5,0.,1,100.,true).final_z,7./13.),"COLLISION_NEWTON");
 ck(close_value(evaluate(2,0.,0.,1.,0.,1,100.,true).final_z,4./7.),"PRESSURE_ANGLE");
 ck(close_value(evaluate(2,0.,0.,1.,1.,1,100.,true).final_z,16./25.),"COLLISION_ANGLE");
 ck(close_value(evaluate(4,1.,0.,1.,0.,1,100.,true).final_z,2./3.),"TRIAD_MAP");
 ck(close_value(evaluate(5,1.,0.,1.,0.,1,100.,true).final_z,-1.),"DIRECTION_MAP");
 ck(close_value(evaluate(6,0.,0.,1.,0.,1,100.,true).final_z,2./3.),"PRESSURE_RATIO");
 ck(close_value(evaluate(7,1.,0.,1.,1.,1,100.,true).final_z,.25),"GRAM_COHERENCE");
 ck(evaluate(7,1.,0.,1.,0.,1,100.,true).cutoff,"GRAM_DEGENERATE");
 auto h=a48_a::heat_jet(4);
 ck(close_value(h[0],1.)&&close_value(h[1],-25.)&&close_value(h[2],560.)&&close_value(h[3],-13650.)&&close_value(h[4],376530.),"HEAT_JET_COEFFICIENTS");
 ck(close_value(evaluate(8,0.,0.,0.,4.,1,100.,true).final_z,.04),"HEAT_JET_NEWTON");
 C d2,d3;ck(a48_a::jet_filter(0.,2,d2)&&close_value(d2,5./3.),"FILTER_ORIGIN");
 ck(a48_a::jet_filter(C(.3,.2),3,d2)&&a48_a::jet_filter(C(.3,.2)*std::polar(1.,2.*a48_a::pi/3.),3,d3)&&close_value(d2,d3,1e-11),"FILTER_ROTATIONAL_SYMMETRY");
 {C z(.9,.1),sum=0.;for(int k=0;k<3;++k){C w=std::polar(1.,2.*a48_a::pi*k/3.),g,dg;ck(borel_ten::jet_generator(z*w,g,dg),"FILTER_REFERENCE");sum+=std::conj(w)*g;}ck(a48_a::jet_filter(z,3,d2)&&close_value(d2,sum/(3.*z),1e-10),"FILTER_ROOT_UNITY");}
 {C chi(.3,.2),p,dp;double scale;auto a=a48_a::pressure(chi);a48_a::polynomial(a,4,.5,p,dp,scale);auto o=evaluate(1,chi,0.,.2,0.,1,100.,false);ck(close_value(o.final_z,C(.5)-p/dp),"COMPLEX_CHI_PLANE");}
 ck(evaluate(4,C(0.,std::sqrt(5.)),0.,1.,0.,1,100.,true).pole,"TRIAD_POLE");
 ck(evaluate(6,C(0.,std::sqrt(3.)),0.,1.,0.,1,100.,true).pole,"RATIO_POLE");
 for(int i=0;i<10;++i){const auto&s=a48_a::specs[i];ck(s.dual==a48_a::dual(i)&&s.uses_c==a48_a::uses_c(i)&&s.uses_lambda==a48_a::uses_lambda(i)&&s.uses_aux==a48_a::uses_aux(i),"METADATA_FLAGS");}
 os<<"A48_A_CHECKS="<<checks<<" STATUS="<<(ok?"PASS":"FAIL")<<'\n';return ok;
}
}
