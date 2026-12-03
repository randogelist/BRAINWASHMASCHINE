#pragma once
// Native QFT workspace. All evolution and D3D work belongs to one worker;
// paint/refinement never advances the mathematical state.
#include "qft_types.hpp"
#include "qft_weyl.hpp"
#include "qft_phase.hpp"
#include "qft_render.hpp"
#include "render_profile.hpp"
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shellapi.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace qftnative {
using Clock=std::chrono::steady_clock;
constexpr UINT ReadyMessage=WM_APP+210, StatusMessage=WM_APP+211;
constexpr UINT_PTR RefreshTimer=0x514654;
constexpr int ModelCombo=2201, ViewCombo=2202, PresetCombo=2203;
inline std::wstring wide(const std::string& s) {
    if(s.empty())return {};
    int n=MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),nullptr,0);
    std::wstring r(n,L' ');MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),r.data(),n);return r;
}
inline std::string number(double x,int precision=5) {
    if(!std::isfinite(x))return "undefined";
    std::ostringstream s;s<<std::setprecision(precision)<<x;return s.str();
}
inline std::string complexText(qft::C z) {
    return number(z.real())+(z.imag()<0?" - ":" + ")+number(std::abs(z.imag()))+"i";
}
inline const char* phaseViewName(int i) {
    static const char* names[]={"Finite portrait","Pole proximity","Echo magnitude","Echo phase lag","Finite-time sensitivity","Orbital winding","Echo-memory torque",
        "Kick interference","Four-kick recurrence","Finite path action"};
    return names[std::clamp(i,0,9)];
}
struct Box {
    int x=0,y=0,w=0,h=0;
    RECT rect()const{return {x,y,x+w,y+h};}
    bool contains(int a,int b)const{return a>=x&&b>=y&&a<x+w&&b<y+h;}
};
enum Action {Play=1,Step,Reset,Zero,Home,Gpu,Bitmap,Diagnostics,SaveParameters,LoadParameters,Catalogue,MatchToggle,MemoryToggle,MaxRender};
enum Key {Chi=1,Q4C,Q4S,Q6C,Q6S,Q8C,Q8S,WeylDt,Gain,Shell,Speed,
          Epsilon,QChart,AnchorX,AnchorY,Iterations,Rho,PhaseDt,Escape,MemoryTime};
struct Slider {int key;const char* title;double lo,hi;bool logarithmic=false,integer=false;};
struct Button {int action;Box box;std::string label;bool active=false;};
struct Presented {
    qft::RenderResult image;
    qft::Settings settings;
    std::shared_ptr<const qft::Snapshot> snapshot;
    qft::Vector selectedState{};
    qft::WeylObservables observed;
    std::array<qft::PhaseSample,2> selectedPhase;
    std::string device;
    double backlog=0;
};
struct Command {
    qft::Settings settings;
    render_profile::Mode renderMode=render_profile::Mode::Responsive;
    unsigned configuredThreads=0;
    bool paused=true;
    double speed=1;
    int width=640,height=480;
    std::uint64_t revision=1,reset=1,steps=0;
};

class App {
    HWND window_=nullptr,modelCombo_=nullptr,viewCombo_=nullptr,presetCombo_=nullptr;
    HFONT font_=nullptr,small_=nullptr,title_=nullptr;
    HBRUSH controlBrush_=nullptr;
    HINSTANCE instance_=nullptr;
    int width_=1280,height_=850,sideWidth_=328,scroll_=0,activeSlider_=-1;
    Box canvas_,inspector_,side_,sliderClip_;
    qft::Settings settings_;
    render_profile::Mode renderMode_=render_profile::Mode::Responsive;
    unsigned configuredThreads_=0;
    bool forceCpu_=false;
    bool paused_=true,dragging_=false,full_=false;
    double speed_=1;
    int dragX_=0,dragY_=0,dragDistance_=0;
    qft::Camera dragCamera_;
    std::vector<Slider> sliders_;
    std::vector<Button> buttons_;
    std::shared_ptr<const Presented> frame_;
    std::string message_="INITIALIZING / CPU state engine + asynchronous graphics preparation";
    Clock::time_point noticeUntil_{};
    WINDOWPLACEMENT previousPlacement_{sizeof(WINDOWPLACEMENT)};
    DWORD previousStyle_=0;
    std::filesystem::path root_;
    std::mutex mutex_;
    std::condition_variable cv_;
    Command command_;
    std::shared_ptr<const Presented> completed_;
    std::string workerMessage_;
    std::atomic<bool> closing_{false};
    std::atomic<std::uint64_t> revision_{1};
    std::uint64_t resets_=1,stepRequests_=0;
    std::thread worker_;

