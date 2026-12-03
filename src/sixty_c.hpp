#pragma once
// Finite spectral/operator inspired dynamical systems; all output numerical.
#include "twenty_common.hpp"
namespace sixty_c {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool uses_c(int i) {return i>=0&&i<5;}
inline bool uses_lambda(int i) {return i>=0&&i<5;}
inline bool finite(C z) {return twenty_common::finite(z);}
constexpr double pi=3.141592653589793238462643383279502884;
inline bool normal(C &p,C &q) {
  double s=std::max(std::abs(p),std::abs(q));
  if(!(s>1e-14)||!std::isfinite(s))return false;
  p/=s;q/=s;return finite(p)&&finite(q);
}
inline double chordal(C p,C q,C r,C s) {
  double d=std::hypot(std::abs(p),std::abs(q))*std::hypot(std::abs(r),std::abs(s));
  return d>0.?std::abs(p*s-q*r)/d:std::numeric_limits<double>::infinity();
}
inline C coord(C p,C q){return std::abs(q)>1e-12?p/q:C(1e12,0.);}
inline int phase(C z){return std::clamp(int(std::floor(12.*(std::arg(z)+pi)/(2.*pi))),0,11);}
inline C gram_poly(C z){const C z2=z*z;return 35.*z2*z2-30.*z2+3.;}
inline C gram_deriv(C z){return 140.*z*z*z-60.*z;}
inline int nearest_gram_root(C z) {
  const double a=std::sqrt((15.-2.*std::sqrt(30.))/35.);
  const double b=std::sqrt((15.+2.*std::sqrt(30.))/35.);
  const double roots[4]={-b,-a,a,b};int best=0;double dist=std::abs(z-roots[0]);
  for(int i=1;i<4;++i){const double d=std::abs(z-roots[i]);if(d<dist){dist=d;best=i;}}
  return best;
}
inline int permutation_index(int a,int b,int c,int d){
  const int v[4]={a,b,c,d};int result=0;bool used[4]={false,false,false,false};
  for(int i=0;i<4;++i){if(v[i]<0||v[i]>=4||used[v[i]])return -1;int lower=0;
    for(int j=0;j<v[i];++j)if(!used[j])++lower;
    result=result*(4-i)+lower;used[v[i]]=true;
  }return result;
}
struct Mat{C a,b,c,d;};
inline Mat multiply(Mat a,Mat b){return {a.a*b.a+a.b*b.c,a.a*b.b+a.b*b.d,
                                         a.c*b.a+a.d*b.c,a.c*b.b+a.d*b.d};}
inline bool finite(Mat m){return finite(m.a)&&finite(m.b)&&finite(m.c)&&finite(m.d);}
inline double norm(Mat m){return std::max({std::abs(m.a),std::abs(m.b),std::abs(m.c),std::abs(m.d)});}
inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout){
  Result out;const int limit=twenty_common::limit(iterations);
  const double cutoff=twenty_common::cutoff(bailout);
  if(index==0||index==2){
    C z=pixel;const double r=std::sqrt(2.);
    for(int k=0;k<limit;++k){
      if(!finite(z)||std::abs(z)>cutoff){out.escaped=true;out.iterations=k;break;}
      out.trap=std::min(out.trap,std::abs(z));
      if(lambda==0.)z=index==0?z+c:z*z-2.+c;
      else if(index==0){
        if(std::min({std::abs(z+r),std::abs(z),std::abs(z-r)})<1e-12){out.pole=true;out.iterations=k;break;}
        z=z+c-lambda*(1./(z+r)+1./z+1./(z-r));
      }else{
        if(std::abs(z-1.)<1e-12){out.pole=true;out.iterations=k;break;}
        z=z*z-2.+c+lambda/(z-1.);
      }
      out.iterations=k+1;
    }out.final_z=z;return out;
  }
  if(index==1){
    // Cayley of a quadratic, on CP1: q=0 is valid infinity.
    C p=pixel,q=1.,pp=0.,pq=0.;bool have_previous=false;
    if(!normal(p,q)){out.pole=true;out.final_z=pixel;return out;}
    for(int k=0;k<limit;++k){
      const C w=p*p+lambda*p*q+c*q*q;
      C np=w-C(0.,1.)*q*q,nq=w+C(0.,1.)*q*q;
      if(!normal(np,nq)){out.pole=true;out.iterations=k;break;}
      const double d1=chordal(np,nq,p,q),d2=have_previous?chordal(np,nq,pp,pq):1.;
      out.trap=std::min(out.trap,std::min(d1,d2));
      const bool fixed=d1<1e-8,two=have_previous&&!fixed&&d2<1e-8;
      if(fixed||two){p=np;q=nq;out.converged=true;out.iterations=k+1;
        out.basin=phase(coord(p,q))+(two?12:0);break;}
      pp=p;pq=q;have_previous=true;p=np;q=nq;out.iterations=k+1;
    }out.final_z=coord(p,q);return out;
  }
  if(index==3){
    // Simultaneous, complex Aberth iteration. The polynomial is a constant
    // multiple of the fourth Legendre polynomial for Lebesgue measure [-1,1].
    C roots[4]={pixel+c+.8,pixel+c+C(0.,.8),pixel+c-.8,pixel+c-C(0.,.8)};
    const double cap=std::max(64.,cutoff);
    for(int k=0;k<limit;++k){
      double extent=0.,residual=0.;bool ok=true;
      for(C r:roots){ok=ok&&finite(r);extent=std::max(extent,std::abs(r));
        if(finite(r))residual=std::max(residual,std::abs(gram_poly(r)));}
      if(!ok||extent>cap){out.escaped=true;out.iterations=k;break;}
      out.trap=std::min(out.trap,residual);
      if(residual<1e-8){
        const int order=permutation_index(nearest_gram_root(roots[0]),nearest_gram_root(roots[1]),
                                          nearest_gram_root(roots[2]),nearest_gram_root(roots[3]));
        if(order>=0){out.converged=true;out.basin=order;out.iterations=k;break;}
      }
      C next[4];bool valid=true;
      for(int j=0;j<4;++j){
        const C p=gram_poly(roots[j]),deriv=gram_deriv(roots[j]);
        if(!finite(p)||!finite(deriv)||std::abs(deriv)<1e-12){valid=false;break;}
        const C newton=p/deriv;C s=0.;
        for(int m=0;m<4;++m)if(m!=j){const C d=roots[j]-roots[m];
          if(std::abs(d)<1e-12||!finite(d)){valid=false;break;}s+=1./d;}
        if(!valid)break;
        const C denominator=1.-newton*s;
        if(!finite(denominator)||std::abs(denominator)<1e-12){valid=false;break;}
        next[j]=roots[j]-(1.+lambda)*newton/denominator;
        if(!finite(next[j])){valid=false;break;}
      }
      if(!valid){out.pole=true;out.iterations=k;break;}
      for(int j=0;j<4;++j)roots[j]=next[j];out.iterations=k+1;
    }out.final_z=roots[0];return out;
  }
  if(index==4){
    // A,T have determinant one: T -> A*T^2. The norm cutoff is a finite
    // numerical classifier and not a proof of asymptotic escape.
    Mat t{pixel-lambda,-1.,1.,0.},a{1.,c,0.,1.};
    for(int k=0;k<limit;++k){
      if(!finite(t)||norm(t)>cutoff){out.escaped=true;out.iterations=k;break;}
      out.trap=std::min(out.trap,norm(t));t=multiply(a,multiply(t,t));out.iterations=k+1;
    }out.final_z=finite(t)?(t.a+t.d)*.5:pixel;return out;
  }
  out.pole=true;out.final_z=pixel;return out;
}
} // namespace sixty_c
