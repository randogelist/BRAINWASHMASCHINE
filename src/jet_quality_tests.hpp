#pragma once
#include "feff_a_borel_mirror.hpp"
#include "a_thue_cantor.hpp"
#include "a_fourier_stream.hpp"
#include <cmath>
#include <complex>
#include <ostream>

namespace jet_quality_tests {
using C=std::complex<double>;
inline bool close_value(C x,C y,double tol=1e-10) {return std::abs(x-y)<=tol*(1.+std::abs(y));}
struct Mat { C a,b,c,d; };
inline Mat mul(Mat x,Mat y) {return {x.a*y.a+x.b*y.c,x.a*y.b+x.b*y.d,x.c*y.a+x.d*y.c,x.c*y.b+x.d*y.d};}
inline C trace(Mat a) {return a.a+a.d;}
inline bool run(std::ostream& out) {
  int n=0,fail=0; auto check=[&](bool ok,const char* name){++n;if(!ok){++fail;out<<"JET_TEST_FAIL="<<name<<'\n';}};
  C h0,h1; double err0=0,err1=0;
  check(feff_a_borel_mirror::approx_h(C(0,0),h0,&err0)&&std::abs(h0.real()-0.69662771539052189)<1e-11&&std::abs(h0.imag())<1e-14,"BOREL_H_ZERO");
  check(feff_a_borel_mirror::approx_h(C(1,0),h1,&err1)&&std::abs(h1.real()-(2./3.)*(1.-2./std::exp(1.)))<1e-12,"BOREL_H_ONE");
  C hp,hm;double h=1e-5;
  check(feff_a_borel_mirror::approx_h(C(1+h,0),hp)&&feff_a_borel_mirror::approx_h(C(1-h,0),hm)&&
    std::abs((hp.real()-hm.real())/(2*h)+(5./3.)*(2.-5./std::exp(1.)))<1e-9,"BOREL_DERIVATIVE_ONE");
  for(C w:{C(.2,.3),C(-.7,.4),C(.8,-.1),C(0,.5)}) {
    C f,g,p; const double lambda=.22;
    bool ok=feff_a_borel_mirror::step(0,w,0,lambda,f)&&feff_a_borel_mirror::step(0,-w,0,lambda,g)&&feff_a_borel_mirror::step(1,w*w,0,lambda,p);
    check(ok&&close_value(f+g,2.*w*w),"BOREL_EVEN_PART");
    check(ok&&close_value(f*g,p,5e-10),"BOREL_MIRROR_PRODUCT");
  }
  C z(3.,-1.),q;check(feff_a_borel_mirror::step(0,z,C(.1,.2),0,q)&&close_value(q,z*z+C(.1,.2)),"BOREL_ZERO_COUPLING");
  for(double y:{-1.3,0.,2.5}) {
    auto t=a_thue_cantor::critical_plane(C(0,y),2,100);
    check(close_value(t.final_z,C(2,2)),"THUE_CRITICAL_X");
    auto u=a_thue_cantor::critical_plane(C(y,2),1,100);
    check(close_value(u.final_z,C(2,2)),"THUE_CRITICAL_Y");
  }
  { C eta(.55,.02);double b=std::sqrt(495.),v=a_thue_cantor::coupling0;C energy=25.+b*eta;
    Mat a{eta,-1.,1.,0.},bb{eta-v,-1.,1.,0.};
    for(int i=0;i<3;++i){Mat aa=mul(a,bb),bc=mul(bb,a);a=aa;bb=bc;}
    auto t=a_thue_cantor::energy_trace(energy,1.,1,1000);
    check(!t.pole&&close_value(t.final_z,trace(a),1e-9),"THUE_MATRIX_TRACE");
  }
  { auto a=a_thue_cantor::discriminant_cantor(C(0,0),0,3);check(!a.escaped&&close_value(a.final_z,C(2,0)),"CANTOR_G0");
    double gamma=2.+a_thue_cantor::invariant0,R=.5*(1.+std::sqrt(1.+4.*gamma));
    auto f=a_thue_cantor::discriminant_cantor(C(R,0),1,12); check(!f.escaped&&close_value(f.final_z,C(R,0),1e-7),"CANTOR_FIXED_RADIUS");
    auto o=a_thue_cantor::discriminant_cantor(C(R+.1,0),1,1); check(o.escaped,"CANTOR_OUTSIDE_RADIUS");
  }
  { C value,deriv;double mass;
    check(a_fourier_stream::theta(C(0,0),value,deriv,mass)&&std::abs(value.real()-0.01087076066623836)<1e-13&&std::abs(deriv.real()+0.0019296049332345766)<1e-13,"FOURIER_THETA_ZERO");
    check(a_fourier_stream::theta(C(.3,.7),value,deriv,mass)&&close_value(value,C(.01022331262796331,-.0012717061452218203),1e-11)&&close_value(deriv,C(-.0018054052976307243,.00024190341589181973),1e-11),"FOURIER_THETA_COMPLEX");
    check(a_fourier_stream::theta(C(8.75585061,37.77796417),value,deriv,mass)&&std::abs(value)<1e-11,"FOURIER_COMPLEX_ROOT_CROSSCHECK");
    check(!a_fourier_stream::theta(C(0,81),value,deriv,mass),"FOURIER_QUADRATURE_DOMAIN");
    for(int m:{2,3})for(C w:{C(.5,.3),C(-.7,.4),C(1.4,-.2)}) {
      auto a=a_fourier_stream::fourier_newton(w,m,false,1);
      auto b=a_fourier_stream::fourier_newton(w*w,m,true,1);
      check(!a.pole&&!b.pole&&close_value(a.final_z*a.final_z,b.final_z,1e-9),"FOURIER_SQUARE_INTERTWINING");
    }
    for(C sig:{C(-.5,0),C(.2,.3)})for(C w:{C(0,0),C(1.,.2),C(-3.,.4),C(20.,1.)}) {
      const C aa=w+1.,bb=w+2.,D=w+sig*.5*std::exp(w)*aa*aa/bb;
      const C Dp=1.+sig*.5*std::exp(w)*aa*(w*w+4.*w+5.)/(bb*bb);
      auto p=a_fourier_stream::stream_newton(w,sig,1,1000);
      check(!p.pole&&!p.escaped&&close_value(p.final_z,w-D/Dp,1e-9),"STREAM_INDEPENDENT_NEWTON");
    }
    auto p=a_fourier_stream::stream_newton(C(20.,1.),C(1e-14,0),1,1000);
    check(!p.pole,"STREAM_SMALL_SIGMA_NUMERICS");
    auto q=a_fourier_stream::stream_newton(C(1,0),C(0,0),2,1000);
    check(q.converged&&!q.pole&&close_value(q.final_z,0.),"STREAM_SIGMA_ZERO");
    auto col=a_fourier_stream::stream_newton(C(a_fourier_stream::collision_s,0),C(a_fourier_stream::collision_sigma,0),2,1000);
    check(col.converged&&!col.pole,"STREAM_DOUBLE_ROOT_COLLISION");
  }
  out<<"JET_QUALITY_TEST="<<(fail?"FAIL":"PASS")<<" CHECKS="<<n<<'\n';return fail==0;
}
}