    static void fill(HDC dc,Box b,COLORREF c) {
        RECT r=b.rect();HBRUSH brush=CreateSolidBrush(c);FillRect(dc,&r,brush);DeleteObject(brush);
    }
    static void line(HDC dc,int x,int y,int a,int b,COLORREF c,int thickness=1) {
        HPEN p=CreatePen(PS_SOLID,thickness,c);auto old=SelectObject(dc,p);MoveToEx(dc,x,y,nullptr);LineTo(dc,a,b);SelectObject(dc,old);DeleteObject(p);
    }
    static void text(HDC dc,Box b,const std::string& s,COLORREF color,UINT flags=DT_LEFT) {
        RECT r=b.rect();auto v=wide(s);SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);
        DrawTextW(dc,v.c_str(),int(v.size()),&r,flags|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
    }
    void status(std::string s,bool pin=true) {
        message_=std::move(s);noticeUntil_=pin?Clock::now()+std::chrono::seconds(5):Clock::time_point{};
        if(window_)InvalidateRect(window_,nullptr,FALSE);
    }
    void workerStatus(const std::string& s) {
        {std::lock_guard<std::mutex> lock(mutex_);workerMessage_=s;}
        PostMessageW(window_,StatusMessage,0,0);
    }
    bool weyl()const{return settings_.view.model==qft::Model::Weyl;}
    void fillViews() {
        SendMessageW(viewCombo_,CB_RESETCONTENT,0,0);
        const int count=weyl()?qft::WeylViewCount:10;
        settings_.view.observable=std::clamp(settings_.view.observable,0,count-1);
        for(int i=0;i<count;i++) {
            auto s=wide(weyl()?qft::weylViewName(i):phaseViewName(i));
            SendMessageW(viewCombo_,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s.c_str()));
        }
        SendMessageW(viewCombo_,CB_SETCURSEL,settings_.view.observable,0);
        SendMessageW(presetCombo_,CB_RESETCONTENT,0,0);
        const char* const a[]={"Zero perturbation baseline","4 / 6 / 8 interference","Kerr shearing","Asymmetric Weyl phases","Quartic sectors"};
        const char* const b[]={"Zero kick baseline","Adaptive / echo separation","Long echo memory","Shifted anchor","Scaled kick epsilon x dt"};
        for(int i=0;i<5;i++) {auto s=wide(weyl()?a[i]:b[i]);SendMessageW(presetCombo_,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s.c_str()));}
        SendMessageW(presetCombo_,CB_SETCURSEL,0,0);
    }
    void controls() {
        sliders_.clear();
        if(weyl()) {
            sliders_={{Chi,"Kerr chi",-.20,.20},{Q4C,"Q4 cosine",-.35,.35},{Q4S,"Q4 sine",-.35,.35},
                {Q6C,"Q6 cosine",-.22,.22},{Q6S,"Q6 sine",-.22,.22},{Q8C,"Q8 cosine",-.14,.14},{Q8S,"Q8 sine",-.14,.14},
                {WeylDt,"Integrator dt",.00001,.02,true},{Shell,"Selected shell K",0,31,false,true},
                {Gain,"Display gain",.15,8,true},{Speed,"Playback rate",.125,8,true}};
        } else {
            sliders_={{Epsilon,"Operator epsilon",-1.25,1.25},{QChart,"q representation",.05,.95},
                {AnchorX,"Anchor Re(z0)",-2.5,2.5},{AnchorY,"Anchor Im(z0)",-2.5,2.5},
                {Iterations,"Portrait iterations N",1,128,false,true},{Rho,"Echo retention rho",0,.995},
                {PhaseDt,"Kick step dt",.01,1,true},{Escape,"Escape radius",2,128,true},
                {MemoryTime,"Memory time T",.05,40,true},{Gain,"Display gain",.15,8,true}};
        }
        scroll_=std::clamp(scroll_,0,std::max(0,int(sliders_.size())*49+(weyl()?0:64)-sliderClip_.h));
    }
    double value(int k)const {
        const auto&w=settings_.weyl;const auto&p=settings_.phase;
        switch(k) {
            case Chi:return w.chi;case Q4C:return w.q4c;case Q4S:return w.q4s;case Q6C:return w.q6c;case Q6S:return w.q6s;
            case Q8C:return w.q8c;case Q8S:return w.q8s;case WeylDt:return w.dt;case Gain:return settings_.view.gain;
            case Shell:return settings_.view.selectedShell;case Speed:return speed_;case Epsilon:return p.epsilon;
            case QChart:return p.q;case AnchorX:return p.anchor.real();case AnchorY:return p.anchor.imag();
            case Iterations:return p.iterations;case Rho:return p.rho;case PhaseDt:return p.dt;
            case Escape:return p.escapeRadius;case MemoryTime:return p.memoryTime;
        }return 0;
    }
    void setValue(int k,double v) {
        auto&w=settings_.weyl;auto&p=settings_.phase;
        switch(k) {
            case Chi:w.chi=v;break;case Q4C:w.q4c=v;break;case Q4S:w.q4s=v;break;case Q6C:w.q6c=v;break;case Q6S:w.q6s=v;break;
            case Q8C:w.q8c=v;break;case Q8S:w.q8s=v;break;case WeylDt:w.dt=v;break;case Gain:settings_.view.gain=v;break;
            case Shell:settings_.view.selectedShell=int(std::lround(v));break;case Speed:speed_=v;break;case Epsilon:p.epsilon=v;break;
            case QChart:p.q=v;break;case AnchorX:p.anchor={v,p.anchor.imag()};break;case AnchorY:p.anchor={p.anchor.real(),v};break;
            case Iterations:p.iterations=int(std::lround(v));break;case Rho:p.rho=v;break;case PhaseDt:p.dt=v;break;
            case Escape:p.escapeRadius=v;break;case MemoryTime:p.memoryTime=v;break;
        }
    }
    Box sliderBox(int i)const{return {sliderClip_.x+10,sliderClip_.y+4+i*49-scroll_,sliderClip_.w-27,45};}
    void layout() {
        RECT r{};GetClientRect(window_,&r);width_=r.right;height_=r.bottom;
        sideWidth_=width_<1100?306:328;
        const int leftWidth=std::max(320,width_-sideWidth_-36);
        const int inspectHeight=height_<740?127:155;
        canvas_={12,65,leftWidth,std::max(180,height_-65-36-inspectHeight-12)};
        inspector_={12,canvas_.y+canvas_.h+9,leftWidth,inspectHeight};
        side_={width_-sideWidth_-12,65,sideWidth_,height_-101};
        MoveWindow(modelCombo_,side_.x+12,side_.y+21,side_.w-24,220,TRUE);
        MoveWindow(viewCombo_,side_.x+12,side_.y+70,side_.w-24,460,TRUE);
        MoveWindow(presetCombo_,side_.x+12,side_.y+119,side_.w-24,230,TRUE);
        buttons_.clear();
        const int bx=side_.x+12,by=side_.y+158,bw=(side_.w-30)/2;
        auto add=[&](int a,const char*name,int row,int col,bool active=false){buttons_.push_back({a,{bx+col*(bw+6),by+row*32,bw,27},name,active});};
        add(Play,weyl()?(paused_?"PLAY":"PAUSE"):"FINITE FIELD",0,0,!paused_);
        add(Step,weyl()?"STEP +1":"ITERATIONS N + 1",0,1);
        add(Reset,weyl()?"RESET STATE":"ITERATIONS N = 20",1,0);add(Zero,"ZERO COEFFICIENTS",1,1);
        add(Home,"RESET CAMERA",2,0);add(Gpu,forceCpu_?"CPU ONLY":settings_.view.useGpu?"GPU AUTO":"CPU REFERENCE",2,1,settings_.view.useGpu);
        add(Bitmap,"SAVE BMP",3,0);add(Diagnostics,"EXPORT DATA",3,1);
        add(SaveParameters,"SAVE PARAMETERS",4,0);add(LoadParameters,"LOAD PARAMETERS",4,1);
        const bool maxRender=renderMode_==render_profile::Mode::Max;
        buttons_.push_back({MaxRender,{bx,by+160,side_.w-24,27},maxRender?"MAX RENDER: ON [F9]":"MAX RENDER: OFF [F9]",maxRender});
        buttons_.push_back({Catalogue,{width_-sideWidth_-12,14,sideWidth_,31},"MAIN FRACTAL CATALOGUE",false});
        sliderClip_={side_.x+2,by+200,side_.w-4,std::max(70,side_.y+side_.h-(by+200)-5)};
        controls();
    }
    void publish(bool reset=false) {
        if(!weyl())paused_=true;
        if(forceCpu_)settings_.view.useGpu=false;
        if(reset)++resets_;
        const auto rev=revision_.fetch_add(1)+1;
        {std::lock_guard<std::mutex> lock(mutex_);
            command_.settings=settings_;command_.paused=paused_;command_.speed=speed_;
            command_.renderMode=renderMode_;command_.configuredThreads=configuredThreads_;
            command_.width=canvas_.w;command_.height=canvas_.h;command_.revision=rev;
            command_.reset=resets_;command_.steps=stepRequests_;
        }
        cv_.notify_one();
        layout();InvalidateRect(window_,nullptr,FALSE);
    }
    void preset(int which) {
        if(weyl()) {
            settings_.weyl=qft::WeylSettings{};
            settings_.view.camera={0,0,2.6};settings_.view.selectedZ={.8,.2};settings_.view.gain=1;
            if(which==1){settings_.weyl.q4c=.08;settings_.weyl.q6c=.045;settings_.weyl.q8c=.02;settings_.view.observable=11;}
            if(which==2){settings_.weyl.chi=.06;settings_.view.observable=0;}
            if(which==3){settings_.weyl.q4c=.045;settings_.weyl.q4s=.055;settings_.weyl.q6c=-.024;settings_.weyl.q6s=.018;settings_.weyl.q8c=.012;settings_.weyl.q8s=-.01;settings_.view.observable=9;}
            if(which==4){settings_.weyl.q4c=.12;settings_.view.observable=13;}
        }else{
            settings_.phase=qft::PhaseSettings{};settings_.view.camera={0,0,2.0};settings_.view.selectedZ={.6,.2};settings_.view.gain=1;
            if(which==1){settings_.phase.epsilon=.18;settings_.view.observable=0;}
            if(which==2){settings_.phase.epsilon=.12;settings_.phase.rho=.972;settings_.phase.iterations=42;settings_.view.observable=2;}
            if(which==3){settings_.phase.epsilon=.16;settings_.phase.anchor={.45,-.2};settings_.view.selectedZ={.8,.1};settings_.view.observable=0;}
            if(which==4){settings_.phase.epsilon=.24;settings_.phase.matchedStep=true;settings_.phase.iterations=36;settings_.view.observable=0;}
        }
        SendMessageW(viewCombo_,CB_SETCURSEL,settings_.view.observable,0);
        paused_=which==0||!weyl();scroll_=0;publish(true);
        status("PRESET / state reset; graphics and simulation parameters applied");
    }
    static bool sameAnchor(qft::C a,qft::C b){return a.real()==b.real()&&a.imag()==b.imag();}
    void workerLoop() {
        try {
            workerStatus("INITIALIZING / CPU evolution ready; compiling and validating optional GPU views");
            qft::WeylEvolution weylEvolution;
            qft::Renderer renderer;
            workerStatus(renderer.gpuStatus());
            Command local;{std::lock_guard<std::mutex> lock(mutex_);local=command_;}
            auto last=Clock::now(),lastFrame=last-std::chrono::seconds(1);
            std::uint64_t seenRevision=0,seenReset=0,seenSteps=0,epoch=0;
            qft::Model previousModel=local.settings.view.model;
            qft::C previousAnchor=local.settings.phase.anchor;
            double accumulatedTicks=0;
            int refinement=0;
            bool needsFrame=true;
            while(!closing_.load()) {
                Command next;
                {std::unique_lock<std::mutex> lock(mutex_);
                    if(!needsFrame)cv_.wait_for(lock,std::chrono::milliseconds(5),[&]{return closing_.load()||command_.revision!=seenRevision;});
                    next=command_;
                }
                if(closing_.load())break;
                const auto now=Clock::now();
                const double elapsed=std::chrono::duration<double>(now-last).count();last=now;
                const bool changed=next.revision!=seenRevision;
                const bool switched=next.settings.view.model!=previousModel;
                const bool reset=next.reset!=seenReset||switched;
                const bool phaseAnchorChanged=!sameAnchor(next.settings.phase.anchor,previousAnchor);
                if(reset) {
                    weylEvolution.reset();
                    accumulatedTicks=0;++epoch;
                }else if(phaseAnchorChanged) {
                    accumulatedTicks=0;++epoch;
                }
                if(changed){refinement=0;needsFrame=true;}
                if(next.paused||local.paused||reset)accumulatedTicks=0;
                else accumulatedTicks+=elapsed*60.0*next.speed;
                std::uint64_t explicitSteps=next.steps-seenSteps;
                // One click = one exact model step. Play cadence is independent
                // of redraw and of paused refinement. Backlog is retained.
                int count=next.paused?0:std::min(8,int(std::floor(accumulatedTicks)));
                accumulatedTicks-=count;
                if(explicitSteps>0)count+=int(std::min<std::uint64_t>(explicitSteps,1024));
                const bool phase=next.settings.view.model==qft::Model::Phase;
                // Phaseflow is a finite per-pixel field; no live probe state.
                if(phase){count=0;accumulatedTicks=0;}
                if(count>0){
                    weylEvolution.advance(next.settings.weyl,count);
                    needsFrame=true;
                }
                local=next;seenRevision=next.revision;seenReset=next.reset;seenSteps=next.steps;
                previousModel=next.settings.view.model;previousAnchor=next.settings.phase.anchor;
                if(!needsFrame)continue;
                const double frameAge=std::chrono::duration<double>(now-lastFrame).count();
                if(!next.paused&&!changed&&frameAge<1.0/30.0){needsFrame=false;continue;}
                if(!next.paused&&accumulatedTicks>=8&&frameAge<.25){needsFrame=false;continue;}
                auto snapshot=std::make_shared<qft::Snapshot>();
                snapshot->propagator=weylEvolution.U;snapshot->weylTime=weylEvolution.time;
                snapshot->weylSteps=weylEvolution.steps;snapshot->epoch=epoch;
                static const int strides[]={8,4,2,1};
                qft::RenderRequest request;request.settings=next.settings;request.snapshot=*snapshot;
                request.width=next.width;request.height=next.height;
                request.stride=next.renderMode==render_profile::Mode::Max?1:
                    (next.paused?strides[std::min(refinement,3)]:4);
                request.revision=next.revision;
                auto cancel=[&,wanted=next.revision]{return closing_.load()||revision_.load()!=wanted;};
                auto presented=std::make_shared<Presented>();
                const auto limits=render_profile::cpuLimits(next.renderMode,next.configuredThreads,
                    system_resources::logicalProcessors(),false);
                // Responsive auto keeps this renderer's existing CPU32 fallback.
                // The worker alone owns the renderer and applies each snapshot's budget.
                renderer.setThreadLimit(limits.acceleratedFallback);
                presented->image=renderer.render(request,cancel);
                if(cancel()||presented->image.pixels.empty()){needsFrame=true;continue;}
                presented->settings=next.settings;presented->snapshot=snapshot;
                presented->device=renderer.gpuStatus();presented->backlog=accumulatedTicks;
                if(phase) {
                    for(int mode=0;mode<2;++mode)presented->selectedPhase[mode]=qft::portrait(next.settings.view.selectedZ,mode,next.settings.phase,next.settings.view.observable==4);
                }else{
                    presented->selectedState=weylEvolution.state(next.settings.view.selectedZ);
                    presented->observed=qft::observe(presented->selectedState,next.settings.view.selectedZ,weylEvolution.time,next.settings.view.selectedShell);
                }
                if(cancel()){needsFrame=true;continue;}
                {std::lock_guard<std::mutex> lock(mutex_);completed_=presented;}
                PostMessageW(window_,ReadyMessage,0,0);lastFrame=Clock::now();
                if(next.renderMode==render_profile::Mode::Responsive&&next.paused&&refinement<3){++refinement;needsFrame=true;}else needsFrame=false;
            }
        }catch(const std::exception& e){workerStatus(std::string("WORKER ERROR / ")+e.what());}
        catch(...){workerStatus("WORKER ERROR / unknown exception");}
    }
    void drawButton(HDC dc,const Button& b) {
        fill(dc,b.box,b.active?RGB(33,78,92):RGB(31,39,53));
        line(dc,b.box.x,b.box.y+b.box.h-1,b.box.x+b.box.w,b.box.y+b.box.h-1,b.active?RGB(88,203,203):RGB(53,66,82));
        text(dc,b.box,b.label,b.active?RGB(191,255,247):RGB(211,220,234),DT_CENTER);
    }
    void paintInspector(HDC dc) {
        fill(dc,inspector_,RGB(17,23,34));SelectObject(dc,small_);
        text(dc,{inspector_.x+10,inspector_.y+4,inspector_.w-20,20},
            "SELECTED LABEL z = "+complexText(settings_.view.selectedZ)+"   |   right-click field to inspect",RGB(176,207,222));
        if(!frame_||frame_->settings.view.model!=settings_.view.model||frame_->image.revision!=revision_.load()) {
            text(dc,{inspector_.x+12,inspector_.y+34,inspector_.w-24,25},"UPDATING / inspector waits for the matching simulation snapshot",RGB(126,158,180));return;
        }
        if(weyl()) {
            const auto&o=frame_->observed;
            const int chartWidth=std::max(160,inspector_.w*55/100),x0=inspector_.x+12,y0=inspector_.y+37;
            const int chartH=std::max(35,inspector_.h-64);
            double largest=0;for(auto z:frame_->selectedState)largest=std::max(largest,std::norm(z));
            line(dc,x0,y0+chartH,x0+chartWidth,y0+chartH,RGB(65,83,104));
            for(int k=0;k<qft::Levels;k++) {
                const int a=x0+k*chartWidth/qft::Levels,b=x0+(k+1)*chartWidth/qft::Levels;
                double p=std::norm(frame_->selectedState[k]);int h=largest>0?int(std::lround(chartH*p/largest)):0;
                if(h)fill(dc,{a+1,y0+chartH-h,std::max(1,b-a-2),h},k==settings_.view.selectedShell?RGB(248,204,110):RGB(75,177,194));
                if(k%4==0)text(dc,{a-4,y0+chartH+1,25,16},std::to_string(k),RGB(127,153,176),DT_CENTER);
            }
            text(dc,{x0,y0-16,chartWidth,16},"|psi_k|^2 / vertical max "+number(largest)+" / click shell",RGB(144,170,190));
            const int tx=x0+chartWidth+16,tw=inspector_.x+inspector_.w-tx-8;
            const std::string values[]={"norm = "+number(o.norm,9),"<N> = "+number(o.meanN)+"   tail[16..31] = "+number(o.tail),
                "p[K="+std::to_string(settings_.view.selectedShell)+"] = "+number(o.selectedMass),
                "H0 defect = "+number(o.baselineDefect),"arg T468 = "+(std::abs(o.triad468)>1e-12?number(std::arg(o.triad468)):"undefined")+"   parity = "+number(o.evenMass-o.oddMass)};
            for(int i=0;i<5;i++)text(dc,{tx,inspector_.y+28+i*21,tw,20},values[i],RGB(194,208,223));
        }else{
            const int col=(inspector_.w-28)/2;
            for(int mode=0;mode<2;mode++) {
                const auto&s=frame_->selectedPhase[mode];int x=inspector_.x+12+mode*(col+8),y=inspector_.y+29;
                text(dc,{x,y,col,18},mode?"ECHO / portrait endpoint":"ADAPTIVE / portrait endpoint",mode?RGB(226,166,226):RGB(123,217,224));
                text(dc,{x,y+20,col,18},"z_N = "+complexText(s.z),RGB(198,212,226));
                text(dc,{x,y+40,col,18},"m_N = "+complexText(s.m),RGB(198,212,226));
                text(dc,{x,y+60,col,18},"min |den| = "+number(s.minDenominator)+"   exit = "+(s.escaped<0?"none":std::to_string(s.escaped)),RGB(198,212,226));
                if(inspector_.h>130)text(dc,{x,y+80,col,18},"sensitivity = "+number(s.logSensitivity),RGB(151,176,196));
            }
        }
    }
    void paint(HDC target) {
        HDC dc=CreateCompatibleDC(target);HBITMAP bitmap=CreateCompatibleBitmap(target,width_,height_);auto old=SelectObject(dc,bitmap);
        fill(dc,{0,0,width_,height_},RGB(10,14,22));SelectObject(dc,title_);
        text(dc,{16,7,width_-sideWidth_-50,27},"FRAKTALFAKTUR / QFT STRUCTURE",RGB(229,239,246));
        SelectObject(dc,small_);
        text(dc,{17,34,width_-sideWidth_-48,19},weyl()?"CANONICAL FOCK / 32 SHELLS / WEYL 4, 6, 8 + KERR":"OPERATOR PHASEFLOW / ADAPTIVE + ECHO / FINITE FIELDS",RGB(109,165,190));
        fill(dc,canvas_,RGB(5,9,17));
        if(frame_&&!frame_->image.pixels.empty()) {
            const auto&im=frame_->image;
            BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=im.width;bi.bmiHeader.biHeight=-im.height;
            bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
            SetStretchBltMode(dc,COLORONCOLOR);
            StretchDIBits(dc,canvas_.x,canvas_.y,canvas_.w,canvas_.h,0,0,im.width,im.height,im.pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
        }else{
            text(dc,{canvas_.x+25,canvas_.y+canvas_.h/2-28,canvas_.w-50,25},"INITIALIZING NATIVE RENDERER",RGB(182,211,225),DT_CENTER);
            text(dc,{canvas_.x+25,canvas_.y+canvas_.h/2,canvas_.w-50,25},"Controls remain active during GPU preparation",RGB(109,151,173),DT_CENTER);
        }
        if(frame_&&frame_->image.revision!=revision_.load()) {
            fill(dc,{canvas_.x+10,canvas_.y+32,std::min(canvas_.w-20,330),24},RGB(20,34,49));
            text(dc,{canvas_.x+18,canvas_.y+32,std::min(canvas_.w-36,314),24},"UPDATING / previous completed frame",RGB(226,210,155));
        }
        fill(dc,{canvas_.x,canvas_.y,canvas_.w,25},RGB(12,19,29));
        if(weyl())text(dc,{canvas_.x+10,canvas_.y,canvas_.w-20,25},qft::weylViewName(settings_.view.observable),RGB(205,226,234));
        else {
            text(dc,{canvas_.x+10,canvas_.y,canvas_.w/2-20,25},"ADAPTIVE / "+std::string(phaseViewName(settings_.view.observable)),RGB(142,228,229));
            text(dc,{canvas_.x+canvas_.w/2+8,canvas_.y,canvas_.w/2-18,25},"ECHO / "+std::string(phaseViewName(settings_.view.observable)),RGB(233,173,226));
        }
        if(frame_&&frame_->snapshot) {
            const auto&s=*frame_->snapshot;
            std::string telemetry=(weyl()?(paused_?"PAUSED":"RUNNING")+std::string("   t=")+number(s.weylTime,7)+"   step="+std::to_string(s.weylSteps):
                "FINITE FIELD   N="+std::to_string(frame_->settings.phase.iterations))+
                "   "+frame_->image.backend+"   "+number(frame_->image.milliseconds,4)+" ms   stride "+std::to_string(frame_->image.stride);
            fill(dc,{canvas_.x,canvas_.y+canvas_.h-23,canvas_.w,23},RGB(12,19,29));
            text(dc,{canvas_.x+9,canvas_.y+canvas_.h-23,canvas_.w-18,23},telemetry,RGB(170,201,218));
        }
        paintInspector(dc);
        fill(dc,side_,RGB(17,23,34));SelectObject(dc,small_);
        text(dc,{side_.x+12,side_.y+1,side_.w-24,18},"MODEL",RGB(129,160,183));
        text(dc,{side_.x+12,side_.y+50,side_.w-24,18},"OBSERVABLE",RGB(129,160,183));
        text(dc,{side_.x+12,side_.y+99,side_.w-24,18},"PRESET / resets state",RGB(129,160,183));
        for(const auto&b:buttons_)drawButton(dc,b);
        int saved=SaveDC(dc);IntersectClipRect(dc,sliderClip_.x,sliderClip_.y,sliderClip_.x+sliderClip_.w,sliderClip_.y+sliderClip_.h);
        for(int i=0;i<int(sliders_.size());i++) {
            const auto&s=sliders_[i];const auto b=sliderBox(i);
            if(b.y+b.h<sliderClip_.y||b.y>sliderClip_.y+sliderClip_.h)continue;
            text(dc,{b.x,b.y,b.w-82,22},s.title,RGB(182,202,220));
            text(dc,{b.x+b.w-88,b.y,88,22},number(value(s.key),6),RGB(232,231,201),DT_RIGHT);
            const double v=std::clamp(value(s.key),s.lo,s.hi);
            double u=s.logarithmic?std::log(v/s.lo)/std::log(s.hi/s.lo):(v-s.lo)/(s.hi-s.lo);
            fill(dc,{b.x,b.y+30,b.w,3},RGB(43,57,74));
            fill(dc,{b.x,b.y+30,int(b.w*u),3},RGB(56,133,157));
            fill(dc,{b.x+int(u*(b.w-1))-3,b.y+26,7,11},RGB(147,222,223));
        }
        if(!weyl()) {
            int y=sliderClip_.y+int(sliders_.size())*49+5-scroll_;
            drawButton(dc,{MatchToggle,{sliderClip_.x+10,y,sliderClip_.w-28,26},settings_.phase.matchedStep?"KICK / EPSILON x DT":"KICK / ORIGINAL EPSILON",settings_.phase.matchedStep});
            drawButton(dc,{MemoryToggle,{sliderClip_.x+10,y+30,sliderClip_.w-28,26},settings_.phase.continuousMemory?"MEMORY / CONTINUOUS T":"MEMORY / PER-STEP RHO",settings_.phase.continuousMemory});
        }
        RestoreDC(dc,saved);
        int content=int(sliders_.size())*49+(weyl()?0:64);
        if(content>sliderClip_.h) {
            int h=std::max(20,sliderClip_.h*sliderClip_.h/content),y=sliderClip_.y+(sliderClip_.h-h)*scroll_/std::max(1,content-sliderClip_.h);
            fill(dc,{sliderClip_.x+sliderClip_.w-7,sliderClip_.y,3,sliderClip_.h},RGB(34,46,61));
            fill(dc,{sliderClip_.x+sliderClip_.w-8,y,5,h},RGB(76,109,134));
        }
        fill(dc,{0,height_-29,width_,29},RGB(19,29,41));
        text(dc,{12,height_-28,width_-24,27},message_,RGB(172,201,220));
        BitBlt(target,0,0,width_,height_,dc,0,0,SRCCOPY);
        SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);
    }
    qft::C at(int x,int y)const {
        int local=x-canvas_.x,w=canvas_.w;
        if(!weyl()){int left=w/2;if(local>=left){local-=left;w-=left;}else w=left;}
        return qft::worldAt(settings_.view.camera,local,y-canvas_.y,w,canvas_.h);
    }
    void sliderSet(int i,int x) {
        if(i<0||i>=int(sliders_.size()))return;
        const auto&s=sliders_[i];auto b=sliderBox(i);double t=std::clamp(double(x-b.x)/std::max(1,b.w-1),0.0,1.0);
        double v=s.logarithmic?s.lo*std::pow(s.hi/s.lo,t):s.lo+(s.hi-s.lo)*t;
        if(s.integer)v=std::round(v);
        // Make the central zero of signed operator sliders easy to select.
        if(s.lo<0&&s.hi>0&&std::abs(v)<(s.hi-s.lo)*.006)v=0;
        if(value(s.key)==v)return;setValue(s.key,v);publish();
    }
    std::filesystem::path capturePath(const wchar_t* extension) {
        auto dir=root_/L"captures";std::filesystem::create_directories(dir);
        SYSTEMTIME t{};GetLocalTime(&t);wchar_t name[160];
        swprintf(name,160,L"qft_%04u%02u%02u_%02u%02u%02u_%03u%ls",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,extension);
        return dir/name;
    }
    void saveBitmap() {
        if(!frame_||frame_->image.pixels.empty()){status("SAVE / no completed image available");return;}
        auto path=capturePath(L".bmp");const auto&im=frame_->image;
        BITMAPFILEHEADER f{};BITMAPINFOHEADER h{};
        f.bfType=0x4d42;f.bfOffBits=sizeof(f)+sizeof(h);f.bfSize=f.bfOffBits+DWORD(im.pixels.size()*4);
        h.biSize=sizeof(h);h.biWidth=im.width;h.biHeight=-im.height;h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
        std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(&f),sizeof(f));out.write(reinterpret_cast<const char*>(&h),sizeof(h));
        out.write(reinterpret_cast<const char*>(im.pixels.data()),std::streamsize(im.pixels.size()*4));
        if(!out)throw std::runtime_error("BMP write failed");
        status("SAVED / captures/"+path.filename().string()+" / completed frame, stride "+std::to_string(im.stride));
    }
    void exportDiagnostics() {
        if(!frame_||!frame_->snapshot){status("EXPORT / no completed state available");return;}
        auto path=capturePath(L".csv");std::ofstream out(path);out<<std::setprecision(17);
        const auto&s=frame_->settings;const auto&snap=*frame_->snapshot;
        if(s.view.model==qft::Model::Weyl){
            out<<"model,epoch,time,steps,label_re,label_im,shell,amplitude_re,amplitude_im,probability\n";
            for(int k=0;k<qft::Levels;k++) {const auto a=frame_->selectedState[k];
                out<<"weyl468,"<<snap.epoch<<','<<snap.weylTime<<','<<snap.weylSteps<<','<<s.view.selectedZ.real()<<','<<s.view.selectedZ.imag()<<','<<k<<','<<a.real()<<','<<a.imag()<<','<<std::norm(a)<<'\n';}
            auto matrixPath=path;matrixPath.replace_filename(path.stem().string()+"_propagator.csv");std::ofstream matrix(matrixPath);matrix<<std::setprecision(17)<<"row,column,real,imaginary\n";
            for(int r=0;r<qft::Levels;r++)for(int c=0;c<qft::Levels;c++){auto a=snap.propagator[r*qft::Levels+c];matrix<<r<<','<<c<<','<<a.real()<<','<<a.imag()<<'\n';}
            if(!matrix)throw std::runtime_error("Propagator export failed");
        }else{
            out<<"mode,N,label_re,label_im,zN_re,zN_im,mN_re,mN_im,min_denominator,escape_step\n";
            for(int mode=0;mode<2;mode++) {const auto&p=frame_->selectedPhase[mode];
                out<<mode<<','<<s.phase.iterations<<','<<s.view.selectedZ.real()<<','<<s.view.selectedZ.imag()<<','<<p.z.real()<<','<<p.z.imag()<<','<<p.m.real()<<','<<p.m.imag()<<','<<p.minDenominator<<','<<p.escaped<<'\n';}
        }
        if(!out)throw std::runtime_error("Diagnostic export failed");
        auto paramsPath=path;paramsPath.replace_extension(L".qft");writeParameters(paramsPath,s,speed_);
        status("EXPORTED / captures/"+path.filename().string()+" / state diagnostics + parameter file");
    }
    static void writeParameters(const std::filesystem::path& path,const qft::Settings& s,double speed) {
        std::ofstream out(path);out<<std::setprecision(17)<<"QFT_PARAMETERS 1\n";
        auto v=[&](const char*n,double x){out<<n<<' '<<x<<'\n';};
        v("model",int(s.view.model));v("observable",s.view.observable);v("shell",s.view.selectedShell);
        v("camera_x",s.view.camera.cx);v("camera_y",s.view.camera.cy);v("camera_scale",s.view.camera.scale);
        v("selected_x",s.view.selectedZ.real());v("selected_y",s.view.selectedZ.imag());v("gain",s.view.gain);
        v("gpu",s.view.useGpu);v("trails",0);v("speed",speed);
        v("chi",s.weyl.chi);v("q4c",s.weyl.q4c);v("q4s",s.weyl.q4s);v("q6c",s.weyl.q6c);v("q6s",s.weyl.q6s);v("q8c",s.weyl.q8c);v("q8s",s.weyl.q8s);v("weyl_dt",s.weyl.dt);
        v("epsilon",s.phase.epsilon);v("q",s.phase.q);v("rho",s.phase.rho);v("phase_dt",s.phase.dt);
        v("anchor_x",s.phase.anchor.real());v("anchor_y",s.phase.anchor.imag());v("iterations",s.phase.iterations);
        v("escape",s.phase.escapeRadius);v("matched",s.phase.matchedStep);v("continuous_memory",s.phase.continuousMemory);v("memory_time",s.phase.memoryTime);
        if(!out)throw std::runtime_error("Parameter write failed");
    }
    std::filesystem::path parametersDialog(bool save) {
        wchar_t name[32768]=L"qft_parameters.qft";OPENFILENAMEW d{};d.lStructSize=sizeof(d);d.hwndOwner=window_;
        d.lpstrFilter=L"QFT parameters (*.qft)\0*.qft\0All files\0*.*\0\0";d.lpstrFile=name;d.nMaxFile=32768;d.lpstrDefExt=L"qft";
        d.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
        d.lpstrTitle=save?L"Save QFT parameters (loading resets simulation)":L"Load QFT parameters and reset simulation";
        if(save?GetSaveFileNameW(&d):GetOpenFileNameW(&d))return std::filesystem::path(name);return {};
    }
    void loadParameters(const std::filesystem::path& path) {
        std::ifstream in(path);std::string magic;int version=0;if(!(in>>magic>>version)||magic!="QFT_PARAMETERS"||version!=1)throw std::runtime_error("Unsupported parameter file");
        std::map<std::string,double> values;std::string key;double val;
        while(in>>key){if(!(in>>val)||!std::isfinite(val)||!values.emplace(key,val).second)throw std::runtime_error("Malformed parameter field");}
        if(!in.eof()||values.size()!=31)throw std::runtime_error("Incomplete parameter file");
        auto get=[&](const char*n,double lo,double hi){auto i=values.find(n);if(i==values.end()||i->second<lo||i->second>hi)throw std::runtime_error(std::string("Invalid parameter: ")+n);return i->second;};
        auto integer=[&](const char*n,int lo,int hi){double x=get(n,lo,hi);if(x!=std::floor(x))throw std::runtime_error("Noninteger parameter");return int(x);};
        qft::Settings s;
        s.view.model=qft::Model(integer("model",0,1));s.view.observable=integer("observable",0,s.view.model==qft::Model::Weyl?13:4);
        s.view.selectedShell=integer("shell",0,31);s.view.camera={get("camera_x",-1e9,1e9),get("camera_y",-1e9,1e9),get("camera_scale",1e-8,1e6)};
        s.view.selectedZ={get("selected_x",-1e9,1e9),get("selected_y",-1e9,1e9)};s.view.gain=get("gain",.15,8);
        s.view.useGpu=integer("gpu",0,1)!=0;integer("trails",0,1);s.view.trails=false;double speed=get("speed",.125,8);
        s.weyl.chi=get("chi",-.2,.2);s.weyl.q4c=get("q4c",-.35,.35);s.weyl.q4s=get("q4s",-.35,.35);
        s.weyl.q6c=get("q6c",-.22,.22);s.weyl.q6s=get("q6s",-.22,.22);s.weyl.q8c=get("q8c",-.14,.14);s.weyl.q8s=get("q8s",-.14,.14);s.weyl.dt=get("weyl_dt",.00001,.02);
        s.phase.epsilon=get("epsilon",-1.25,1.25);s.phase.q=get("q",.05,.95);s.phase.rho=get("rho",0,.995);s.phase.dt=get("phase_dt",.01,1);
        s.phase.anchor={get("anchor_x",-2.5,2.5),get("anchor_y",-2.5,2.5)};s.phase.iterations=integer("iterations",1,128);s.phase.escapeRadius=get("escape",2,128);
        s.phase.matchedStep=integer("matched",0,1)!=0;s.phase.continuousMemory=integer("continuous_memory",0,1)!=0;s.phase.memoryTime=get("memory_time",.05,40);
        settings_=s;speed_=speed;paused_=true;scroll_=0;SendMessageW(modelCombo_,CB_SETCURSEL,int(s.view.model),0);fillViews();publish(true);
        status("LOADED / parameters restored; simulation reset and paused");
    }
    void action(int a) {
        try{
            if(a==Play){if(weyl()){paused_=!paused_;publish();}else status("FINITE FIELD / adjust N or operator parameters");}
            else if(a==Step){
                paused_=true;
                if(weyl())++stepRequests_;
                else settings_.phase.iterations=std::min(128,settings_.phase.iterations+1);
                publish();
            }
            else if(a==Reset){if(!weyl())settings_.phase.iterations=20;publish(true);status(weyl()?"RESET / state and simulation clock restored; coefficients retained":"FINITE FIELD / N restored to 20");}
            else if(a==Zero){if(weyl()){double dt=settings_.weyl.dt;settings_.weyl={};settings_.weyl.dt=dt;}else settings_.phase.epsilon=0;publish();status("ZERO / coefficients changed; current state retained");}
            else if(a==Home){settings_.view.camera={0,0,weyl()?2.6:2.0};publish();}
            else if(a==Gpu){
                if(forceCpu_)status("CPU ONLY / startup backend policy is active");
                else {settings_.view.useGpu=!settings_.view.useGpu;publish();}
            }
            else if(a==MaxRender){
                renderMode_=renderMode_==render_profile::Mode::Max?render_profile::Mode::Responsive:render_profile::Mode::Max;
                system_resources::setFullUtilization(renderMode_==render_profile::Mode::Max);
                publish();
                const auto limits=render_profile::cpuLimits(renderMode_,configuredThreads_,system_resources::logicalProcessors(),false);
                status(renderMode_==render_profile::Mode::Max?
                    "MAX RENDER / full canvas resolution; CPU worker budget "+std::to_string(limits.acceleratedFallback):
                    "RESPONSIVE / coarse playback and progressive paused rendering");
            }
            else if(a==Bitmap)saveBitmap();
            else if(a==Diagnostics)exportDiagnostics();
            else if(a==SaveParameters){auto p=parametersDialog(true);if(!p.empty()){writeParameters(p,settings_,speed_);status("SAVED / parameters only; loading starts a new simulation");}}
            else if(a==LoadParameters){auto p=parametersDialog(false);if(!p.empty())loadParameters(p);}
            else if(a==Catalogue){
                wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);
                std::wstring args=L"--no-settings";
                args+=renderMode_==render_profile::Mode::Max?L" --max-render":L" --responsive-render";
                if(configuredThreads_)args+=L" --threads "+std::to_wstring(configuredThreads_);
                else args+=L" --threads-auto";
                if(forceCpu_||!settings_.view.useGpu)args+=L" --cpu";
                auto result=ShellExecuteW(window_,L"open",exe,args.c_str(),root_.c_str(),SW_SHOWNORMAL);
                if(reinterpret_cast<INT_PTR>(result)<=32)throw std::runtime_error("Could not launch main catalogue");
            }
            else if(a==MatchToggle){settings_.phase.matchedStep=!settings_.phase.matchedStep;publish();}
            else if(a==MemoryToggle){settings_.phase.continuousMemory=!settings_.phase.continuousMemory;publish();}
        }catch(const std::exception&e){status(std::string("ERROR / ")+e.what());}
    }
    void mouseDown(int x,int y) {
        for(const auto&b:buttons_)if(b.box.contains(x,y)){action(b.action);return;}
        if(sliderClip_.contains(x,y)) {
            for(int i=0;i<int(sliders_.size());i++)if(sliderBox(i).contains(x,y)){activeSlider_=i;SetCapture(window_);sliderSet(i,x);return;}
            if(!weyl()){int py=sliderClip_.y+int(sliders_.size())*49+5-scroll_;int d=y-py;
                if(x>=sliderClip_.x+10&&x<sliderClip_.x+sliderClip_.w-18&&d>=0&&d<56){if(d<26)action(MatchToggle);else if(d>=30)action(MemoryToggle);return;}}
        }
        if(canvas_.contains(x,y)){dragging_=true;dragX_=x;dragY_=y;dragDistance_=0;dragCamera_=settings_.view.camera;SetCapture(window_);return;}
        if(weyl()&&inspector_.contains(x,y)) {
            int w=std::max(160,inspector_.w*55/100),left=inspector_.x+12;
            if(x>=left&&x<left+w&&y>=inspector_.y+35){settings_.view.selectedShell=std::clamp((x-left)*qft::Levels/w,0,qft::Levels-1);publish();}
        }
    }
    void mouseMove(int x,int y) {
        if(activeSlider_>=0){sliderSet(activeSlider_,x);return;}
        if(dragging_){int dx=x-dragX_,dy=y-dragY_;dragDistance_=std::max(dragDistance_,std::abs(dx)+std::abs(dy));
            settings_.view.camera.cx=dragCamera_.cx-2*dragCamera_.scale*dx/canvas_.h;
            settings_.view.camera.cy=dragCamera_.cy+2*dragCamera_.scale*dy/canvas_.h;publish();}
    }
    void mouseUp(int x,int y) {
        if(dragging_&&dragDistance_<4&&canvas_.contains(x,y)){settings_.view.selectedZ=at(x,y);publish();}
        dragging_=false;activeSlider_=-1;ReleaseCapture();
    }
    void wheel(int x,int y,int delta) {
        if(sliderClip_.contains(x,y)||side_.contains(x,y)) {
            int content=int(sliders_.size())*49+(weyl()?0:64);scroll_=std::clamp(scroll_-(delta>0?65:-65),0,std::max(0,content-sliderClip_.h));InvalidateRect(window_,nullptr,FALSE);return;
        }
        if(canvas_.contains(x,y)) {
            auto before=at(x,y);settings_.view.camera.scale=std::clamp(settings_.view.camera.scale*std::pow(.8,double(delta)/WHEEL_DELTA),1e-8,1e6);
            auto after=at(x,y);settings_.view.camera.cx+=before.real()-after.real();settings_.view.camera.cy+=before.imag()-after.imag();publish();
        }
    }
    void fullscreen() {
        if(!full_){previousStyle_=GetWindowLongW(window_,GWL_STYLE);GetWindowPlacement(window_,&previousPlacement_);MONITORINFO m{sizeof(MONITORINFO)};
            GetMonitorInfoW(MonitorFromWindow(window_,MONITOR_DEFAULTTONEAREST),&m);SetWindowLongW(window_,GWL_STYLE,previousStyle_&~WS_OVERLAPPEDWINDOW);
            SetWindowPos(window_,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_FRAMECHANGED);full_=true;
        }else{SetWindowLongW(window_,GWL_STYLE,previousStyle_);SetWindowPlacement(window_,&previousPlacement_);SetWindowPos(window_,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);full_=false;}
    }
    LRESULT handle(UINT message,WPARAM w,LPARAM l) {
        switch(message){
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(window_,&ps);paint(dc);EndPaint(window_,&ps);return 0;}
        case WM_SIZE:if(w!=SIZE_MINIMIZED&&modelCombo_){layout();publish();}return 0;
        case WM_GETMINMAXINFO:{auto*m=reinterpret_cast<MINMAXINFO*>(l);m->ptMinTrackSize={980,700};return 0;}
        case WM_LBUTTONDOWN:mouseDown(GET_X_LPARAM(l),GET_Y_LPARAM(l));return 0;
        case WM_LBUTTONUP:mouseUp(GET_X_LPARAM(l),GET_Y_LPARAM(l));return 0;
        case WM_MOUSEMOVE:mouseMove(GET_X_LPARAM(l),GET_Y_LPARAM(l));return 0;
        case WM_RBUTTONDOWN:if(canvas_.contains(GET_X_LPARAM(l),GET_Y_LPARAM(l))){settings_.view.selectedZ=at(GET_X_LPARAM(l),GET_Y_LPARAM(l));publish();}return 0;
        case WM_MOUSEWHEEL:{POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(window_,&p);wheel(p.x,p.y,GET_WHEEL_DELTA_WPARAM(w));return 0;}
        case WM_CAPTURECHANGED:dragging_=false;activeSlider_=-1;return 0;
        case WM_COMMAND:
            if(HIWORD(w)==CBN_SELCHANGE){int id=LOWORD(w);
                if(id==ModelCombo){settings_.view.model=qft::Model(SendMessageW(modelCombo_,CB_GETCURSEL,0,0));settings_.view.observable=0;settings_.view.camera={0,0,weyl()?2.6:2.0};paused_=true;scroll_=0;fillViews();publish(true);}
                else if(id==ViewCombo){settings_.view.observable=int(SendMessageW(viewCombo_,CB_GETCURSEL,0,0));publish();}
                else if(id==PresetCombo)preset(int(SendMessageW(presetCombo_,CB_GETCURSEL,0,0)));
                SetFocus(window_);
            }return 0;
        case WM_CTLCOLORLISTBOX:case WM_CTLCOLOREDIT:case WM_CTLCOLORSTATIC:{HDC dc=reinterpret_cast<HDC>(w);SetTextColor(dc,RGB(215,229,240));SetBkColor(dc,RGB(27,37,51));return reinterpret_cast<LRESULT>(controlBrush_);}
        case WM_KEYDOWN:
            if(w==VK_F9){if(!(l&(LPARAM(1)<<30)))action(MaxRender);}
            else if(w==VK_SPACE)action(Play);else if(w==VK_F11)fullscreen();else if(w=='S')action(Bitmap);else if(w=='R')action(Reset);else if(w==VK_RIGHT)action(Step);return 0;
        case ReadyMessage:{std::shared_ptr<const Presented> p;{std::lock_guard<std::mutex> lock(mutex_);p=completed_;}
            if(p&&p->image.revision==revision_.load()){
                frame_=std::move(p);
                if(Clock::now()>=noticeUntil_)message_="Drag: pan / wheel: zoom / right-click: inspect / controls scroll / F9: max render / F11: fullscreen";
                InvalidateRect(window_,nullptr,FALSE);
            }return 0;}
        case StatusMessage:{std::string s;{std::lock_guard<std::mutex> lock(mutex_);s=workerMessage_;}status(s,false);return 0;}
        case WM_DESTROY:closing_=true;cv_.notify_all();PostQuitMessage(0);return 0;
        }
        return DefWindowProcW(window_,message,w,l);
    }
    static LRESULT CALLBACK procedure(HWND hwnd,UINT message,WPARAM w,LPARAM l) {
        App*a=reinterpret_cast<App*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(message==WM_NCCREATE){a=static_cast<App*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams);a->window_=hwnd;SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(a));}
        if(!a)return DefWindowProcW(hwnd,message,w,l);
        try{return a->handle(message,w,l);}catch(const std::exception&e){a->status(std::string("UI ERROR / ")+e.what());return 0;}catch(...){return DefWindowProcW(hwnd,message,w,l);}
    }
