#pragma once
#include "slider_circle.hpp"
#include <ostream>
#include <limits>
namespace slider_circle_tests {
inline bool run(std::ostream& out) {
    int n=0,errors=0;
    auto ck=[&](bool ok,const char* name){++n;if(!ok){++errors;out<<"SLIDER_CIRCLE_FAIL="<<name<<'\n';}};
    using namespace slider_circle;
    const Axis x{-2,2,0},y{.2,3,1};double a=0,b=0;
    ck(fits(x,y,.1),"FIT_CENTER");ck(!fits(x,y,.5),"BOUND_Y");
    ck(!fits(Axis{0,1,0},y,.1),"BOUND_LEFT");ck(fits(Axis{0,1,0},y,.1,true),"FLIP_LEFT");
    ck(!fits(x,Axis{0,1,0},.1,true),"CORNER_OR_Y_BOUNDARY");
    ck(fits(x,Axis{0,1,0},.1,true,true),"Y_BOUNDARY_SWAPPED");
    ck(map(x,Axis{0,1,0},initial(x,Axis{0,1,0},true,true),a,b,true,true)&&a==0&&b==0,"SWAPPED_START");
    ck(!fits(Axis{0,1,0},Axis{0,1,0},.1,true,true),"CORNER_REJECT");
    ck(!valid(Axis{-1e308,1e308,0}),"OVERFLOW_SPAN");
    ck(!fits(x,y,0),"ZERO_REJECT");ck(!fits(x,y,std::numeric_limits<double>::quiet_NaN()),"NAN_REJECT");
    ck(map(x,y,initial(x,y),a,b)&&a==0&&std::abs(b-1)<1e-14,"INITIAL_MATCH");
    ck(map(Axis{0,1,0},y,initial(Axis{0,1,0},y,true),a,b,true)&&a==0,"FLIPPED_START");
    ck(!map(x,y,{-0.01,.5},a,b),"OUTSIDE_REJECT");
    constexpr double tau=6.2831853071795864769;
    bool bounds=true;
    for(int i=0;i<1000;++i){const double th=tau*i/1000.;
        bounds=bounds&&map(x,y,{normalize(x)-.1+.1*std::cos(th),normalize(y)+.1*std::sin(th)},a,b)&&a>=x.lo&&a<=x.hi&&b>=y.lo&&b<=y.hi;}
    ck(bounds,"BOUNDS_ALL_PHASES");
    out<<"SLIDER_CIRCLE_TEST="<<(errors?"FAIL":"PASS")<<" CHECKS="<<n<<'\n';return errors==0;
}
}
