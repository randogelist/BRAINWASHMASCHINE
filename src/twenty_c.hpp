#pragma once
// Five exploratory finite spectral and coupled dynamics.  These are numerical
// models for visualization, not certificates for any infinite problem.
#include "twenty_common.hpp"

namespace twenty_c {
using C = twenty_common::C;
using Result = twenty_common::Result;
inline bool uses_c(int i) { return i>=0 && i<=3; }
inline bool uses_lambda(int i) { return i==1 || i==2; }
inline bool finite(C z) { return twenty_common::finite(z); }
constexpr double pi=3.141592653589793238462643383279502884;

// A spectral transfer matrix has determinant one. Matrices are kept without
// projective rescaling: the displayed finite cutoff is on their actual norm.
struct Mat { C a,b,c,d; };
inline Mat mul(const Mat &a,const Mat &b) {
  return {a.a*b.a+a.b*b.c,a.a*b.b+a.b*b.d,
          a.c*b.a+a.d*b.c,a.c*b.b+a.d*b.d};
}
inline bool finite(const Mat &m) {
  return finite(m.a)&&finite(m.b)&&finite(m.c)&&finite(m.d);
}
inline double norm(const Mat &m) {
  return std::max({std::abs(m.a),std::abs(m.b),std::abs(m.c),std::abs(m.d)});
}
inline bool unit(C &p,C &q) {
  const double s=std::max(std::abs(p),std::abs(q));
  if(!std::isfinite(s) || s<1e-14)return false;
  p/=s;q/=s;return finite(p)&&finite(q);
}
inline double chordal(C p,C q,C r,C s) {
  const double d=std::hypot(std::abs(p),std::abs(q))*std::hypot(std::abs(r),std::abs(s));
  return d>0. ? std::abs(p*s-q*r)/d : std::numeric_limits<double>::infinity();
}
inline int phase_bin(C z,int buckets=12) {
  const double angle=std::arg(z);
  return std::clamp(int(std::floor(buckets*(angle+pi)/(2.*pi))),0,buckets-1);
}
inline C coordinate(C p,C q) { return std::abs(q)>1e-12 ? p/q : C(1e12,0.); }
inline C poly(C z) { return ((z-.5)*z-2.)*z+.5; }
inline int root_index(C z) {
  static const double roots[3]={-1.313099034263647,.24243097643596492,1.5706680578276822};
  int best=0;double d=std::abs(z-roots[0]);
  for(int i=1;i<3;++i){const double next=std::abs(z-roots[i]);if(next<d){best=i;d=next;}}
  return best;
}
inline int permutation(int a,int b,int c) {
  if(a==0 && b==1 && c==2)return 0;
  if(a==0 && b==2 && c==1)return 1;
  if(a==1 && b==0 && c==2)return 2;
  if(a==1 && b==2 && c==0)return 3;
  if(a==2 && b==0 && c==1)return 4;
  if(a==2 && b==1 && c==0)return 5;
  return -1;
}

inline Result evaluate(int index,C pixel,C c,double lambda,int iterations,double bailout) {
  Result out;
  const int max_iter=twenty_common::limit(iterations);
  const double cutoff=twenty_common::cutoff(bailout);
  if(index==0 || index==3) {
    // Two symbol substitutions; all updates use the previous matrices.
    // 0: A->AB, B->BA (Thue-Morse). 3: A->AB, B->AA (period doubling).
    Mat a{pixel-c,-1.,1.,0.},b{pixel+c,-1.,1.,0.};
    for(int k=0;k<max_iter;++k) {
      if(!finite(a)||!finite(b)||std::max(norm(a),norm(b))>cutoff){
        out.escaped=true;out.iterations=k;break;
      }
      out.trap=std::min(out.trap,std::max(norm(a),norm(b)));
      const Mat aa=mul(a,b),bb=index==0?mul(b,a):mul(a,a);
      a=aa;b=bb;out.iterations=k+1;
    }
    out.final_z=finite(a)?(a.a+a.d)*.5:pixel;
    return out;
  }
  if(index==1) {
    // Two coupled rational cavity updates. Both read the previous state.
    C x=pixel,y=0.,px=0.,py=0.;bool have_previous=false;
    for(int k=0;k<max_iter;++k) {
      if(!finite(x)||!finite(y)||std::max(std::abs(x),std::abs(y))>cutoff){
        out.escaped=true;out.iterations=k;break;
      }
      out.trap=std::min(out.trap,std::abs(x));
      const C dx=c-lambda*y,dy=c-x*x;
      if(!finite(dx)||!finite(dy)||std::abs(dx)<1e-12||std::abs(dy)<1e-12){
        out.pole=true;out.iterations=k;break;
      }
      const C nx=1./dx,ny=1./dy;
      if(!finite(nx)||!finite(ny)){out.pole=true;out.iterations=k;break;}
      const double size=1.+std::max({std::abs(nx),std::abs(ny),std::abs(x),std::abs(y)});
      const bool fixed=std::max(std::abs(nx-x),std::abs(ny-y))<1e-8*size;
      const bool two=have_previous && !fixed &&
        std::max(std::abs(nx-px),std::abs(ny-py))<1e-8*size;
      if(fixed||two){x=nx;y=ny;out.iterations=k+1;out.converged=true;
        out.basin=phase_bin(x)+(two?12:0);break;}
      px=x;py=y;have_previous=true;x=nx;y=ny;out.iterations=k+1;
    }
    out.final_z=x;return out;
  }
  if(index==2) {
    // Normalized homogeneous coordinates on CP1. In particular q=0 is
    // infinity, which remains a valid dynamical point, rather than a pole.
    C p=pixel,q=1.,pp=0.,pq=0.;bool have_previous=false;
    if(!unit(p,q)){out.pole=true;out.final_z=pixel;return out;}
    for(int k=0;k<max_iter;++k) {
      C np,nq;
      if(lambda==0.) {np=c;nq=1.;} // cancellation at z=+/-1 is removable
      else {const C d=p*p-q*q;np=c*d+lambda*p*q;nq=d;}
      if(!unit(np,nq)){out.pole=true;out.iterations=k;break;}
      const double d1=chordal(np,nq,p,q);
      const double d2=have_previous?chordal(np,nq,pp,pq):1.;
      out.trap=std::min(out.trap,std::min(d1,d2));
      const bool fixed=d1<1e-8,two=have_previous&&!fixed&&d2<1e-8;
      if(fixed||two){p=np;q=nq;out.converged=true;
        out.basin=phase_bin(coordinate(p,q))+(two?12:0);
        out.iterations=k+1;break;}
      pp=p;pq=q;have_previous=true;p=np;q=nq;out.iterations=k+1;
    }
    out.final_z=coordinate(p,q);return out;
  }
  if(index==4) {
    // Durand-Kerner simultaneous iterates for the characteristic polynomial of
    // J=[[0,1,0],[1,0,1],[0,1,1/2]]. Root labels are numerical observations.
    C r[3]={pixel,pixel+C(0.,.6),pixel-C(0.,.6)};
    const double cap=std::max(64.,cutoff);
    for(int k=0;k<max_iter;++k) {
      double extent=0.,residual=0.;bool all_finite=true;
      for(C v:r){all_finite=all_finite&&finite(v);extent=std::max(extent,std::abs(v));
        if(finite(v))residual=std::max(residual,std::abs(poly(v)));}
      if(!all_finite||extent>cap){out.escaped=true;out.iterations=k;break;}
      out.trap=std::min(out.trap,residual);
      if(residual<1e-8) {
        const int a=root_index(r[0]),b=root_index(r[1]),d=root_index(r[2]);
        const int order=permutation(a,b,d);
        if(order>=0){out.converged=true;out.basin=order;out.iterations=k;break;}
      }
      C next[3];bool valid=true;
      for(int j=0;j<3;++j){
        const C den=(r[j]-r[(j+1)%3])*(r[j]-r[(j+2)%3]);
        if(!finite(den)||std::abs(den)<1e-12){valid=false;break;}
        next[j]=r[j]-poly(r[j])/den;if(!finite(next[j])){valid=false;break;}
      }
      if(!valid){out.pole=true;out.iterations=k;break;}
      for(int j=0;j<3;++j)r[j]=next[j];out.iterations=k+1;
    }
    out.final_z=r[0];return out;
  }
  out.pole=true;out.final_z=pixel;return out;
}
} // namespace twenty_c
