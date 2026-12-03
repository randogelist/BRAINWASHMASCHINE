#pragma once
#include "qft_types.hpp"
#include "qft_weyl.hpp"
#include "qft_phase.hpp"
#include "qft_five_new.hpp"
#include "qft_gravity_five.hpp"
#include "qft_gravity_ten.hpp"
#include "qft_quantum_geometry_ten.hpp"
#include "qft_geometry_new_ten.hpp"
#include "qft_subcritical_ten.hpp"
#include "qft_subcritical_next_ten.hpp"
#include "qft_gpu.hpp"
#include "render_workers.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <functional>
#include <limits>
#include <mutex>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <thread>
#include <vector>

namespace qft {
namespace render_detail {
constexpr std::uint32_t Dark=0xff080c16u;
inline double sat(double v){return std::clamp(v,0.0,1.0);}
inline std::uint32_t rgb(double r,double g,double b) {
    auto chan=[](double v){return static_cast<std::uint32_t>(std::floor(sat(v)*255+.5));};
    return 0xff000000u|(chan(r)<<16)|(chan(g)<<8)|chan(b);
}
inline std::uint32_t hsv(double h,double s,double v){
    if(!std::isfinite(h)||!std::isfinite(v))return Dark;
    h-=std::floor(h);s=sat(s);v=sat(v);
    auto ch=[&](double offset){double x=h+offset;x-=std::floor(x);
        return v*((1-s)+s*sat(std::abs(x*6-3)-1));};
    return rgb(ch(0),ch(2.0/3),ch(1.0/3));
}
inline bool neutralPhaseGrade(const ViewSettings& v){
    return v.colorCycles==1&&v.colorShift==0&&v.colorSaturation==1&&
        v.colorGamma==1&&v.colorBlack==0&&v.colorWhite==1;
}
inline std::uint32_t gradePhasePixel(std::uint32_t pixel,const ViewSettings& v){
    if(neutralPhaseGrade(v))return pixel;
    const double r=double((pixel>>16)&255)/255.0;
    const double g=double((pixel>>8)&255)/255.0;
    const double b=double(pixel&255)/255.0;
    const double hi=std::max({r,g,b}),lo=std::min({r,g,b}),delta=hi-lo;
    double h=0,s=0;
    if(delta>1e-15&&hi>1e-15){
        s=delta/hi;
        if(hi==r)h=(g-b)/delta;
        else if(hi==g)h=2+(b-r)/delta;
        else h=4+(r-g)/delta;
        h/=6;
    }
    h=h*v.colorCycles+v.colorShift/(2*Pi);
    s=sat(s*v.colorSaturation);
    double value=sat((hi-v.colorBlack)/std::max(1e-12,v.colorWhite-v.colorBlack));
    value=std::pow(value,v.colorGamma);
    return hsv(h,s,value);
}
inline void gradePhasePixels(std::vector<std::uint32_t>& pixels,const ViewSettings& v){
    if(neutralPhaseGrade(v))return;
    for(auto& pixel:pixels)pixel=gradePhasePixel(pixel,v);
}
inline std::uint32_t phaseColor(C z,double gain,double scale){
    const double a=std::abs(z);
    if(!(a>1e-12)||!std::isfinite(a))return Dark;
    return hsv(std::arg(z)/(2*Pi)+.5,.82,.07+.93*(1-std::exp(-gain*scale*std::log1p(a))));
}
inline std::uint32_t weylPixel(const RenderRequest& r,int x,int y){
    const auto& settings=r.settings.view;
    const C z=worldAt(settings.camera,x,y,r.width,r.height);
    const Vector state=qft::apply(r.snapshot.propagator,encode(z));
    const WeylObservables o=observe(state,z,r.snapshot.weylTime,settings.selectedShell);
    const double gain=settings.gain;
    const int view=settings.observable;
    switch(view){
    case 0:return phaseColor(o.meanA,gain,.7);
    case 1:return phaseColor(o.returnAmplitude,gain,1.6);
    case 2:{const double p=sat(std::norm(o.returnAmplitude));
        return hsv(.63-.13*p,.75,.035+.965*(1-std::exp(-gain*2*p)));}
    case 3:{const double t=sat(o.meanN/31);
        return hsv(.68-.65*t,.82,.04+.96*(1-std::exp(-gain*3*t)));}
    case 4:return phaseColor(state[std::clamp(settings.selectedShell,0,Levels-1)]/
        std::sqrt(std::max(o.norm,1e-30)),gain,3.5);
    case 5:{const double t=1-std::exp(-gain*24*sat(o.baselineDefect));
        return hsv(.62-.6*t,.84,.025+.975*t);}
    case 6:{const double t=1-std::exp(-gain*4*std::max(0.0,o.gaussianDefect));
        return hsv(.57-.55*t,.84,.025+.975*t);}
    case 7:return phaseColor(o.m4,gain,.32);
    case 8:return phaseColor(o.m6,gain,.22);
    case 9:return phaseColor(o.m6*std::conj(o.m4),gain,.15);
    case 10:return phaseColor(o.m8,gain,.15);
    case 11:return phaseColor(o.triad468,gain,.055);
    case 12:return phaseColor(o.triad448,gain,.075);
    case 13:{const double t=sat(o.evenMass),v=std::min(1.0,.25+.75*gain);
        return rgb((.98*(1-t)+.12*t)*v,(.39*(1-t)+.78*t)*v,(.18*(1-t)+.95*t)*v);}
    default:return Dark;
    }
}
inline std::uint32_t phaseAt(C seed,int mode,const Settings& settings){
    const int view=settings.view.observable;
    if(view>=55&&view<=64){
        // Derived finite-map certificates, generation 56..65.  Uses the same
        // accepted-step time plan as QFT-SUB I, without modifying its dynamics.
        const int kind=view-55;
        const auto d=subcritical_next::evaluate(seed,mode,settings.phase,kind);
        if(!d.valid)return Dark; // UNCOMPUTED; never replace with a false zero.
        const double gain=settings.view.gain;
        const C value=d.value;
        if(kind==4){
            const double v=std::clamp(.5+.5*value.real(),0.,1.);
            return hsv(.73-.65*v+.08*value.imag(),.94,.04+.94*(1-std::exp(-gain*3*std::abs(value.real()))));
        }
        if(kind==8)return phaseColor(value+C(.08,0),gain,8.);
        if(kind==9)return phaseColor(value-C(.15,0),gain,8.);
        return phaseColor(value,gain,kind==3?7.:kind==6?10.:6.);
    }
    if(view>=45&&view<=54){
        // Exact binary64 finite-QFT orbit; evaluates only its subcriticality
        // observables. All previous fields and the GPU admission stay intact.
        const int kind=view-45;
        const auto d=subcritical_ten::evaluate(seed,mode,settings.phase,kind);
        if(!d.valid)return Dark;
        const double gain=settings.view.gain;
        const C val=d.value;
        const double x=val.real(),y=val.imag();
        if(kind==4){ // orientation-sensitive area contraction
            const double bright=.055+.93*(1-std::exp(-gain*2.2*std::abs(x)));
            return hsv((x>=0?.54:.035)+.14*y,.90,bright);
        }
        if(kind==5){ // oriented stable singular direction
            return phaseColor(val,gain,14.);
        }
        if(kind==7){ // only actually computed on strictly contracting steps
            return phaseColor(val-C(.45,0),gain,12.);
        }
        if(kind==9){ // small projective-distance gate
            return phaseColor(val,gain,6.);
        }
        return phaseColor(val,gain,kind==1?2.7:kind==8?10.:6.);
    }
    if(view>=35&&view<=44){
        // The spatial geometry probes refer to raw camera seed coordinates.
        // Each independent sample runs the original phaseDomainSeed operation.
        const int kind=view-35;
        const auto d=geometry_new_ten::evaluate(seed,mode,settings.phase,kind);
        if(!d.valid)return Dark; // UNCOMPUTED, not a numerical zero.
        const double gain=settings.view.gain;
        if(kind==0)return phaseColor(d.value,gain,20.);
        if(kind==1)return phaseColor(d.value/(1.+std::abs(d.value)),gain,4.);
        if(kind==2){
            if(d.winding.valid&&d.winding.value!=0)
                return hsv(d.winding.value>0?.045:.78,.95,.95);
            const double caustic=std::exp(-48*std::abs(d.polar));
            const double bright=.08+.86*(1-std::exp(-gain*(.10+2*caustic+std::abs(d.value))));
            return hsv(std::arg(d.value)/(2*Pi)+.5,.93,bright);
        }
        if(kind==3)return phaseColor(d.value,gain,12.);
        if(kind==4)return phaseColor(d.value,gain,5.);
        if(kind==5)return phaseColor(d.value,gain,8.);
        if(kind==6){
            const double value=d.value.real();
            return hsv(value>=0?.065:.63,.93,.025+.975*(1-std::exp(-gain*8*std::abs(value))));
        }
        if(kind==7){
            const double value=std::clamp(d.value.real(),0.,1.);
            return hsv(.62-.58*value,.92,.025+.975*(1-std::exp(-gain*5*value)));
        }
        if(kind==8)return phaseColor(d.value,gain,6.);
        return phaseColor(d.value,gain,9.);
    }
    seed=phaseDomainSeed(seed,settings.phase);
    if(!phaseFinite(seed))return Dark;
    if(view>=25&&view<=34){
        const auto d=quantum_geometry::evaluate(seed,mode,settings.phase);
        const double gain=settings.view.gain;
        if(d.differentials==0)return Dark;
        if(view==25)return phaseColor(quantum_geometry::average(d.jacobianCoherence,d.differentials),gain,7.0);
        if(view==26){
            const double value=quantum_geometry::average(d.blochPolarDefect,d.differentials);
            const double t=1-std::exp(-gain*4.5*std::abs(value));
            return hsv(value>=0?.12:.61,.9,.025+.975*t);
        }
        if(view==27){
            if(d.pairSamples==0)return Dark;
            const double value=quantum_geometry::average(d.fubiniStudySpeed,d.pairSamples);
            const double t=1-std::exp(-gain*9*std::sqrt(std::max(0.0,value)));
            return hsv(.67-.58*t,.91,.025+.975*t);
        }
        if(view==28){
            if(d.phaseSamples==0)return Dark;
            return phaseColor(quantum_geometry::average(d.pancharatnamTransport,d.phaseSamples),gain,14.0);
        }
        if(view==29){
            if(d.triangleSamples==0)return Dark;
            return phaseColor(quantum_geometry::average(d.bargmannCurvature,d.triangleSamples),gain,22.0);
        }
        if(view==30){
            if(d.clockSamples==0)return Dark;
            const double value=quantum_geometry::average(d.clockDefect,d.clockSamples);
            const double t=1-std::exp(-gain*8*std::sqrt(std::max(0.0,value)));
            return hsv(.52-.49*t,.93,.025+.975*t);
        }
        if(view==31){
            if(d.clockSamples==0)return Dark;
            const double value=quantum_geometry::average(d.clockVisibilityLoss,d.clockSamples);
            const double t=1-std::exp(-gain*11*std::sqrt(std::max(0.0,value)));
            return hsv(.78-.67*t,.9,.025+.975*t);
        }
        if(view==32){
            if(d.clockSamples==0)return Dark;
            return phaseColor(quantum_geometry::average(d.clockHolonomy,d.clockSamples),gain,17.0);
        }
        if(view==33){
            if(d.memorySamples==0)return Dark;
            const double value=quantum_geometry::average(d.memoryFidelityDefect,d.memorySamples);
            const double t=1-std::exp(-gain*10*std::sqrt(std::max(0.0,value)));
            return hsv(.13+.46*t,.92,.025+.975*t);
        }
        if(d.accelerationSamples==0)return Dark;
        return phaseColor(quantum_geometry::average(d.blochAcceleration,d.accelerationSamples),gain,20.0);
    }
    if(view>=15&&view<=24){
        const auto d=gravity10::evaluate(seed,mode,settings.phase);
        const double gain=settings.view.gain;
        if(d.differentials==0)return Dark;
        if(view==15)return phaseColor(gravity10::average(d.metricShear,d.differentials),gain,6.0);
        if(view==16){
            const double value=gravity10::average(d.metricTrace,d.differentials);
            const double t=1-std::exp(-gain*5*std::abs(value));
            return hsv(value>=0?.055:.57,.9,.025+.975*t);
        }
        if(view==17){
            const double value=gravity10::average(d.areaDefect,d.differentials);
            const double t=1-std::exp(-gain*5.5*std::abs(value));
            return hsv(value>=0?.47:.91,.88,.025+.975*t);
        }
        if(view==18){
            const double value=gravity10::average(d.fierzPauliDensity,d.differentials);
            const double t=1-std::exp(-gain*7*std::abs(value));
            return hsv(value>=0?.12:.72,.9,.025+.975*t);
        }
        if(view==19)return phaseColor(gravity10::average(d.ttRadiation,d.differentials),gain,10.0);
        if(view==20){
            if(d.transportSamples==0)return Dark;
            const double value=gravity10::average(d.helicityCurrent,d.transportSamples);
            const double t=1-std::exp(-gain*10*std::abs(value));
            return hsv(value>=0?.01:.61,.92,.025+.975*t);
        }
        if(view==21){
            if(d.transportSamples==0)return Dark;
            return phaseColor(gravity10::average(d.covariantDrift,d.transportSamples),gain,13.0);
        }
        if(view==22){
            if(d.waveSamples==0)return Dark;
            return phaseColor(gravity10::average(d.waveResidual,d.waveSamples),gain,17.0);
        }
        if(view==23)return phaseColor(gravity10::average(d.memoryGeometrySlip,d.differentials),gain,15.0);
        return phaseColor(gravity10::average(d.qDressing,d.differentials),gain,18.0);
    }
    if(view>=10&&view<=14){
        const auto d=gravity::evaluate(seed,mode,settings.phase);
        const double gain=settings.view.gain;
        if(d.differentials==0)return Dark;
        if(view==10)return phaseColor(gravity::average(d.spin2Shear,d.differentials),gain,5.5);
        if(view==11){
            const double energy=gravity::average(d.tidalEnergy,d.differentials);
            const double t=1-std::exp(-gain*3.5*std::sqrt(energy));
            return hsv(.64-.60*t,.9,.025+.975*t);
        }
        if(view==12)return phaseColor(gravity::average(d.quantumMetricLock,d.differentials),gain,8.0);
        if(view==13)return phaseColor(gravity::average(d.memoryCurvature,d.differentials),gain,8.0);
        if(d.transportSamples==0)return Dark;
        return phaseColor(gravity::average(d.polarizationTransport,d.transportSamples),gain,18.0);
    }
    if(view>=5&&view<=9){
        const auto d=five::evaluate(seed,mode,settings.phase);
        const double gain=settings.view.gain;
        if(d.accepted==0)return Dark;
        // All values are finite per-step summaries of the same physical kick.
        // No persistent orbit data or view-dependent update laws.
        if(view==5){
            const double turns=d.winding/(2*Pi);
            return hsv(.52+.72*turns,.9,.07+.93*(1-std::exp(-gain*(.15+std::abs(turns)*2))));
        }
        if(view==6){
            const double t=five::average(d.torque,d.accepted);
            return hsv(t>=0?.05+.06*t:.62+.06*t,.87,
                .04+.96*(1-std::exp(-gain*8*std::abs(t))));
        }
        if(view==7)return phaseColor(five::average(d.interference,d.accepted),gain,3.5);
        if(view==8){
            if(d.returns==0)return Dark;
            const double v=five::average(d.recurrence,d.returns);
            return hsv(.73-.7*v,.86,.03+.97*(1-std::exp(-gain*4*v)));
        }
        const double action=five::average(d.action,d.accepted);
        const double t=1-std::exp(-gain*3*action);
        return hsv(.66-.60*t,.88,.03+.97*t);
    }
    const PhaseSample p=portrait(seed,mode,settings.phase,view==4);
    const double gain=settings.view.gain;
    if(view==1){const double t=1-std::exp(-gain*.15/(.05+std::max(0.0,p.minDenominator)));
        return hsv(.64-.62*t,.87,.06+.94*t);}
    if(view==2)return phaseColor(p.m,gain,.35);
    if(view==3){
        const C relative=p.z-settings.phase.anchor;
        if(p.minDenominator<1e-6||std::norm(relative)<1e-20||std::norm(p.m)<1e-20||!phaseFinite(p.z))return Dark;
        return phaseColor(p.m/relative,gain,.6);
    }
    if(view==4){
        if(!std::isfinite(p.logSensitivity))return Dark;
        const double v=.05+.95*(1-std::exp(-gain*std::abs(p.logSensitivity)*2));
        return hsv(p.logSensitivity>=0?.045:.56,.87,v);
    }
    if(p.escaped>=0){
        double t=double(p.escaped)/std::max(1,settings.phase.iterations);
        if(settings.phase.timeEnabled){
            const auto plan=phaseTimePlan(settings.phase);
            t=(p.escaped<=plan.fullSteps?double(p.escaped)*settings.phase.dt:settings.phase.time)/settings.phase.time;
        }
        return hsv(mode==0?.02+.12*t:.57+.11*t,.88,.12+.72*(1-t));
    }
    const C relative=p.z-settings.phase.anchor;
    const double detail=.48*std::log1p(std::abs(relative))+
        .09*std::log1p(1/(.025+std::max(0.0,p.minDenominator)));
    return hsv(std::arg(relative)/(2*Pi)+.5,.84,1-std::exp(-gain*(.12+detail)));
}
inline std::uint32_t phasePixel(const RenderRequest& r,int x,int y){
    const int left=r.width/2,mode=x>=left?1:0,pw=mode==0?left:r.width-left;
    const int lx=mode==0?x:x-left;
    return phaseAt(worldAt(r.settings.view.camera,lx,y,pw,r.height),mode,r.settings);
}
inline std::uint32_t pixel(const RenderRequest& r,int x,int y){
    return r.settings.view.model==Model::Weyl?weylPixel(r,x,y):phasePixel(r,x,y);
}
inline void blend(std::vector<std::uint32_t>& image,int w,int h,int x,int y,
                  std::uint32_t color,unsigned alpha){
    if(x<0||y<0||x>=w||y>=h)return;
    auto& p=image[std::size_t(y)*w+x];
    const unsigned ia=255-std::min(alpha,255u);alpha=std::min(alpha,255u);
    const unsigned rr=(((p>>16)&255)*ia+((color>>16)&255)*alpha+127)/255;
    const unsigned gg=(((p>>8)&255)*ia+((color>>8)&255)*alpha+127)/255;
    const unsigned bb=((p&255)*ia+(color&255)*alpha+127)/255;
    p=0xff000000u|(rr<<16)|(gg<<8)|bb;
}
inline bool screen(C z,const Camera& c,int w,int h,double& x,double& y){
    if(!phaseFinite(z)||w<1||h<1||!(c.scale>0))return false;
    x=((z.real()-c.cx)/(c.scale*double(w)/h)+1)*.5*w-.5;
    y=(1-(z.imag()-c.cy)/c.scale)*.5*h-.5;
    return std::isfinite(x)&&std::isfinite(y);
}
inline void overlays(const RenderRequest& r,std::vector<std::uint32_t>& pixels){
    const auto& v=r.settings.view;
    if(v.model==Model::Phase){
        const int left=r.width/2;
        // Field-only phaseflow: neither legacy snapshot particles/history nor
        // selection markers contribute to the displayed or exported portrait.
        for(int y=0;y<r.height;++y)pixels[std::size_t(y)*r.width+left]=0xff8c9baau;
        return;
    }
    const int panes=v.model==Model::Phase?2:1;
    for(int p=0;p<panes;++p){
        const int left=r.width/2,off=panes==1?0:(p?left:0);
        const int pw=panes==1?r.width:(p?r.width-left:left);
        double x,y;
        if(!screen(v.selectedZ,v.camera,pw,r.height,x,y)||x<0||x>=pw||y<0||y>=r.height)continue;
        const int ix=int(x),iy=int(y);
        for(int d=-7;d<=7;++d)if(std::abs(d)>2){
            if(ix+d>=0&&ix+d<pw)blend(pixels,r.width,r.height,off+ix+d,iy,0xfff5f6e9u,235);
            blend(pixels,r.width,r.height,off+ix,iy+d,0xfff5f6e9u,235);
        }
    }
}
}

class Renderer {
    renderworkers::Pool pool_;
    GpuBackend gpu_;
    bool checked_=false,admitted_=false;
    std::atomic<bool> available_{false};
    mutable std::mutex statusMutex_;
    std::string status_="GPU pending";
    Settings backgroundSettings_{};
    Matrix backgroundPropagator_{};
    double backgroundTime_=0;
    int backgroundWidth_=0,backgroundHeight_=0,backgroundStride_=0;
    std::vector<std::uint32_t> background_;
    std::string backgroundBackend_;
    unsigned cpuThreadLimit_=0,lastCpuThreads_=0;
    void status(const std::string& value){std::lock_guard<std::mutex> lock(statusMutex_);status_=value;}
    bool backgroundMatches(const RenderRequest& r)const{
        if(background_.empty()||backgroundWidth_!=r.width||backgroundHeight_!=r.height||backgroundStride_!=r.stride)return false;
        const auto& a=backgroundSettings_.view;const auto& b=r.settings.view;
        if(a.model!=b.model||a.observable!=b.observable||a.selectedShell!=b.selectedShell||
           a.gain!=b.gain||a.colorCycles!=b.colorCycles||a.colorShift!=b.colorShift||
           a.colorSaturation!=b.colorSaturation||a.colorGamma!=b.colorGamma||
           a.colorBlack!=b.colorBlack||a.colorWhite!=b.colorWhite||a.useGpu!=b.useGpu||
           a.camera.cx!=b.camera.cx||a.camera.cy!=b.camera.cy||a.camera.scale!=b.camera.scale)return false;
        if(b.model==Model::Weyl)
            return backgroundTime_==r.snapshot.weylTime&&backgroundPropagator_==r.snapshot.propagator;
        const auto& p=backgroundSettings_.phase;const auto& q=r.settings.phase;
        return p.epsilon==q.epsilon&&p.q==q.q&&p.rho==q.rho&&p.dt==q.dt&&p.anchor==q.anchor&&
            p.iterations==q.iterations&&p.escapeRadius==q.escapeRadius&&p.matchedStep==q.matchedStep&&
            p.continuousMemory==q.continuousMemory&&p.memoryTime==q.memoryTime&&
            p.drivePhase==q.drivePhase&&p.linearGain==q.linearGain&&
            p.quadraticGain==q.quadraticGain&&p.poleGain==q.poleGain&&
            p.stepRelaxation==q.stepRelaxation&&p.incrementPhase==q.incrementPhase&&
            p.sourceGain==q.sourceGain&&p.sourcePhase==q.sourcePhase&&
            p.cubicGain==q.cubicGain&&p.cubicPhase==q.cubicPhase&&
            p.conjugateGain==q.conjugateGain&&p.conjugatePhase==q.conjugatePhase&&
            p.domainRotation==q.domainRotation&&p.domainScale==q.domainScale&&
            p.domainAspect==q.domainAspect&&p.domainShear==q.domainShear&&
            p.radialPower==q.radialPower&&p.angularTwist==q.angularTwist&&
            p.timeEnabled==q.timeEnabled&&p.time==q.time&&
            p.timeHorizonOverride==q.timeHorizonOverride;
    }
    void rememberBackground(const RenderRequest& r,const RenderResult& output){
        backgroundSettings_=r.settings;backgroundPropagator_=r.snapshot.propagator;
        backgroundTime_=r.snapshot.weylTime;backgroundWidth_=r.width;backgroundHeight_=r.height;backgroundStride_=r.stride;
        background_=output.pixels;backgroundBackend_=output.backend;
    }
    void cpu(const RenderRequest& r,std::vector<std::uint32_t>& pixels,const std::function<bool()>& cancel){
        pixels.assign(std::size_t(r.width)*r.height,render_detail::Dark);
        const int stride=std::clamp(r.stride,1,32);
        unsigned workers=cpuThreadLimit_?cpuThreadLimit_:system_resources::logicalProcessors();
        workers=std::clamp(workers?workers:4u,1u,cpuThreadLimit_?system_resources::MaxWorkers:32u);
        const unsigned rowUnits=(static_cast<unsigned>(r.height)+static_cast<unsigned>(stride)-1u)/static_cast<unsigned>(stride);
        workers=std::min(workers,std::max(1u,rowUnits));
        const unsigned chunk=system_resources::rowChunk(rowUnits,workers,8);
        std::atomic<unsigned> next{0};
        lastCpuThreads_=workers;
        pool_.run(workers,[&]{
            for(;;){
                if(cancel&&cancel())break;
                const unsigned first=next.fetch_add(chunk,std::memory_order_relaxed);
                if(first>=rowUnits)break;
                const unsigned last=std::min(rowUnits,first+chunk);
                for(unsigned unit=first;unit<last;++unit){
                    const int y=static_cast<int>(unit)*stride;
                    for(int x=0;x<r.width;x+=stride){
                        if(cancel&&cancel())break;
                        const int sx=std::min(x+stride/2,r.width-1),sy=std::min(y+stride/2,r.height-1);
                        const auto color=render_detail::pixel(r,sx,sy);
                        for(int dy=0;dy<stride&&y+dy<r.height;++dy)
                            for(int dx=0;dx<stride&&x+dx<r.width;++dx)
                                pixels[std::size_t(y+dy)*r.width+x+dx]=color;
                    }
                    if(cancel&&cancel())break;
                }
            }
        });
    }
    bool precisionAdmitted(const RenderRequest& r)const{
        const auto& c=r.settings.view.camera;
        double extent=std::max(std::abs(c.cx),std::abs(c.cy))+
            c.scale*std::max(1.0,double(r.width)/r.height);
        if(r.settings.view.model==Model::Phase)
            extent=std::max({extent,std::abs(r.settings.phase.anchor.real()),std::abs(r.settings.phase.anchor.imag())});
        const double pixelStep=2*c.scale/r.height;
        const double floatResolution=8*std::numeric_limits<float>::epsilon()*std::max(1e-20,extent);
        return c.scale>=1e-20 && c.scale<=1e6 && extent<=1e8 &&
            pixelStep>floatResolution && std::abs(r.snapshot.weylTime)<1e10 &&
            r.settings.phase.iterations<=2048 &&
            (!r.settings.phase.timeEnabled || phaseTimePlan(r.settings.phase).stepCount()<=2048) &&
            (r.settings.view.model!=Model::Phase ||
                (neutralKickShaping(r.settings.phase)&&neutralOperatorChannels(r.settings.phase)&&
                 neutralDomainShaping(r.settings.phase))) &&
            !(r.settings.view.model==Model::Weyl&&r.settings.view.observable==6) &&
            !(r.settings.view.model==Model::Phase&&r.settings.view.observable>=4);
    }
public:
    Renderer()=default;
    void setThreadLimit(unsigned count){cpuThreadLimit_=count?std::clamp(count,1u,system_resources::MaxWorkers):0;}
    unsigned cpuWorkerCount()const{return lastCpuThreads_;}
    bool gpuAvailable()const{return available_.load(std::memory_order_relaxed);}
    std::string gpuStatus()const{std::lock_guard<std::mutex> lock(statusMutex_);return status_;}
    // 0=validated; 2=hardware/platform unavailable; 1=compile or parity failure.
    int selfTestGpu(std::ostream& out){
        if(checked_){out<<"QFT_GPU_STATUS="<<gpuStatus()<<"\n";return admitted_?0:(gpu_.unavailable()?2:1);}
        checked_=true;
        if(!gpu_.initialize()){
            status(gpu_.status());out<<"QFT_GPU_STATUS="<<gpu_.status()<<"\n";
            return gpu_.unavailable()?2:1;
        }
        try{
            WeylEvolution evolution;WeylSettings ws;
            ws.chi=.027;ws.q4c=.008;ws.q4s=-.005;ws.q6c=.0015;ws.q6s=.001;
            ws.q8c=.0003;ws.q8s=-.0002;ws.dt=.003;evolution.advance(ws,7);
            RenderRequest r;r.width=24;r.height=16;r.stride=1;
            r.snapshot.propagator=evolution.U;r.snapshot.weylTime=evolution.time;
            r.settings.view.camera={.17,-.11,3.2};
            double worstRms=0;unsigned large=0,total=0;
            const int wviews[]={0,1,2,3,4,5,7,8,9,10,11,12,13};
            auto compare=[&](){
                std::vector<std::uint32_t> gpuPixels,cpuPixels;
                if(!gpu_.render(r,gpuPixels))throw std::runtime_error(gpu_.status());
                cpu(r,cpuPixels,{});
                double sum=0;unsigned localLarge=0;
                for(std::size_t i=0;i<cpuPixels.size();++i)for(int shift:{0,8,16}){
                    int d=std::abs(int((cpuPixels[i]>>shift)&255)-int((gpuPixels[i]>>shift)&255));
                    sum+=d*d;if(d>40)++localLarge;
                }
                const double rms=std::sqrt(sum/(3*cpuPixels.size()));
                worstRms=std::max(worstRms,rms);large+=localLarge;total+=unsigned(3*cpuPixels.size());
                out<<"QFT_GPU_PARITY MODEL="<<int(r.settings.view.model)<<" VIEW="<<r.settings.view.observable
                   <<" RMS="<<rms<<" LARGE="<<localLarge<<"\n";
                if(rms>7.0 || localLarge>cpuPixels.size()/20+1)
                    throw std::runtime_error("QFT GPU numerical/color parity failed");
            };
            for(int v:wviews){r.settings.view.observable=v;compare();}
            // Wide labels exercise log-scaled encoding without overflow.
            r.settings.view.camera={30,-20,15};r.settings.view.observable=3;compare();
            r.settings.view.model=Model::Phase;r.settings.view.camera={.1,-.2,2.2};
            r.settings.phase.epsilon=.045;r.settings.phase.q=.63;r.settings.phase.rho=.81;
            r.settings.phase.anchor={.27,-.18};r.settings.phase.iterations=12;
            for(int v:{0,1,2,3}){r.settings.view.observable=v;compare();}
            r.settings.phase.epsilon=0;r.settings.view.observable=0;compare();
            r.settings.phase.epsilon=.04;r.settings.phase.matchedStep=true;
            r.settings.phase.continuousMemory=true;r.settings.view.observable=3;compare();
            // Time plans are computed once on the host, including fractional
            // retention. No shader floor(float(t/dt)) may select another step.
            r.settings.phase.timeEnabled=true;r.settings.phase.dt=.1;
            for(bool continuous:{false,true}){
                r.settings.phase.continuousMemory=continuous;
                for(double t:{0.0,.1,.25,std::nextafter(.3,0.0),.3,std::nextafter(.3,1.0)}){
                    r.settings.phase.time=t;
                    for(int v:{0,1,2,3}){r.settings.view.observable=v;compare();}
                }
                const double epsilon=r.settings.phase.epsilon;
                r.settings.phase.epsilon=0;r.settings.phase.time=.25;
                for(int v:{0,1,2,3}){r.settings.view.observable=v;compare();}
                r.settings.phase.epsilon=epsilon;
            }
            // Place a source-model projective pole on one sample and test its
            // neighborhood, including the conditioned memory-phase mask.
            r.settings.phase={};r.settings.phase.epsilon=.5;r.settings.phase.iterations=3;
            const double pole=std::sqrt(std::sqrt(.5)/.5);
            r.settings.view.camera={pole+.003125,-.003125,.05};
            for(int v:{0,1,2,3}){r.settings.view.observable=v;compare();}
            admitted_=true;available_.store(true,std::memory_order_relaxed);
            status(gpu_.status()+" / parity PASS");
            out<<"QFT_GPU_SELF_TEST=PASS WORST_RMS="<<worstRms<<" LARGE="<<large<<"/"<<total<<"\n";
            return 0;
        }catch(const std::exception& e){
            admitted_=false;available_.store(false,std::memory_order_relaxed);status(e.what());
            out<<"QFT_GPU_SELF_TEST=FAIL "<<e.what()<<"\n";return 1;
        }
    }
    RenderResult render(const RenderRequest& request,std::function<bool()> cancelled={}){
        if(request.width<2||request.height<1||request.width>8192||request.height>8192)
            throw std::invalid_argument("QFT render dimensions must fit 8192x8192");
        const auto& c=request.settings.view.camera;
        const auto& grade=request.settings.view;
        if(!(c.scale>0)||!std::isfinite(c.scale)||!std::isfinite(c.cx)||!std::isfinite(c.cy)||
           !std::isfinite(grade.gain)||grade.gain<0||!std::isfinite(grade.colorCycles)||grade.colorCycles<=0||
           !std::isfinite(grade.colorShift)||!std::isfinite(grade.colorSaturation)||grade.colorSaturation<0||
           !std::isfinite(grade.colorGamma)||grade.colorGamma<=0||!std::isfinite(grade.colorBlack)||
           !std::isfinite(grade.colorWhite)||grade.colorBlack<0||grade.colorWhite>1||
           !(grade.colorBlack<grade.colorWhite))
            throw std::invalid_argument("QFT render view is nonfinite");
        if(request.settings.view.model==Model::Phase&&!validKickShaping(request.settings.phase))
            throw std::invalid_argument("QFT finite-kick shaping is invalid");
        if(request.settings.view.model==Model::Phase&&!validOperatorChannels(request.settings.phase))
            throw std::invalid_argument("QFT operator channels are invalid");
        if(request.settings.view.model==Model::Phase&&!validDomainShaping(request.settings.phase))
            throw std::invalid_argument("QFT initial-domain shaping is invalid");
        if(request.settings.view.model==Model::Phase&&request.settings.phase.timeEnabled)
            (void)phaseTimePlan(request.settings.phase);
        const auto begin=std::chrono::steady_clock::now();
        RenderRequest r=request;r.stride=std::clamp(r.stride,1,32);
        RenderResult result;result.width=r.width;result.height=r.height;result.stride=r.stride;result.revision=r.revision;
        if(cancelled&&cancelled()){result.backend="Cancelled";return result;}
        // A phase field depends on the declared time cursor and controls.
        // Snapshot particles and history are not inputs to this cache or image.
        if(backgroundMatches(r)){
            result.pixels=background_;result.backend=backgroundBackend_+" / background cache";
            render_detail::overlays(r,result.pixels);
            result.milliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
            return result;
        }
        bool rendered=false;
        if(r.settings.view.useGpu){
            if(!checked_){std::ostringstream log;selfTestGpu(log);
#ifdef _WIN32
                OutputDebugStringA(log.str().c_str());
#endif
            }
            if(admitted_&&precisionAdmitted(r)){
                rendered=gpu_.render(r,result.pixels);
                if(!rendered){admitted_=false;available_.store(false,std::memory_order_relaxed);status(gpu_.status());}
            }
        }
        if(cancelled&&cancelled()){result.pixels.clear();result.backend="Cancelled";return result;}
        if(rendered)result.backend=r.settings.view.model==Model::Phase?
            "GPU D3D11 / finite phaseflow fields":"GPU D3D11 observables / CPU double state";
        else {
            cpu(r,result.pixels,cancelled);
            result.backend=r.settings.view.useGpu?
                (admitted_?"CPU double / precision or diagnostic fallback":"CPU double / "+gpuStatus()):
                "CPU double / parallel";
        }
        if(cancelled&&cancelled()){result.pixels.clear();result.backend="Cancelled";return result;}
        if(r.settings.view.model==Model::Phase)
            render_detail::gradePhasePixels(result.pixels,r.settings.view);
        rememberBackground(r,result);
        render_detail::overlays(r,result.pixels);
        result.milliseconds=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count();
        return result;
    }
};
}