public:
    ~App(){closing_=true;cv_.notify_all();if(worker_.joinable())worker_.join();if(font_)DeleteObject(font_);if(small_)DeleteObject(small_);if(title_)DeleteObject(title_);if(controlBrush_)DeleteObject(controlBrush_);}
    int run(HINSTANCE instance,int show,bool maxRender=false,unsigned threads=0,bool forceCpu=false) {
        renderMode_=maxRender?render_profile::Mode::Max:render_profile::Mode::Responsive;
        system_resources::setFullUtilization(renderMode_==render_profile::Mode::Max);
        configuredThreads_=threads?std::clamp(threads,1u,system_resources::MaxWorkers):0;
        forceCpu_=forceCpu;
        if(forceCpu_)settings_.view.useGpu=false;
        instance_=instance;wchar_t exe[32768];GetModuleFileNameW(nullptr,exe,32768);root_=std::filesystem::path(exe).parent_path();
        font_=CreateFontW(-15,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        small_=CreateFontW(-13,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        title_=CreateFontW(-21,0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        controlBrush_=CreateSolidBrush(RGB(27,37,51));
        WNDCLASSW wc{};wc.lpfnWndProc=procedure;wc.hInstance=instance;wc.lpszClassName=L"FraktalfakturQftStructureNative";
        wc.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));wc.hIcon=LoadIconW(nullptr,MAKEINTRESOURCEW(32512));
        if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return 1;
        HWND h=CreateWindowExW(0,wc.lpszClassName,L"FRAKTALFAKTUR / QFT Structure Native 0.2.0",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,1280,850,nullptr,nullptr,instance,this);
        if(!h)return 1;
        auto combo=[&](int id){HWND c=CreateWindowExW(0,L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL,0,0,250,250,h,reinterpret_cast<HMENU>(INT_PTR(id)),instance,nullptr);SendMessageW(c,WM_SETFONT,reinterpret_cast<WPARAM>(font_),TRUE);return c;};
        modelCombo_=combo(ModelCombo);viewCombo_=combo(ViewCombo);presetCombo_=combo(PresetCombo);
        SendMessageW(modelCombo_,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Canonical Fock / Weyl 4-6-8"));
        SendMessageW(modelCombo_,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(L"Operator phaseflow / adaptive + echo"));SendMessageW(modelCombo_,CB_SETCURSEL,0,0);
        fillViews();layout();publish();
        ShowWindow(h,show);UpdateWindow(h);
        worker_=std::thread([this]{workerLoop();});
        MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){
            if(msg.message==WM_KEYDOWN&&msg.wParam==VK_F9&&msg.hwnd!=window_&&IsChild(window_,msg.hwnd)){
                SendMessageW(window_,WM_KEYDOWN,msg.wParam,msg.lParam);continue;
            }
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        closing_=true;cv_.notify_all();if(worker_.joinable())worker_.join();return int(msg.wParam);
    }
};
inline int run(HINSTANCE instance,int show=SW_SHOWDEFAULT,bool maxRender=false,unsigned threads=0,bool forceCpu=false){
    App app;return app.run(instance,show,maxRender,threads,forceCpu);
}
}
