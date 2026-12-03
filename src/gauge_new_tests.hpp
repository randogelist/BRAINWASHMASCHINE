#pragma once
#include "gauge_new.hpp"
#include <ostream>
#include <vector>

namespace gauge_new_tests {
using gauge_new::C;
inline bool close_val(double a,double b,double tol=1e-11){return std::abs(a-b)<=tol*(1.+std::abs(b));}
inline bool run(std::ostream& os){
 int checks=0;bool ok=true;
 auto ck=[&](bool p,const char* label){++checks;if(!p){ok=false;os<<"GAUGE_OPTICS_FAIL="<<label<<'\n';}};
 double log_i=0.,phase=0.;
 ck(gauge_new::optical(C(0.,0.),0,log_i,phase)&&close_val(log_i,0.)&&close_val(phase,0.),"EMPTY_PRODUCT");
 ck(gauge_new::optical(C(0.,0.),1,log_i,phase)&&close_val(std::exp(log_i),18./7.),"INTENSITY_N1_MAX");
 ck(gauge_new::optical(C(0.,0.),20,log_i,phase)&&close_val(log_i,20.*std::log(18./7.)),"INTENSITY_N20_MAX");
 ck(!gauge_new::optical(C(0.,gauge_new::pi),1,log_i,phase),"PHASE_ZERO_NUMERIC_GUARD");
 const auto iz=gauge_new::evaluate(0,C(0.,gauge_new::pi),0.,0.,1.,80,10.,true);
 ck(iz.cutoff&&!iz.pole&&!iz.field,"NEAR_ZERO_IS_NUMERICAL_CUTOFF");
 for(int n=0;n<=6;++n){
  const int side=1<<n;int count=0;double qsum=0.,q2sum=0.;
  std::vector<std::pair<int,int>> support;
  for(int a=0;a<side;++a)for(int b=0;b<side;++b)if(gauge_new::amplitude_bin(a,b,n)){
    support.emplace_back(a,b);++count;const double q=gauge_new::address_weight(a,b,n);qsum+=q;q2sum+=q*q;
  }
  int expected=1;for(int k=0;k<n;++k)expected*=3;
  ck(count==expected,"AMPLITUDE_CARDINALITY");
  ck(close_val(qsum,1.,2e-12),"WEIGHT_SUM");
  ck(close_val(q2sum,std::pow(.5,n),2e-12),"WEIGHT_SQUARE_SUM");
  const int r=side-1,w=2*r+1;std::vector<unsigned char> mark(std::size_t(w)*w,0);
  for(auto a:support)for(auto b:support)mark[std::size_t(a.first-b.first+r)*w+std::size_t(a.second-b.second+r)]=1;
  bool same=true;for(int x=-r;x<=r;++x)for(int y=-r;y<=r;++y)
   if(bool(mark[std::size_t(x+r)*w+std::size_t(y+r)])!=gauge_new::difference_bin(x,y,n))same=false;
  ck(same,"DIFFERENCE_HEXAGON_EXHAUSTIVE");
 }
 // At resolution 2^N the finite trigonometric polynomial has no nonzero
 // frequency multiple of the grid size; numerical discrete means are 1.
 for(int n=1;n<=4;++n){
  const int side=1<<n;double total=0.;
  for(int x=0;x<side;++x)for(int y=0;y<side;++y){
   if(gauge_new::optical(C(2.*gauge_new::pi*x/side,2.*gauge_new::pi*y/side),n,log_i,phase))total+=std::exp(log_i);
  }
  ck(close_val(total/(side*side),1.,2e-11),"DISCRETE_TORUS_MEAN");
 }
 const C point(.37,-.41);auto n1=gauge_new::evaluate(0,point,0.,-2.,7.,80,10.,true);
 auto n2=gauge_new::evaluate(0,point,0.,2.,7.,80,10.,true);
 ck(n1.field&&n2.field&&close_val(n1.value,n2.value)&&close_val(n1.trap,n2.trap),"NORMALIZED_GAUGE_INVARIANCE");
 auto raw1=gauge_new::evaluate(1,point,0.,0.,4.,80,10.,true);
 auto raw2=gauge_new::evaluate(1,point,0.,2.,4.,80,10.,true);
 ck(raw1.field&&raw2.field&&close_val(raw2.trap,100.*raw1.trap),"RAW_B_SCALE");
 auto rawmax=gauge_new::evaluate(1,C(0.,0.),0.,0.,20.,80,10.,true);
 ck(rawmax.field&&close_val(rawmax.trap,std::pow(9./14.,20))&&rawmax.value>0.,"RAW_DEPTH20_MAX");
 ck(close_val(std::pow(1./14.,2)+std::pow(4./14.,2)+std::pow(9./14.,2),.5),"SIBLING_L2");
 for(double x:{0.,1.,.3}){
  ck(gauge_new::interval_depth(x/196.,1)==1,"IFS_BRANCH_0");
  ck(gauge_new::interval_depth((16.*x+50.)/196.,1)==1,"IFS_BRANCH_1");
  ck(gauge_new::interval_depth((81.*x+115.)/196.,1)==1,"IFS_BRANCH_2");
 }
 ck(gauge_new::interval_depth(.15,1)==0&&gauge_new::interval_depth(.45,1)==0,"IFS_GAPS");
 ck(gauge_new::interval_depth(0.,12)==12&&gauge_new::interval_depth(1.,12)==12,"IFS_ENDPOINTS");
 auto product=gauge_new::evaluate(6,C(0.,1.),0.,0.,5.,80,10.,true);
 auto polar=gauge_new::evaluate(7,C(.25,0.),0.,0.,5.,80,10.,true);
 ck(product.field&&product.iterations==5,"IFS_PRODUCT_ENDPOINT");
 ck(polar.field&&polar.iterations==5,"IFS_POLAR_SEAM_ENDPOINT");
 ck(gauge_new::optical(C(.13,-.21),20,log_i,phase)&&std::isfinite(log_i),"DEPTH20_FINITE");
 os<<"GAUGE_OPTICS_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';return ok;
}
}
