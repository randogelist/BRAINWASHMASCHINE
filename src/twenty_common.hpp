#pragma once
#include <algorithm>
#include <cmath>
#include <complex>
#include <limits>

namespace twenty_common {
using C = std::complex<double>;
struct Result {
  int iterations=0, basin=-1;
  bool escaped=false, converged=false, pole=false, field=false, cutoff=false;
  C final_z=0.;
  double trap=1e12, value=0.;
};
inline bool finite(C z) { return std::isfinite(z.real()) && std::isfinite(z.imag()); }
inline int limit(int n) { return std::max(1,std::min(4096,n)); }
inline double cutoff(double b) { return std::max(2.,std::min(1000.,b)); }
}
