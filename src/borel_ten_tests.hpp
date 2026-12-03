#pragma once
#include "borel_ten.hpp"
#include <ostream>
#include <complex>
#include <cmath>

namespace borel_ten_tests {
using C=std::complex<double>;
inline bool close_val(C a,C b,double tol=1e-9){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& out){
 int checks=0;bool ok=true;
 auto ck=[&](bool v,const char* name){++checks;if(!v){out<<"BOREL_TEN_FAIL="<<name<<'\n';ok=false;}};
 C h,dh,q;
 ck(borel_ten::jet_generator(0.,h,dh) && close_val(h,4./3.) && close_val(dh,5./3.),"JET_H0");
 auto r=borel_ten::evaluate(0,0.,0.,1.,4.,1,100.,true);
 ck(close_val(r.final_z,-.8),"JET_NEWTON_ZERO");
 ck(borel_ten::jet_generator(C(-.01,.02),h,dh) && std::isfinite(h.real()) && std::isfinite(dh.real()),"JET_COMPLEX_FINITE");
 ck(borel_kernels::borel(0.,q)&&close_val(q,1.),"BOREL_ZERO");
 ck(borel_kernels::borel(.08,q)&&close_val(q,.05218114912686993,1e-8),"BOREL_POSITIVE");
 ck(borel_kernels::borel(-.08,q)&&close_val(q,7.18477402204773,1e-8),"BOREL_NEGATIVE");
 ck(borel_kernels::borel(C(.1,.15),q)&&close_val(q,C(-.3721790248185471,.01367444997992593),1e-8),"BOREL_COMPLEX");
 ck(!borel_kernels::borel(C(-.3,0.),q),"BOREL_CUT");
 ck(borel_kernels::stieltjes(-1.,q)&&close_val(q,.31933569155588865,1e-7),"STIELTJES_REAL");
 ck(borel_kernels::stieltjes(C(0,1),q)&&close_val(q,C(.20529627173456125,.36863565864434916),1e-7),"STIELTJES_COMPLEX");
 ck(!borel_kernels::stieltjes(.5,q),"STIELTJES_CUT");
 ck(close_val(borel_ten::interp(0.,4),0.)&&close_val(borel_ten::interp(1.,4),1.),"INTERP_NORMALIZATION");
 ck(close_val(borel_ten::interp_derivative(C(1,1),4),0.)&&close_val(borel_ten::interp_derivative(2.,4),0.),"INTERP_CRITICALS");
 ck(close_val(borel_ten::interp(C(1,1),4),C(28./25.,8./25.)),"INTERP_VALUE");
 ck(close_val(borel_ten::majorant(0.),0.)&&close_val(borel_ten::majorant(-4.),0.),"MAJORANT_ROOTS");
 ck(close_val(borel_ten::dmajorant(.3),(borel_ten::majorant(.300001)-borel_ten::majorant(.299999))/.000002,1e-7),"MAJORANT_DERIVATIVE");
 r=borel_ten::evaluate(2,7./3.,0.,1.,4.,1,64.,true);
 ck(close_val(r.final_z,4.*2187./823543.),"FOLD_CRITICAL_VALUE");
 r=borel_ten::evaluate(2,10000.,C(.2,.3),.8,4.,1,8.,true);
 ck(!r.escaped&&!r.cutoff&&close_val(r.final_z,C(.2,.3),1e-8),"RATIONAL_INFINITY_RETURNS");
 r=borel_ten::evaluate(1,-.3,0.,1.,4.,1,64.,true);ck(r.cutoff&&!r.escaped,"BOREL_CUT_INDETERMINATE");
 r=borel_ten::evaluate(3,.5,0.,1.,4.,1,64.,true);ck(r.cutoff&&!r.escaped,"STIELTJES_CUT_INDETERMINATE");
 r=borel_ten::evaluate(4,125./99.,0.,1.,4.,1,64.,true);ck(close_val(r.final_z,std::exp(-125./198.)),"CUMULANT_CRITICAL_VALUE");
 r=borel_ten::evaluate(5,C(.2,.1),C(.3,-.2),.7,4.,1,64.,true);ck(close_val(r.final_z,C(.3,-.2)+.7*borel_ten::interp(C(.2,.1),4)),"INTERP_COUPLING");
 r=borel_ten::evaluate(7,10000.,C(.2,.3),1.,4.,1,8.,true);ck(!r.escaped&&!r.cutoff&&close_val(r.final_z,C(.2,.3)+std::exp(-.0001)),"ESSENTIAL_LARGE_RETURN");
 r=borel_ten::evaluate(8,C(.3,.1),C(.2,.3),.4,4.,1,64.,true);ck(close_val(r.final_z,.2),"MEMORY_FIRST_COORDINATE");
 {const C Z(.3,.1),W(.2,0),cc(.2,.3);const C w1=cc-.4*Z+W*W/((1.-Z)*(1.-W));
  r=borel_ten::evaluate(8,Z,cc,.4,4.,2,64.,true);ck(close_val(r.final_z,w1),"MEMORY_SECOND_COORDINATE");}
 r=borel_ten::evaluate(9,C(0.,0.),C(.2,.3),1.,.2,1,64.,true);ck(close_val(r.final_z,C(.2,.3)),"FOURIER_HEAT_ZERO");
 out<<"BOREL_TEN_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
}
