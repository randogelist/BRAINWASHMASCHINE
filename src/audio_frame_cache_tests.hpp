#pragma once
#include "audio_frame_cache.hpp"
#include <iostream>
#include <limits>
namespace audio_frame_cache_tests {
struct Frame {
    std::uint64_t generation=0,stateRevision=0;
    int w=0,h=0,targetW=0,targetH=0,stride=1;
    std::vector<std::uint32_t> pixels;
};
inline std::unique_ptr<Frame> makeFrame(int w,int h,std::uint64_t generation=1,std::uint64_t revision=2) {
    auto p=std::make_unique<Frame>();p->w=p->targetW=w;p->h=p->targetH=h;
    p->generation=generation;p->stateRevision=revision;p->pixels.resize(std::size_t(w)*std::size_t(h));return p;
}
inline bool run(std::ostream& out) {
    int n=0,errors=0;
    auto ck=[&](bool ok,const char* name){++n;if(!ok){++errors;out<<"AUDIO_FRAME_CACHE_FAIL="<<name<<'\n';}};
    AudioFrameCache<Frame> c;
    ck(!c.plan(0,10),"ZERO_WIDTH");ck(!c.plan(10,0),"ZERO_HEIGHT");
    ck(!c.plan(1024,1024,48,1024),"TOO_LITTLE_MEMORY");
    ck(!c.plan(std::numeric_limits<int>::max(),std::numeric_limits<int>::max()),"HUGE_DIMENSIONS");
    ck(c.plan(100,50,48,20000u*7),"PLAN");ck(c.size()==7,"BUDGET_COUNT");
    ck(c.index(-1)==0,"LOW_INDEX");ck(c.index(.5)==3,"MID_INDEX");ck(c.index(1)==6,"HIGH_INDEX");
    ck(c.index(std::numeric_limits<double>::quiet_NaN())==0,"NAN_INDEX");
    ck(!c.put(0,makeFrame(100,50),2,2),"GENERATION_GUARD");
    ck(!c.put(0,makeFrame(100,50),1,3),"REVISION_GUARD");
    ck(!c.put(0,makeFrame(99,50),1,2),"WIDTH_GUARD");
    {auto p=makeFrame(100,50);p->targetH=49;ck(!c.put(0,std::move(p),1,2),"TARGET_GUARD");}
    {auto p=makeFrame(100,50);p->stride=2;ck(!c.put(0,std::move(p),1,2),"STRIDE_GUARD");}
    {auto p=makeFrame(100,50);p->pixels.pop_back();ck(!c.put(0,std::move(p),1,2),"PIXEL_COUNT");}
    for(std::size_t i=0;i<c.size();++i)ck(c.put(i,makeFrame(100,50),1,2),"PUT");
    ck(c.complete()&&c.populated()==7,"COMPLETE");ck(c.pixelBytes()<=20000u*7,"PIXEL_BUDGET");
    ck(!c.put(7,makeFrame(100,50),1,2),"INVALID_INDEX");
    ck(c.put(6,makeFrame(100,50),1,2)&&c.populated()==7,"REPLACE");
    c.clear();ck(!c.complete()&&c.size()==0&&!c.get(0)&&c.pixelBytes()==0,"CLEAR");
    ck(c.plan(1,1,1000,1000000)&&c.size()==128,"FRAME_LIMIT");
    ck(c.plan(1,1,2,8),"SMALL_PLAN");
    {auto p=makeFrame(1,1);p->pixels.reserve(3);ck(!c.put(0,std::move(p),1,2),"CAPACITY_BUDGET");}
    // The displayed image can share a cached frame without copying pixels.
    // Presentation metadata may change; content and state remain immutable.
    c.clear();ck(c.plan(2,2,2,32),"SHARED_PLAN");
    auto shared=std::shared_ptr<Frame>(makeFrame(2,2));
    shared->pixels[0]=0x12345678u;
    const auto* originalPixels=shared->pixels.data();
    ck(c.put(0,shared,1,2),"SHARED_PUT");
    auto displayed=c.getShared(0);
    ck(displayed&&displayed.get()==shared.get(),"SHARED_IDENTITY");
    ck(displayed->pixels.data()==originalPixels,"SHARED_PIXEL_STORAGE");
    displayed->generation=7;displayed->stateRevision=8;
    ck(c.get(0)->generation==7&&c.get(0)->stateRevision==8,"SHARED_PRESENTATION_REVISION");
    ck(c.put(0,makeFrame(2,2,3,4),3,4),"SHARED_REPLACE");
    ck(displayed->pixels.data()==originalPixels&&displayed->pixels[0]==0x12345678u,"SHARED_REPLACE_LIFETIME");
    c.clear();
    ck(displayed->pixels.data()==originalPixels&&displayed->pixels[0]==0x12345678u,"SHARED_CLEAR_LIFETIME");
    ck(!c.getShared(0),"SHARED_OUT_OF_RANGE");
    // GPU backing stores frame pixels elsewhere after upload. The RAM cache
    // retains one slot's scene metadata per texture, including above 128 slots.
    ck(c.planMetadata(2,2,512)&&c.size()==512,"GPU_METADATA_PLAN_512");
    ck(!c.putMetadata(0,std::shared_ptr<Frame>(makeFrame(2,2,8,2)),1,2),"GPU_METADATA_GENERATION_GUARD");
    ck(!c.putMetadata(0,std::shared_ptr<Frame>(makeFrame(2,2,1,7)),1,2),"GPU_METADATA_REVISION_GUARD");
    ck(!c.putMetadata(0,std::shared_ptr<Frame>(makeFrame(3,2)),1,2),"GPU_METADATA_DIMENSION_GUARD");
    bool metadataOk=true;
    for(std::size_t i=0;i<512;++i) {
        auto f=std::shared_ptr<Frame>(makeFrame(2,2));
        f->pixels[0]=static_cast<std::uint32_t>(i);
        metadataOk=metadataOk&&c.putMetadata(i,f,1,2);
        // The caller releases CPU pixel storage only after the GPU upload.
        std::vector<std::uint32_t>().swap(f->pixels);
    }
    ck(metadataOk&&c.complete()&&c.populated()==512,"GPU_METADATA_COMPLETE");
    ck(c.pixelBytes()==0&&c.get(511)&&c.get(511)->pixels.empty(),"GPU_METADATA_NO_RAM_PIXELS");
    ck(c.index(1.)==511&&c.index(.5)==256,"GPU_METADATA_INDEX");
    c.clear();ck(!c.complete()&&c.size()==0,"GPU_METADATA_CLEAR");
    out<<"AUDIO_FRAME_CACHE_TEST="<<(errors?"FAIL":"PASS")<<" CHECKS="<<n<<'\n';return errors==0;
}
}
