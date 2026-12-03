#pragma once
#include "output_quality.hpp"
#include <limits>
#include <ostream>

namespace output_quality_tests {
inline bool run(std::ostream& out) {
    using namespace output_quality;
    int checks=0,failures=0;
    auto ck=[&](bool pass,const char* name){++checks;if(!pass){++failures;out<<"OUTPUT_QUALITY_TEST_FAIL="<<name<<'\n';}};
    Settings q;auto r=evaluate(q,1280,720);
    ck(r.ok&&r.width==1920&&r.height==1080&&r.samples==2,"DEFAULT");
    r=evaluate(q,2560,1440);ck(r.ok&&r.width==2560&&r.height==1440,"AUTO_LARGER_VIEW");
    const int widths[]={1280,1920,2560,3840};
    for(int i=1;i<=4;++i)for(int s=1;s<=3;++s) {
        q.widthIndex=i;q.samples=s;r=evaluate(q,1600,900);
        ck(r.ok&&r.width==widths[i-1]&&r.height==widths[i-1]*9/16&&r.samples==s,"PRESET");
    }
    q.widthIndex=1;q.samples=1;r=evaluate(q,3,2);
    ck(r.ok&&r.width==1280&&r.height==853,"ASPECT_ROUNDING");
    r=evaluate(q,8192,1);ck(r.ok&&r.height==1,"ONE_PIXEL_HEIGHT");
    q.widthIndex=0;r=evaluate(q,8192,4096);
    ck(r.ok&&std::uint64_t(r.width)*r.height==32ull*1024*1024,"MAX_PIXELS_ACCEPTED");
    r=evaluate(q,8192,4097);ck(!r.ok,"PIXEL_BUDGET");
    r=evaluate(q,8193,100);ck(!r.ok,"WIDTH_LIMIT");
    r=evaluate(q,1,5);ck(!r.ok,"HEIGHT_LIMIT");
    r=evaluate(q,0,500);ck(!r.ok,"ZERO_WIDTH");
    r=evaluate(q,500,0);ck(!r.ok,"ZERO_HEIGHT");
    r=evaluate(q,-1,1);ck(!r.ok,"NEGATIVE");
    r=evaluate(q,1,(std::numeric_limits<int>::max)());ck(!r.ok,"EXTREME_TALL");
    r=evaluate(q,(std::numeric_limits<int>::max)(),1);ck(!r.ok,"EXTREME_WIDE");
    q.widthIndex=-1;ck(!evaluate(q,500,500).ok,"INVALID_WIDTH_LOW");
    q.widthIndex=5;ck(!evaluate(q,500,500).ok,"INVALID_WIDTH_HIGH");
    q.widthIndex=0;q.samples=0;ck(!evaluate(q,500,500).ok,"INVALID_SAMPLES_LOW");
    q.samples=4;ck(!evaluate(q,500,500).ok,"INVALID_SAMPLES_HIGH");
    out<<"OUTPUT_QUALITY_TEST="<<(failures?"FAIL":"PASS")<<" CHECKS="<<checks<<'\n';
    return failures==0;
}
}
