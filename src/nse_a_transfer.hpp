#pragma once
// Finite numerical portraits derived from Fefferman-A initial-jet data.
// The trace substitution and kicks are additional dynamics, not NSE time.
#include "twenty_common.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace a_transfer {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline bool finite(C v) { return twenty_common::finite(v); }
inline bool uses_c(int i) { return i==1 || i==2; }
inline bool uses_lambda(int i) { return i==0 || i==1; }

// Symmetric J_2: alpha0=25, alpha1=755/9, hopping=sqrt(495).
// A Fibonacci continuation with these two diagonals is a separately chosen
// infinite operator, not the original A moment measure. The trace map below
// uses the standard spectral line ((eta-v)/2, eta/2, 1).
inline Result fibonacci_trace(C energy, double strength, int iterations, double bailout) {
  Result out; out.final_z=energy;
  if(!finite(energy)||!std::isfinite(strength)){out.pole=true;return out;}
  const double hopping=std::sqrt(495.);
  const double v=strength*(530. / (27.*std::sqrt(55.)));
  const C eta=(energy-25.)/hopping;
  C x=(eta-v)/2.,y=eta/2.,z=1.;
  const double cap=twenty_common::cutoff(bailout);
  const int limit=twenty_common::limit(iterations);
  for(int n=0;n<limit;++n) {
    if(!finite(x)||!finite(y)||!finite(z)||
       std::max({std::abs(x),std::abs(y),std::abs(z)})>cap) {
      out.escaped=true;out.iterations=n;break;
    }
    out.trap=std::min(out.trap,std::min({std::abs(x),std::abs(y),std::abs(z)}));
    const C next=2.*x*y-z;
    z=y;y=x;x=next;out.iterations=n+1;
    if(!finite(x)||std::abs(x)>cap) {out.escaped=true;break;}
  }
  out.final_z=x; return out;
}

// phi(s)=exp(-s)/(1+s); these formulas are used only on s>=0.
inline double phi_prime(double s) {
  const double den=1.+s;
  return -std::exp(-s)*(s+2.)/(den*den);
}
inline double axis_hamiltonian_derivative(double x) {
  const double s=2.*x, den=1.+s;
  return 4.*std::exp(-s)*(((s+3.)*s+2.)*s-2.)/(den*den*den);
}
inline double stream_hamiltonian(double x,double axial,double amplitude) {
  return 4.*amplitude*x*phi_prime(2.*x+axial*axial);
}

// Synthetic composition of A(z)=phi(z^2), B(X)=4X phi'(2X).
// Two exact shears: X'=X-kappa A'(z), z'=z+tau B'(X').
// Its determinant is one before the numerical physical-domain exit test.
inline Result kicked(C pixel, double tau, double kappa, int iterations, double bailout) {
  Result out; out.final_z=pixel;
  if(!finite(pixel)||!std::isfinite(tau)||!std::isfinite(kappa)){
    out.pole=true;return out;
  }
  double x=pixel.real(),axial=pixel.imag();
  const double cap=twenty_common::cutoff(bailout);
  const int limit=twenty_common::limit(iterations);
  for(int n=0;n<limit;++n) {
    if(!std::isfinite(x)||!std::isfinite(axial)||x<0.||x>cap||std::abs(axial)>cap) {
      out.escaped=true;out.iterations=n;break;
    }
    out.trap=std::min(out.trap,std::hypot(x-.2606898534,axial));
    const double sq=axial*axial;
    // x_new = x - kappa A'(axial), A'=2 axial phi'(axial^2).
    const double nx=x-2.*kappa*axial*phi_prime(sq);
    if(!std::isfinite(nx)||nx<0.||nx>cap){
      x=nx;out.escaped=true;out.iterations=n+1;break;
    }
    const double nz=axial+tau*axis_hamiltonian_derivative(nx);
    x=nx;axial=nz;out.iterations=n+1;
    if(!std::isfinite(axial)||std::abs(axial)>cap){out.escaped=true;break;}
  }
  out.final_z=C(x,axial);
  if(!finite(out.final_z)){out.escaped=true;}
  return out;
}

// Diagnostic only: instantaneous stream Hamiltonian for the actual datum.
// No physical time stepping or fractal classification is asserted here.
inline Result frozen_stream(C pixel, double amplitude) {
  Result out;out.final_z=pixel;
  if(!finite(pixel)||!std::isfinite(amplitude)){out.pole=true;return out;}
  const double x=pixel.real(),axial=pixel.imag();
  if(x<0.){out.escaped=true;return out;}
  const double h=stream_hamiltonian(x,axial,amplitude);
  if(!std::isfinite(h)){out.pole=true;return out;}
  out.field=true;out.value=.5+.45*std::tanh(h);return out;
}
inline Result evaluate(int i,C pixel,C c,double lambda,int iterations,double bailout) {
  if(i==0)return fibonacci_trace(pixel,lambda,iterations,bailout);
  if(i==1)return kicked(pixel,c.real(),lambda,iterations,bailout);
  if(i==2)return frozen_stream(pixel,c.real());
  Result out;out.final_z=pixel;out.pole=true;return out;
}
} // namespace a_transfer
