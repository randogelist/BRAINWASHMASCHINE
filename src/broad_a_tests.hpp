#pragma once
#include "broad_a.hpp"
#include <cmath>
#include <limits>
#include <ostream>

namespace broad_a_tests {
using C=broad_a::C;
inline bool closeValue(C a,C b,double tol=1e-9){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& os){
 bool ok=true;int checks=0;
 auto ck=[&](bool x,const char* name){++checks;if(!x){ok=false;os<<"BROAD_A_FAIL="<<name<<'\n';}};
 const C z(.42,.31),c(-.16,.19);const double s=.3,t=.7,a=std::exp(-t);
 C r,dr;ck(broad_a::shear(z,a,r,&dr),"SHEAR_VALUE");
 C rp,rm;const double h=1e-6;
 ck(broad_a::shear(z+h,a,rp)&&broad_a::shear(z-h,a,rm)&&closeValue(dr,(rp-rm)/(2*h),1e-8),"SHEAR_DERIVATIVE");
 for(int i=0;i<10;++i){
  C expected=0.;
  if(i==0)expected=std::sin(z)+c+s*r;
  if(i==1)expected=std::exp(s*z)-1.+c+t*z*z;
  if(i==2){const C folded(std::abs(z.real()),std::abs(z.imag()));expected=folded*folded+c+s*r;}
  if(i==3)expected=z*z+c+t*z; // initial memory w=0
  if(i==4){C rr;broad_a::shear(z,broad_a::base,rr);expected=z*z+c+s*(rr-t)/(1.+t*rr);}
  if(i==5)expected=z-(z*z*z-z+s*r-c)/(3.*z*z-1.+s*dr);
  if(i==6){const C z2=z*z,f=z2*z2+t*z2+c*z-1.,df=4.*z2*z+2.*t*z+c,ddf=12.*z2+2.*t;
   expected=z-s*2.*f*df/(2.*df*df-f*ddf);}
  if(i==7){const C m=(z*z+c-t)/(2.*z+c-2.*t);expected=(1.-s)*z+s*m*m;}
  if(i==8)expected=z-s*(z*z*z+t*z-1.)/(3.*z*z+t)+c;
  if(i==9){const C zz=std::conj(z);expected=(zz*zz+c)/(1.+s*z)+t*zz;}
  const auto out=broad_a::evaluate(i,z,c,true,s,t,1,100.);
  ck(!out.cutoff&&!out.pole&&!out.converged&&out.iterations==1&&closeValue(out.final_z,expected),"ONE_STEP_FORMULA");
  const C seed=(i==5||i==6)?C(.37,.19):C(0.,0.);
  const auto param=broad_a::evaluate(i,z,c,false,s,t,1,100.);
  const auto equivalent=broad_a::evaluate(i,seed,z,true,s,t,1,100.);
  ck(param.cutoff==equivalent.cutoff&&param.pole==equivalent.pole&&param.converged==equivalent.converged&&closeValue(param.final_z,equivalent.final_z),"PARAMETER_PLANE");
 }
 const C first=z*z+c+t*z;const C second=first*first+c+s*z+t*first;
 const auto mem=broad_a::evaluate(3,z,c,true,s,t,2,100.);
 ck(closeValue(mem.final_z,second),"PHOENIX_MEMORY_TWO_STEPS");
 const C pole(a,0.);
 ck(broad_a::evaluate(0,pole,c,true,s,t,1,100.).pole,"SHEAR_POLE");
 ck(!broad_a::evaluate(0,pole,c,true,0.,t,1,100.).pole,"ZERO_COUPLING_REMOVES_SHEAR_POLE");
 const C oldpole(broad_a::base,0.);
 const auto removable=broad_a::evaluate(4,oldpole,c,true,s,t,1,100.);
 ck(!removable.pole&&!removable.cutoff&&closeValue(removable.final_z,oldpole*oldpole+c+s/t),"CAYLEY_REMOVABLE_POLE");
 ck(broad_a::evaluate(4,oldpole,c,true,s,0.,1,100.).pole,"CAYLEY_ZERO_OFFSET_HAS_POLE");
 ck(broad_a::evaluate(5,C(1.,0.),C(0.,0.),true,0.,1.,10,100.).converged,"NEWTON_ROOT");
 ck(broad_a::evaluate(6,C(1.,0.),C(0.,0.),true,1.,0.,10,100.).converged,"HALLEY_ROOT");
 const auto near_multiple=broad_a::evaluate(6,C(1.+3e-6,0.),C(0.,0.),true,1.,-2.,1,100.);
 ck(!near_multiple.converged&&near_multiple.iterations==1,"HALLEY_RESIDUAL_REQUIRES_SMALL_CORRECTION");
 const auto nova=broad_a::evaluate(8,C(1.,0.),C(.1,0.),true,1.,0.,1,100.);
 ck(!nova.converged&&closeValue(nova.final_z,C(1.1,0.)),"NOVA_NOT_FALSE_POLYNOMIAL_ROOT");
 ck(broad_a::evaluate(9,C(-2.,0.),c,true,.5,.2,1,100.).pole,"ANTI_RATIONAL_POLE");
 const auto removed=broad_a::evaluate(7,C(.5,0.),C(1.,0.),true,0.,1.,1,100.);
 ck(!removed.pole&&closeValue(removed.final_z,C(.5,0.)),"MAGNET_ZERO_RELAXATION");
 const double nan=std::numeric_limits<double>::quiet_NaN();
 ck(broad_a::evaluate(1,C(nan,0.),c,true,s,t,1,100.).cutoff,"NONFINITE_GUARD");
 os<<"BROAD_A_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
} // namespace broad_a_tests
