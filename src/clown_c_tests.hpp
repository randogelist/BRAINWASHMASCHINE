#pragma once
#include "clown_c.hpp"
#include <cmath>
#include <limits>
#include <ostream>
namespace clown_c_tests {
using C=clown_c::C;
inline bool closeValue(C a,C b,double tol=1e-9){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& out){
 bool good=true;int checks=0;
 auto ck=[&](bool value,const char* name){++checks;if(!value){good=false;out<<"CLOWN_C_FAIL="<<name<<'\n';}};
 using clown_c::Step;
 const C z(.37,.28),c(-.2,.3);C next,companion;
 auto make=[](int i){const auto& s=clown_c::specs[i];return clown_c::prepare(i,C(s.c_real,s.c_imag),true,s.lambda,s.aux_default);};
 // Real energy directional derivatives independently check the nonholomorphic
 // (0,1,2conj(z)) H v contraction and its factor2.
 auto p=make(0);
 auto energy=[&](C w){const C v[3]={C(1.,0.),w,w*w};C e=0.;for(int i=0;i<3;++i)for(int j=0;j<3;++j)e+=std::conj(v[i])*p.gram[std::size_t(3*i+j)]*v[j];return e.real();};
 const double eps=1e-5;
 const C grad((energy(z+eps)-energy(z-eps))/(2*eps),(energy(z+C(0.,eps))-energy(z-C(0.,eps)))/(2*eps));
 ck(clown_c::advance(p,z,c,0.,0,next,companion)==Step::ok&&closeValue(next,c+z-p.strength*grad,1e-8),"GRAM_REAL_GRADIENT");
 ck(std::abs(p.gram[0]-(1./(4.*clown_c::pi)-1./(16.*std::pow(clown_c::pi,3))))<1e-15,"GRAM_SOURCE_DIAGONAL");
 C poly,deriv,left,right,ignored;clown_c::thetaPolynomial(z,poly,deriv);
 clown_c::thetaPolynomial(z+eps,right,ignored);clown_c::thetaPolynomial(z-eps,left,ignored);
 ck(closeValue(deriv,(right-left)/(2*eps),1e-8),"THETA_POLYNOMIAL_DERIVATIVE");
 p=make(1);ck(clown_c::advance(p,1.,c,0.,0,next,companion)==Step::ok&&closeValue(next,c+p.strength*(66./19.)),"THETA_LOGJET_AT_ONE");
 C root=-.3;for(int i=0;i<18;++i){clown_c::thetaPolynomial(root,poly,deriv);root-=poly/deriv;}
 ck(clown_c::advance(p,root,c,0.,0,next,companion)==Step::pole,"THETA_SIMPLE_POLE");
 p.strength=0.;ck(clown_c::advance(p,root,c,0.,0,next,companion)==Step::ok&&closeValue(next,c),"THETA_ZERO_GAIN_REMOVES_POLE");
 p=make(2);ck(clown_c::advance(p,0.,c,0.,0,next,companion)==Step::ok&&closeValue(next,c+.5*p.strength),"COSH_AT_ZERO");
 ck(clown_c::advance(p,C(0.,clown_c::pi/2.),c,0.,0,next,companion)==Step::pole,"COSH_POLE");
 ck(clown_c::advance(p,701.,c,0.,0,next,companion)==Step::cutoff,"COSH_OVERFLOW_GUARD");
 p.strength=0.;ck(clown_c::advance(p,C(0.,clown_c::pi/2.),c,0.,0,next,companion)==Step::ok&&closeValue(next,c),"COSH_ZERO_GAIN_REMOVES_POLE");
 const double d1=std::sqrt(1.-5./(4.*clown_c::pi)),d2=std::sqrt(std::sqrt(2.)-5./(4.*clown_c::pi));
 ck(std::abs(clown_c::sourceProjectiveRatio-(d1-d2)/(d1+d2))<1e-15,"PROJECTIVE_SOURCE_RATIO");
 p=clown_c::prepare(3,c,true,0.,0.);ck(clown_c::advance(p,z,c,0.,0,next,companion)==Step::ok&&closeValue(next,z*z+c),"PROJECTIVE_ZERO_RATIO");
 p=clown_c::prepare(3,c,true,.5,0.);ck(clown_c::advance(p,C(0.,std::sqrt(2.)),c,0.,0,next,companion)==Step::pole,"PROJECTIVE_POLE");
 ck(!clown_c::prepare(3,c,true,1.,0.).valid,"PROJECTIVE_RATIO_DOMAIN");
 p=make(4);const C w=z*z+c;const double r=std::norm(z),q=1.+r,h=p.strength;
 // Evaluate the matrix Cayley product directly, in the v=(1,w) chart.
 const C i0=(1.-h*std::conj(z)*w/q)/(1.+h*h*r/(q*q));
 const C i1=(w+h*z/q)/(1.+h*h*r/(q*q));
 const C u0=i0-h*std::conj(z)*i1/q,u1=i1+h*z*i0/q;
 ck(clown_c::advance(p,z,c,0.,0,next,companion)==Step::ok&&closeValue(next,u1/u0),"CAYLEY_MATRIX_REDUCTION");
 ck(std::abs(std::norm(u0)+std::norm(u1)-1.-std::norm(w))<1e-11,"CAYLEY_UNITARY_NORM");
 p.strength=0.;ck(clown_c::advance(p,z,c,0.,0,next,companion)==Step::ok&&closeValue(next,w),"CAYLEY_ZERO_STEP");
 // Independent finite-difference Jacobian checks the exact symplectic step.
 p=make(5);auto realStep=[&](double x,double y){C a,b;clown_c::advance(p,C(x,0.),C(.1,0.),C(y,0.),0,a,b);return std::array<double,2>{a.real(),b.real()};};
 const auto xp=realStep(.37+eps,.3),xm=realStep(.37-eps,.3),yp=realStep(.37,.3+eps),ym=realStep(.37,.3-eps);
 const double determinant=((xp[0]-xm[0])*(yp[1]-ym[1])-(yp[0]-ym[0])*(xp[1]-xm[1]))/(4*eps*eps);
 ck(std::abs(determinant-1.)<1e-7,"COTANGENT_SYMPLECTIC_JACOBIAN");
 ck(clown_c::advance(p,C((1.-1./p.strength)/2.,0.),c,C(.3,.1),0,next,companion)==Step::pole,"COTANGENT_POLE");
 ck(clown_c::advance(p,z,c,0.,0,next,companion)==Step::ok&&closeValue(companion,0.),"COTANGENT_ZERO_SECTION");
 const auto cot=clown_c::evaluatePrepared(z,p,1,100.);C ct,cp;
 clown_c::advance(p,z,p.selected,C(.3,.1),0,ct,cp);
 ck(closeValue(cot.final_z,ct),"COTANGENT_NONZERO_INITIAL_MOMENTUM");
 p=make(6);ck(std::abs(p.rho-std::exp(-.25*p.aux))<1e-15&&std::abs(p.alpha-(1.-p.rho)/p.aux)<1e-15,"DAMPED_EXACT_SEGMENT");
 C q1,v1,q2,v2;clown_c::advance(p,z,c,0.,0,q1,v1);clown_c::advance(p,q1,c,v1,1,q2,v2);
 ck(closeValue(q1,z)&&closeValue(q2,z+p.alpha*(p.strength*std::sin(z)+c)),"DAMPED_MEMORY_SECOND_STEP");
 auto dampStep=[&](double x,double y){C a,b;clown_c::advance(p,C(x,0.),C(.1,0.),C(y,0.),0,a,b);return std::array<double,2>{a.real(),b.real()};};
 const auto dxp=dampStep(.37+eps,.3),dxm=dampStep(.37-eps,.3),dyp=dampStep(.37,.3+eps),dym=dampStep(.37,.3-eps);
 const double dampDet=((dxp[0]-dxm[0])*(dyp[1]-dym[1])-(dyp[0]-dym[0])*(dxp[1]-dxm[1]))/(4*eps*eps);
 ck(std::abs(dampDet-p.rho)<1e-7,"DAMPED_JACOBIAN");
 p=make(7);const C k[3]={1.,z,z*z},v[3]={z*z+c,p.aux,z};C kv=0.,kk=0.;for(int j=0;j<3;++j){kv+=k[j]*v[j];kk+=k[j]*k[j];}
 ck(clown_c::advance(p,z,c,0.,0,next,companion)==Step::ok&&closeValue(next,v[0]-k[0]*kv/kk),"LERAY_PROJECTOR_REDUCTION");
 ck(clown_c::advance(p,std::polar(1.,clown_c::pi/3.),c,0.,0,next,companion)==Step::pole,"LERAY_NULL_CONE_POLE");
 p=make(8);ck(clown_c::advance(p,1.,c,0.,0,next,companion)==Step::ok&&closeValue(next,c+std::exp(-p.strength*(2.+p.aux*p.aux))),"PIOLA_METRIC_AT_ONE");
 const C arow[3]={1.,-z,p.aux*z*z};C metric=0.;for(C a:arow)metric+=a*a;
 ck(clown_c::advance(p,z,c,0.,0,next,companion)==Step::ok&&closeValue(next,c+z*std::exp(-p.strength*metric)),"PIOLA_BILINEAR_METRIC");
 ck(clown_c::advance(p,std::polar(15.,clown_c::pi/4.),c,0.,0,next,companion)==Step::cutoff,"PIOLA_OVERFLOW_GUARD");
 ck(!clown_c::prepare(8,c,true,0.,.7).valid,"PIOLA_POSITIVE_HEAT_DOMAIN");
 p=make(9);const C z2=z*z,sq=std::sqrt(z2*z2+4.*z2),plus=1.+.5*z2+.5*sq,minus=1.+.5*z2-.5*sq;
 ck(closeValue(plus*minus,1.),"STRETCH_RECIPROCAL_EIGENVALUES");
 C even,odd;clown_c::advance(p,z,c,0.,0,even,companion);clown_c::advance(p,z,c,0.,1,odd,companion);
 ck(closeValue(even,c+p.strength*plus)&&closeValue(odd,c+p.strength*minus)&&!closeValue(even,odd),"STRETCH_PARITY");
 ck(clown_c::advance(p,C(0.,1.),c,0.,0,next,companion)==Step::ok&&closeValue(next,c+p.strength*C(.5,std::sqrt(3.)/2.)),"STRETCH_PRINCIPAL_BRANCH");
 for(int i=0;i<10;++i){
   p=make(i);const auto direct=clown_c::evaluate(i,z,p.selected,true,p.strength,p.aux,13,64.);
   const auto prepared=clown_c::evaluatePrepared(z,p,13,64.);
   ck(closeValue(direct.final_z,prepared.final_z)&&direct.iterations==prepared.iterations&&direct.pole==prepared.pole&&direct.cutoff==prepared.cutoff,"PREPARED_DIRECT_PARITY");
   const auto parameter=clown_c::evaluate(i,z,c,false,p.strength,p.aux,3,100.);
   const auto seeded=clown_c::evaluate(i,clown_c::parameterSeed(),z,true,p.strength,p.aux,3,100.);
   ck(closeValue(parameter.final_z,seeded.final_z)&&parameter.pole==seeded.pole&&parameter.cutoff==seeded.cutoff,"PARAMETER_PLANE_SEED");
   const auto repeated=clown_c::evaluatePrepared(z,p,13,64.);
   ck(closeValue(repeated.final_z,prepared.final_z)&&repeated.iterations==prepared.iterations,"PREPARED_STATE_ISOLATION");
 }
 const double nan=std::numeric_limits<double>::quiet_NaN();
 const double inf=std::numeric_limits<double>::infinity();
 for(double badBailout:{nan,inf,-inf}){
   const auto invalid=clown_c::evaluate(3,z,c,true,0.,0.,1,badBailout);
   ck(invalid.cutoff&&!invalid.escaped&&!invalid.pole&&!invalid.converged&&invalid.iterations==0&&closeValue(invalid.final_z,z),"NONFINITE_BAILOUT");
 }
 const auto last=clown_c::evaluate(3,2.,0.,true,0.,0.,1,2.);
 ck(last.escaped&&!last.cutoff&&!last.pole&&!last.converged&&last.iterations==1&&closeValue(last.final_z,4.),"LAST_STEP_ESCAPE");
 const auto cotEscape=clown_c::evaluate(5,-.7,0.,true,.4,0.,1,2.);
 ck(cotEscape.escaped&&!cotEscape.cutoff&&!cotEscape.pole&&cotEscape.iterations==1&&closeValue(cotEscape.final_z,-.224),"LAST_STEP_MOMENTUM_ESCAPE");
 const auto velEscape=clown_c::evaluate(6,C(0.,1.5),0.,true,2.,.6,1,2.);
 ck(velEscape.escaped&&!velEscape.cutoff&&!velEscape.pole&&velEscape.iterations==1&&closeValue(velEscape.final_z,C(0.,1.5)),"LAST_STEP_VELOCITY_ESCAPE");
 const auto boundary=clown_c::evaluate(3,0.,2.,true,0.,0.,1,2.);
 ck(!boundary.escaped&&!boundary.cutoff&&!boundary.converged&&boundary.iterations==1&&closeValue(boundary.final_z,2.),"BAILOUT_BOUNDARY_INCLUDED");
 ck(clown_c::evaluate(0,C(nan,0.),c,true,1.,0.,10,64.).cutoff,"NONFINITE_PIXEL");
 ck(!clown_c::prepare(10,c,true,1.,0.).valid,"INVALID_MODE");
 ck(!clown_c::prepare(6,c,true,1.,0.).valid,"DAMPING_DOMAIN");
 out<<"CLOWN_C_TEST="<<(good?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return good;
}
} // namespace clown_c_tests
