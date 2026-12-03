#pragma once
#include "amp_core.hpp"
#include <array>
#include <cstring>
#include <cstdint>
#include <vector>

namespace amp {
// Exact bit comparisons preserve signed zero and allow identical NaNs to hit.
inline bool exposureSameDouble(double a,double b) { return std::memcmp(&a,&b,sizeof(double))==0; }
inline bool exposureSameComplex(C a,C b) {
    return exposureSameDouble(a.real(),b.real())&&exposureSameDouble(a.imag(),b.imag());
}
// Only UI-only preset and final display exposure are excluded. Unrelated
// family settings remain in the key as a conservative invalidation boundary.
// WORKFLOW[WF05] See workflow/worker_entry.hpp. Extend this semantic key for
// every new field affecting cached pixels. Preserve signed-zero distinctions
// for branch-sensitive maps; cancellation revisions are not semantic cache keys.
inline bool exposureSameState(const State& a,const State& b) {
    const auto eq=exposureSameDouble;
    if(a.family!=b.family||a.generation!=b.generation||a.method!=b.method||
       !exposureSameComplex(a.c,b.c)||!exposureSameComplex(a.alpha,b.alpha)||!exposureSameComplex(a.seed,b.seed)||
       a.plane!=b.plane||a.orbitMode!=b.orbitMode||a.palette!=b.palette||a.iterations!=b.iterations||
       !eq(a.hue,b.hue)||!eq(a.bands,b.bands)||!eq(a.spectralD,b.spectralD)||
       !eq(a.spectralWeight,b.spectralWeight)||a.spectralOrder!=b.spectralOrder||
       a.bkqrQuality!=b.bkqrQuality||a.bkqrPrecision!=b.bkqrPrecision||
       !eq(a.qqrhSlope,b.qqrhSlope)||!eq(a.qqrhScale,b.qqrhScale)||!eq(a.rhLevel,b.rhLevel))return false;
    const auto& e=a.rhExperiment; const auto& f=b.rhExperiment;
    if(e.map!=f.map||e.chart!=f.chart||e.coloring!=f.coloring||e.power!=f.power||
       !eq(e.gain,f.gain)||!eq(e.relaxation,f.relaxation)||!eq(e.memory,f.memory)||
       !eq(e.trapRadius,f.trapRadius)||!eq(e.trapAngle,f.trapAngle)||!eq(e.exposure,f.exposure)||
       !eq(e.frequency,f.frequency)||!eq(e.twist,f.twist)||!eq(e.blend,f.blend))return false;
    const auto& q=a.quantum; const auto& r=b.quantum;
    if(!eq(q.strength,r.strength)||!eq(q.kick,r.kick)||!eq(q.axisAzimuth,r.axisAzimuth)||
       !eq(q.axisElevation,r.axisElevation)||!eq(q.yaw,r.yaw)||!eq(q.pitch,r.pitch)||
       !eq(q.zoom,r.zoom)||!eq(q.exposure,r.exposure)||q.geometry!=r.geometry||
       q.samplePower!=r.samplePower||q.randomSeed!=r.randomSeed)return false;
    const auto& x=a.sphere;const auto& y=b.sphere;
    if(!eq(x.gap,y.gap)||!eq(x.lambdaLog,y.lambdaLog)||!eq(x.lambdaPhase,y.lambdaPhase)||!eq(x.boost,y.boost))return false;
    const auto& z=a.spin;const auto& t=b.spin;
    if(!eq(z.twist,t.twist)||!eq(z.tilt,t.tilt)||!eq(z.damping,t.damping)||z.burnPower!=t.burnPower||
       z.windowPower!=t.windowPower||z.gridPower!=t.gridPower||!eq(z.kMin,t.kMin)||!eq(z.kMax,t.kMax)||
       !eq(z.tauMin,t.tauMin)||!eq(z.tauMax,t.tauMax))return false;
    const auto& p=a.project;const auto& v=b.project;
    if(p.piTerms!=v.piTerms||p.piOffset!=v.piOffset||p.nseModes!=v.nseModes||p.grhDegree!=v.grhDegree||
       !eq(p.nseTime,v.nseTime)||!eq(p.nseSlope,v.nseSlope)||!eq(p.pcdProbability,v.pcdProbability)||
       !eq(p.grhRadius,v.grhRadius)||a.riemann.order!=b.riemann.order||!eq(a.riemann.anchor,b.riemann.anchor))return false;
    for(unsigned i=0;i<3;++i)if(!eq(a.cameras[i].x,b.cameras[i].x)||!eq(a.cameras[i].y,b.cameras[i].y)||
       !eq(a.cameras[i].span,b.cameras[i].span))return false;
    return true;
}

struct ExposureFrameCache {
    static constexpr std::size_t limit=64u*1024u*1024u;
    struct Entry {
        State state{};
        int width=0,height=0,stage=0;
        double aspect=0;
        bool gpu=false;
        unsigned threads=0;
        std::uint64_t tuningEpoch=0,stamp=0;
        std::vector<std::uint32_t> pixels;
    };
    std::array<Entry,3> entries{};
    std::uint64_t clock=0;
    std::size_t bytes=0;
    void clear() {for(auto& e:entries)e=Entry{};bytes=0;}
    Entry* find(const State& s,int w,int h,double aspect,int stage,bool gpu,unsigned threads,std::uint64_t epoch) {
        for(auto& e:entries)if(!e.pixels.empty()&&e.width==w&&e.height==h&&e.stage==stage&&
            exposureSameDouble(e.aspect,aspect)&&e.gpu==gpu&&e.threads==threads&&e.tuningEpoch==epoch&&
            exposureSameState(e.state,s)){e.stamp=++clock;return &e;}
        return nullptr;
    }
    Entry* put(const State& s,int w,int h,double aspect,int stage,bool gpu,unsigned threads,std::uint64_t epoch,
             const std::vector<std::uint32_t>& pixels) {
        const std::size_t size=pixels.size()*sizeof(std::uint32_t);
        if(pixels.empty()||size>limit)return nullptr;
        Entry* slot=nullptr;
        for(auto& e:entries)if(e.pixels.empty()){slot=&e;break;}
        if(!slot){slot=&entries[0];for(auto& e:entries)if(e.stamp<slot->stamp)slot=&e;}
        bytes-=slot->pixels.size()*sizeof(std::uint32_t);*slot=Entry{};
        while(bytes+size>limit){Entry* oldest=nullptr;for(auto& e:entries)
            if(&e!=slot&&!e.pixels.empty()&&(!oldest||e.stamp<oldest->stamp))oldest=&e;
            if(!oldest)break;bytes-=oldest->pixels.size()*sizeof(std::uint32_t);*oldest=Entry{};}
        slot->state=s;slot->width=w;slot->height=h;slot->aspect=aspect;slot->stage=stage;
        slot->gpu=gpu;slot->threads=threads;slot->tuningEpoch=epoch;slot->stamp=++clock;
        slot->pixels=pixels;bytes+=size;return slot;
    }
};
}
