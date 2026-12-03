#pragma once
#include "audio_circle_cache.hpp"
#include "audio_frame_cache.hpp"
#include <cmath>
#include <initializer_list>
#include <limits>
#include <ostream>
namespace audio_circle_cache_tests {
struct FrameLimitTestType {};
inline bool run(std::ostream& out) {
    using namespace audio_circle_cache;
    int count=0,fail=0;
    const auto ck=[&](bool ok,const char* name) { ++count; if(!ok) {++fail;out<<"AUDIO_CIRCLE_CACHE_FAIL="<<name<<'\n';} };
    ck(!validCount(0)&&!validCount(1)&&!validCount(maxFrames+1),"INVALID_COUNTS");
    ck(validCount(129)&&validCount(512)&&validCount(8192)&&validCount(65536),"GPU_COUNTS");
    ck(AudioFrameCache<FrameLimitTestType>::kDefaultFrames==128,"CPU_CAP_UNCHANGED");
    ck(nearestIndex(0,0)==0&&phaseAt(10,0)==0,"EMPTY_SAFE");
    ck(nearestIndex(std::numeric_limits<double>::quiet_NaN(),8)==0,"NAN_SAFE");
    ck(nearestIndex(std::numeric_limits<double>::infinity(),8)==0,"INFINITY_SAFE");
    ck(nearestIndex(0,8)==0&&nearestIndex(tau,8)==0&&nearestIndex(-tau,8)==0,"SEAM");
    ck(nearestIndex(tau*.99,8)==0&&nearestIndex(-tau*.01,8)==0,"ROUND_ACROSS_SEAM");
    ck(nearestIndex(-tau*.125,8)==7,"NEGATIVE_PHASE");
    for(std::size_t n:{std::size_t(2),std::size_t(3),std::size_t(8),std::size_t(127),std::size_t(128),std::size_t(512),std::size_t(8192),std::size_t(65536)}) {
        bool grid=true,period=true,error=true;
        for(std::size_t k=0;k<n;++k) {
            const double p=phaseAt(k,n);
            grid=grid&&nearestIndex(p,n)==k;
            period=period&&nearestIndex(p+tau,n)==k&&nearestIndex(p-tau,n)==k;
            const double perturb=.49*tau/double(n);
            error=error&&nearestIndex(p+perturb,n)==k&&nearestIndex(p-perturb,n)==k;
        }
        ck(grid,"GRID");ck(period,"PERIODIC");ck(error,"NEAREST");
    }
    out<<"AUDIO_CIRCLE_CACHE_TEST="<<(fail?"FAIL":"PASS")<<" CHECKS="<<count<<'\n';
    return fail==0;
}
}
