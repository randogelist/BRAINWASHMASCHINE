#include "slider_circle.hpp"
#include "audio_circle.hpp"
#include "audio_circle_cache.hpp"
#include <cmath>
#include <iostream>
#include <random>
int main(){
  constexpr double tau=6.283185307179586476925286766559;
  std::mt19937_64 g(196711);
  std::uniform_real_distribution<double> u(0.,1.);
  int plans=0,checks=0,errors=0;
  for(int trial=0;trial<2000;++trial){
    slider_circle::Axis x{-2,2,-2+4*u(g)},y{.1,4,.1+3.9*u(g)};
    const double r=.001+.16*u(g);
    bool found=false,flip=false,sw=false;
    for(int o=0;o<4&&!found;++o){flip=(o&1)!=0;sw=(o&2)!=0;found=slider_circle::fits(x,y,r,flip,sw);}
    if(!found)continue;
    ++plans;
    const auto p=slider_circle::initial(x,y,flip,sw);
    audio_circle::Motion m; audio_circle::Config cfg{r,.5,.5};
    if(!m.start(p,cfg,0.)){++errors;continue;}
    for(std::size_t n:{std::size_t(2),std::size_t(3),std::size_t(16),std::size_t(128)}){
      for(std::size_t k=0;k<n;++k){
        const double phase=audio_circle_cache::phaseAt(k,n);
        const auto cached=m.center()+std::polar(r,phase);
        double a=0,b=0;
        if(audio_circle_cache::nearestIndex(phase,n)!=k||!slider_circle::map(x,y,cached,a,b,flip,sw))++errors;
        audio_circle::Motion one; one.start(p,cfg,0.);
        auto live=one.advance(phase/(tau*cfg.base_hz),.5,false);
        double c=0,d=0;
        if(!slider_circle::map(x,y,live,c,d,flip,sw)||std::abs(a-c)>1e-10||std::abs(b-d)>1e-10)++errors;
        ++checks;
      }
    }
  }
  std::cout<<"SLIDER_CACHE_GEOMETRY_PLANS="<<plans<<" PHASES="<<checks<<" ERRORS="<<errors<<"\n";
  return errors?1:0;
}
