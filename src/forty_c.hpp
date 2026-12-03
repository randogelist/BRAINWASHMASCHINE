#pragma once
// Finite numerical spectral-dynamics experiments. No RH or zeta claim.
#include "twenty_common.hpp"
namespace forty_c {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool uses_c(int i) { return i>=0 && i<5; }
inline bool uses_lambda(int i) { return i>=0 && i<4; }
inline bool finite(C z) { return twenty_common::finite(z); }
constexpr double pi=3.141592653589793238462643383279502884;
inline bool normalize(C &p,C &q) {
  double s=std::max(std::abs(p),std::abs(q));
  if(!(s>1e-14)||!std::isfinite(s))return false;
  p/=s;q/=s;return finite(p)&&finite(q);
}
inline double chordal(C p,C q,C r,C s) {
  const double den=std::hypot(std::abs(p),std::abs(q))*std::hypot(std::abs(r),std::abs(s));
  return den>0.?std::abs(p*s-q*r)/den:std::numeric_limits<double>::infinity();
}
inline C coord(C p,C q) {return std::abs(q)>1e-12?p/q:C(1e12,0.);}
inline int phase(C z) { return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11); }
struct Mat {C a,b,c,d;};
inline Mat mul(Mat a,Mat b) {return {a.a*b.a+a.b*b.c,a.a*b.b+a.b*b.d,a.c*b.a+a.d*b.c,a.c*b.b+a.d*b.d};}
inline double norm(Mat m) {return std::max({std::abs(m.a),std::abs(m.b),std::abs(m.c),std::abs(m.d)});}
inline bool finite(Mat m) {return finite(m.a)&&finite(m.b)&&finite(m.c)&&finite(m.d);}
inline unsigned rudin_shapiro(unsigned n) {unsigned x=n&(n>>1u),parity=0;while(x){parity^=x&1u;x>>=1u;}return parity;}
inline C spectral_cubic(C z,double lambda,C c) {return .5*(z*z*z-(2.+lambda*lambda)*z-2.*lambda)+c;}

inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;const int limit=twenty_common::limit(iterations);
  const double cutoff=twenty_common::cutoff(bailout);
  if(index==0 || index==2) {
    // Homogeneous p:q with a removable-basepoint branch when lambda=0.
    // 0: z+c+lambda/z; 2: 1/(c-z-lambda*z^2).
    C p=pixel,q=1.,pp=0.,pq=0.;bool have_previous=false;
    if(!normalize(p,q)){out.pole=true;out.final_z=pixel;return out;}
    for(int k=0;k<limit;++k) {
      // For the parabolic map, this is a finite visualization cutoff, not
      // a proof of escape. q=0 is still the valid projective point infinity.
      if(index==0 && std::abs(q)>1e-14 && std::abs(p)>16.*std::abs(q)) {
        out.escaped=true;out.iterations=k;break;
      }
      C np,nq;
      if(index==0) {
        if(lambda==0.){np=p+c*q;nq=q;}
        else {np=p*p+c*p*q+lambda*q*q;nq=p*q;}
      } else {
        if(lambda==0.){np=q;nq=c*q-p;}
        else {np=q*q;nq=c*q*q-p*q-lambda*p*p;}
      }
      if(!normalize(np,nq)){out.pole=true;out.iterations=k;break;}
      const double d1=chordal(np,nq,p,q),d2=have_previous?chordal(np,nq,pp,pq):1.;
      out.trap=std::min(out.trap,std::min(d1,d2));
      const bool fixed=d1<1e-8,two=have_previous&&!fixed&&d2<1e-8;
      if(fixed||two) {p=np;q=nq;out.converged=true;out.iterations=k+1;
        out.basin=phase(coord(p,q))+(two?12:0);break;}
      pp=p;pq=q;have_previous=true;p=np;q=nq;out.iterations=k+1;
    }
    out.final_z=coord(p,q);return out;
  }
  if(index==1) {
    // Characteristic polynomial of real-symmetric triangle matrix
    // [[0,1,lambda],[1,0,1],[lambda,1,0]], scaled by 1/2 and shifted by c.
    C z=pixel;
    for(int k=0;k<limit;++k) {
      if(!finite(z)||std::abs(z)>cutoff){out.escaped=true;out.iterations=k;break;}
      out.trap=std::min(out.trap,std::abs(z));
      z=spectral_cubic(z,lambda,c);out.iterations=k+1;
    }
    out.final_z=z;return out;
  }
  if(index==3) {
    // Damped complex bilinear Rayleigh iteration, not Hermitian Rayleigh.
    // Vector v=(p,q), shift sigma, J=[[0,1],[1,1]].
    C p=1.,q=pixel,sigma=c;
    if(!normalize(p,q)){out.pole=true;out.final_z=pixel;return out;}
    const double roots[2]={(1.-std::sqrt(5.))/2.,(1.+std::sqrt(5.))/2.};
    for(int k=0;k<limit;++k) {
      if(!finite(sigma)||std::abs(sigma)>cutoff){out.escaped=true;out.iterations=k;break;}
      const double residual=std::hypot(std::abs(q-sigma*p),std::abs(p+q-sigma*q));
      out.trap=std::min(out.trap,residual);
      const int root=std::abs(sigma-roots[0])<std::abs(sigma-roots[1])?0:1;
      if(std::abs(sigma-roots[root])<1e-7 && residual<1e-7){out.converged=true;out.basin=root;out.iterations=k;break;}
      C np=(1.-sigma)*p-q,nq=-p-sigma*q;
      if(!normalize(np,nq)){out.pole=true;out.iterations=k;break;}
      const C den=np*np+nq*nq;
      if(!finite(den)||std::abs(den)<1e-12){out.pole=true;out.iterations=k;break;}
      const C rayleigh=(2.*np*nq+nq*nq)/den;
      if(!finite(rayleigh)){out.pole=true;out.iterations=k;break;}
      sigma+=lambda*(rayleigh-sigma);p=np;q=nq;out.iterations=k+1;
    }
    out.final_z=sigma;return out;
  }
  if(index==4) {
    // Rudin-Shapiro bit is parity of overlapping '11' blocks in binary k.
    // M is scaled at every step, and log_scale records the exact total scale
    // up to floating-point rounding; the growth cutoff is a finite diagnostic.
    Mat m{1.,0.,0.,1.};double log_scale=0.;
    const double limit_log=std::log(cutoff);
    for(int k=0;k<limit;++k) {
      const bool bit=rudin_shapiro(static_cast<unsigned>(k))!=0;
      const Mat t{pixel+(bit?c:-c),-1.,1.,0.};
      m=mul(t,m);const double size=norm(m);
      if(!finite(m)||!(size>1e-300)||!std::isfinite(size)){out.pole=true;out.iterations=k;break;}
      m.a/=size;m.b/=size;m.c/=size;m.d/=size;log_scale+=std::log(size);
      out.trap=std::min(out.trap,std::abs(log_scale));out.iterations=k+1;
      if(log_scale>limit_log){out.escaped=true;break;}
    }
    out.final_z=finite(m)?(m.a+m.d)*.5:pixel;return out;
  }
  out.pole=true;out.final_z=pixel;return out;
}
} // namespace forty_c
