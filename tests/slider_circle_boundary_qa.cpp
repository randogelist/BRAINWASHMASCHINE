#include "slider_circle.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <iostream>
#include <limits>
#include <random>

int main() {
    using slider_circle::Axis;
    constexpr double tau=6.283185307179586476925286766559;
    std::size_t checked=0,accepted=0,errors=0;
    std::mt19937_64 gen(492184);
    std::uniform_real_distribution<double> unit(0.,1.);
    for(int k=0;k<20000;++k) {
        const double xl=-100+200*unit(gen),yl=-100+200*unit(gen);
        const double xs=.001+200*unit(gen),ys=.001+200*unit(gen);
        const double u=unit(gen),v=unit(gen),r=.0001+.5*unit(gen);
        const Axis x{xl,xl+xs,xl+u*xs},y{yl,yl+ys,yl+v*ys};
        for(int orientation=0;orientation<4;++orientation) {
            const bool flip=(orientation&1)!=0,swap=(orientation&2)!=0;
            ++checked;
            if(!slider_circle::fits(x,y,r,flip,swap))continue;
            ++accepted;
            const auto start=slider_circle::initial(x,y,flip,swap);
            const std::complex<double> center=start-std::complex<double>(r,0.);
            double a=0,b=0;
            if(!slider_circle::map(x,y,start,a,b,flip,swap)||std::abs(a-x.value)>1e-10*(1+xs)||std::abs(b-y.value)>1e-10*(1+ys))++errors;
            for(int i=0;i<128;++i){
                const auto p=center+std::polar(r,tau*i/128.);
                if(!slider_circle::map(x,y,p,a,b,flip,swap)||a<x.lo-1e-10||a>x.hi+1e-10||b<y.lo-1e-10||b>y.hi+1e-10)++errors;
            }
        }
    }
    const Axis yLow{0,1,0},xMid{0,1,.5};
    if(slider_circle::fits(xMid,yLow,.1,false)||slider_circle::fits(xMid,yLow,.1,true)||!slider_circle::fits(xMid,yLow,.1,true,true))++errors;
    const Axis corner{0,1,0};
    for(int i=0;i<4;++i)if(slider_circle::fits(corner,corner,.1,(i&1)!=0,(i&2)!=0))++errors;
    const Axis huge{-std::numeric_limits<double>::max(),std::numeric_limits<double>::max(),0};
    if(slider_circle::valid(huge))++errors;
    std::cout<<"SLIDER_CIRCLE_RANDOM="<<checked<<" ACCEPTED="<<accepted<<" ERRORS="<<errors<<"\n";
    return errors?1:0;
}
