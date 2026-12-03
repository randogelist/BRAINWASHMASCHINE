#pragma once
#include "exposure_frame_cache.hpp"
#include <limits>
#include <ostream>

namespace exposure_cache_tests {
inline bool run(std::ostream& out) {
  using namespace amp;
  bool ok=true;int count=0;
  auto ck=[&](bool pass,const char* label){++count;if(!pass){ok=false;out<<"EXPOSURE_CACHE_TEST_FAIL="<<label<<'\n';}};
  ExposureFrameCache cache;
  State a=defaults(25,221),b=a;
  const std::vector<std::uint32_t> raw{0xff336699u,0x12abcdefu};
  ck(cache.put(a,2,1,.5,0,false,4,7,raw)!=nullptr,"PUT");
  b.displayExposure=.25;b.preset=-1;
  auto* hit=cache.find(b,2,1,.5,0,false,4,7);
  ck(hit&&hit->pixels==raw,"EXPOSURE_HIT");
  if(hit){auto pixels=hit->pixels;applyDisplayExposure(pixels,.25);
    const std::vector<std::uint32_t> expected{0xff0d1a26u,0x122b333cu};
    ck(pixels==expected&&hit->pixels==raw,"LUT_AND_RAW_UNCHANGED");
    auto twice=hit->pixels;applyDisplayExposure(twice,2.);
    const std::vector<std::uint32_t> direct{0xff66ccffu,0x12ffffffu};
    ck(twice==direct,"NO_CUMULATIVE_CLIPPING");
  } else {ck(false,"LUT_AND_RAW_UNCHANGED");ck(false,"NO_CUMULATIVE_CLIPPING");}
  b=a;b.c.real(b.c.real()+.1);ck(!cache.find(b,2,1,.5,0,false,4,7),"PARAM_INVALIDATION");
  b=a;b.cameras[0].span*=2;ck(!cache.find(b,2,1,.5,0,false,4,7),"CAMERA_INVALIDATION");
  b=a;b.rhExperiment.gain+=.1;ck(!cache.find(b,2,1,.5,0,false,4,7),"RH_INVALIDATION");
  ck(!cache.find(a,3,1,.5,0,false,4,7),"SIZE_INVALIDATION");
  ck(!cache.find(a,2,1,.6,0,false,4,7),"ASPECT_INVALIDATION");
  ck(!cache.find(a,2,1,.5,1,false,4,7),"STAGE_INVALIDATION");
  ck(!cache.find(a,2,1,.5,0,true,4,7),"BACKEND_INVALIDATION");
  ck(!cache.find(a,2,1,.5,0,false,5,7),"THREAD_INVALIDATION");
  ck(!cache.find(a,2,1,.5,0,false,4,8),"TUNING_INVALIDATION");
  b=a;b.rhLevel=std::numeric_limits<double>::quiet_NaN();auto c=b;
  ck(exposureSameState(b,c),"NAN_KEY_STABILITY");
  ck(cache.put(a,2,1,.5,1,false,4,7,raw)!=nullptr,"STAGE1");
  ck(cache.put(a,2,1,.5,2,false,4,7,raw)!=nullptr,"STAGE2");
  ck(cache.put(a,2,1,.5,3,false,4,7,raw)!=nullptr,"STAGE3");
  ck(cache.bytes==3*raw.size()*sizeof(std::uint32_t)&&cache.bytes<=ExposureFrameCache::limit,"LRU_BOUNDED");
  cache.clear();ck(cache.bytes==0&&!cache.find(a,2,1,.5,3,false,4,7),"CLEAR");
  out<<"EXPOSURE_CACHE_TEST="<<(ok?"PASS":"FAIL")<<" CHECKS="<<count<<'\n';
  return ok;
}
}
