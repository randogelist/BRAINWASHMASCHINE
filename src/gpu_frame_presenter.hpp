#pragma once
// UI-thread-only D3D11 cache/presenter for completed CPU-rendered BGRA frames.
// The caller owns phase/state, cache invalidation, and hiding this child when
// parent-drawn overlays are visible. No D3D calls occur on the audio thread.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_4.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <limits>
#include <new>
#include <string>
#include <vector>
#include "gpu_cache_plan.hpp"
#include "gpu_upload_stats.hpp"

namespace gpu_frame {
template <typename T> class Ptr {
    T* value_=nullptr;
public:
    Ptr()=default;
    ~Ptr(){reset();}
    Ptr(const Ptr&)=delete;
    Ptr& operator=(const Ptr&)=delete;
    Ptr(Ptr&& p) noexcept:value_(p.value_){p.value_=nullptr;}
    Ptr& operator=(Ptr&& p) noexcept {if(this!=&p){reset();value_=p.value_;p.value_=nullptr;}return *this;}
    void reset(){if(value_){value_->Release();value_=nullptr;}}
    T* get() const{return value_;}
    T* operator->() const{return value_;}
    T** put(){reset();return &value_;}
    explicit operator bool() const{return value_!=nullptr;}
};

// WORKFLOW[WF05] See workflow/worker_entry.hpp. This GPU cache presents
// completed CPU-rendered BGRA frames; it does not compute the fractal. Colour,
// exposure and geometry are baked into each frame and belong to its cache identity.
class Presenter {
    HWND parent_=nullptr,child_=nullptr;
    Ptr<ID3D11Device> device_;
    Ptr<ID3D11DeviceContext> context_;
    Ptr<IDXGISwapChain> swap_;
    Ptr<ID3D11Texture2D> back_,staging_;
    std::vector<Ptr<ID3D11Texture2D>> frames_;
    int width_=0,height_=0;
    std::uint64_t cap_=0,allocated_=0,available_=std::numeric_limits<std::uint64_t>::max();
    std::size_t current_=std::size_t(-1);
    std::string error_;
    gpu_upload_stats::Stats uploadStats_{};
    bool presentFailed_=false;
    static constexpr std::uint64_t kHardCap=12000000000ull;
    bool fail(const char* message){error_=message;return false;}
    bool failHr(const char* message,HRESULT hr){
        char buf[160];wsprintfA(buf,"%s (0x%08lX)",message,static_cast<unsigned long>(hr));
        error_=buf;return false;
    }
    static LRESULT CALLBACK windowProc(HWND hwnd,UINT message,WPARAM wp,LPARAM lp){
        Presenter* self=reinterpret_cast<Presenter*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(message==WM_NCCREATE){
            const CREATESTRUCTW* cs=reinterpret_cast<const CREATESTRUCTW*>(lp);
            self=static_cast<Presenter*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if(message==WM_NCHITTEST)return HTTRANSPARENT;
        if(message==WM_ERASEBKGND)return 1;
        if(message==WM_PAINT){
            PAINTSTRUCT ps;BeginPaint(hwnd,&ps);
            if(self && self->current_<self->frames_.size())self->presentCurrent();
            EndPaint(hwnd,&ps);return 0;
        }
        if(message==WM_NCDESTROY)SetWindowLongPtrW(hwnd,GWLP_USERDATA,0);
        return DefWindowProcW(hwnd,message,wp,lp);
    }
    bool presentCurrent(){
        if(!context_ || !swap_ || !back_ || current_>=frames_.size() || !frames_[current_]){presentFailed_=true;return fail("GPU frame unavailable");}
        context_->CopyResource(back_.get(),frames_[current_].get());
        const HRESULT hr=swap_->Present(0,0);
        if(FAILED(hr)){presentFailed_=true;return failHr("GPU present failed",hr);}
        return true;
    }
    void updateAvailable(){
        available_=std::numeric_limits<std::uint64_t>::max();
        Ptr<IDXGIDevice> dx;
        if(FAILED(device_->QueryInterface(__uuidof(IDXGIDevice),reinterpret_cast<void**>(dx.put()))))return;
        Ptr<IDXGIAdapter> adapter;
        if(FAILED(dx->GetAdapter(adapter.put())))return;
        Ptr<IDXGIAdapter3> a3;
        if(FAILED(adapter->QueryInterface(__uuidof(IDXGIAdapter3),reinterpret_cast<void**>(a3.put()))))return;
        DXGI_QUERY_VIDEO_MEMORY_INFO info{};
        if(FAILED(a3->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&info)))return;
        available_=info.Budget>info.CurrentUsage?info.Budget-info.CurrentUsage:0;
    }
public:
    Presenter()=default;
    Presenter(const Presenter&)=delete;
    Presenter& operator=(const Presenter&)=delete;
    ~Presenter(){destroy();}
    bool initialize(HWND parent,int width,int height,std::uint64_t capBytes){
        destroy();error_.clear();
        if(!parent || width<1 || height<1 || width>D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION || height>D3D11_REQ_TEXTURE2D_U_OR_V_DIMENSION)
            return fail("Invalid GPU canvas dimensions");
        parent_=parent;width_=width;height_=height;cap_=std::min(capBytes,kHardCap);
        HINSTANCE instance=GetModuleHandleW(nullptr);
        const wchar_t* className=L"FraktalGpuFramePresenter_v1";
        WNDCLASSW wc{};wc.lpfnWndProc=windowProc;wc.hInstance=instance;wc.lpszClassName=className;
        if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return fail("GPU canvas class registration failed");
        child_=CreateWindowExW(WS_EX_TRANSPARENT,className,L"",WS_CHILD,0,0,width,height,parent,nullptr,instance,this);
        if(!child_)return fail("GPU canvas creation failed");
        DXGI_SWAP_CHAIN_DESC sd{};
        sd.BufferDesc.Width=static_cast<UINT>(width);sd.BufferDesc.Height=static_cast<UINT>(height);
        sd.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;sd.SampleDesc.Count=1;
        sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.BufferCount=1;sd.OutputWindow=child_;
        sd.Windowed=TRUE;sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
        D3D_FEATURE_LEVEL level=D3D_FEATURE_LEVEL_11_0,actual{};
        HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&level,1,
            D3D11_SDK_VERSION,&sd,swap_.put(),device_.put(),&actual,context_.put());
        if(FAILED(hr)){failHr("GPU device or swapchain unavailable",hr);destroy();return false;}
        hr=swap_->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void**>(back_.put()));
        if(FAILED(hr)){failHr("GPU backbuffer unavailable",hr);destroy();return false;}
        updateAvailable();return true;
    }
    std::uint64_t hardwareAvailable() const{return available_;}
    std::uint64_t memoryBudget() const{return cap_;}
    std::uint64_t allocatedBytes() const{return allocated_;}
    gpu_upload_stats::Stats uploadStats() const{return uploadStats_;}
    const char* error() const{return error_.c_str();}
    bool presentationFailed() const{return presentFailed_;}
    bool plan(std::size_t count,int width,int height){
        clear();
        if(!device_ || !context_ || !swap_ || width!=width_ || height!=height_ || count<2 || count>gpu_cache_plan::kMaxFrames)
            return fail("Invalid GPU frame cache plan");
        const std::uint64_t per=std::uint64_t(width)*std::uint64_t(height)*4ull;
        if(per>cap_ || count>cap_/per)return fail("GPU frame plan exceeds budget");
        try{frames_.resize(count);}catch(const std::bad_alloc&){return fail("GPU frame metadata allocation failed");}
        return true;
    }
    bool upload(std::size_t index,const std::uint32_t* bgra){
        if(index>=frames_.size() || !bgra || !device_)return fail("Invalid GPU frame upload");
        if(frames_[index])return fail("GPU frame slot already populated");
        const std::uint64_t bytes=std::uint64_t(width_)*std::uint64_t(height_)*4ull;
        if(bytes>cap_ || allocated_>cap_-bytes)return fail("GPU frame cache budget exceeded");
        D3D11_TEXTURE2D_DESC d{};d.Width=static_cast<UINT>(width_);d.Height=static_cast<UINT>(height_);
        d.MipLevels=1;d.ArraySize=1;d.Format=DXGI_FORMAT_B8G8R8A8_UNORM;d.SampleDesc.Count=1;
        d.Usage=D3D11_USAGE_IMMUTABLE;d.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=bgra;data.SysMemPitch=static_cast<UINT>(width_)*4u;
        const auto start=std::chrono::steady_clock::now();
        HRESULT hr=device_->CreateTexture2D(&d,&data,frames_[index].put());
        if(FAILED(hr))return failHr("GPU frame allocation or upload failed",hr);
        const auto elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        uploadStats_.record(bytes,elapsed);
        allocated_+=bytes;return true;
    }
    bool show(std::size_t index){
        if(index>=frames_.size() || !frames_[index])return fail("GPU frame slot unavailable");
        current_=index;return presentCurrent();
    }
    bool readback(std::size_t index,std::vector<std::uint32_t>& pixels){
        if(index>=frames_.size() || !frames_[index] || !context_)return fail("GPU readback slot unavailable");
        if(!staging_){
            D3D11_TEXTURE2D_DESC d{};frames_[index]->GetDesc(&d);d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
            HRESULT hr=device_->CreateTexture2D(&d,nullptr,staging_.put());
            if(FAILED(hr))return failHr("GPU readback allocation failed",hr);
        }
        try{pixels.resize(std::size_t(width_)*std::size_t(height_));}catch(const std::bad_alloc&){return fail("GPU readback buffer allocation failed");}
        context_->CopyResource(staging_.get(),frames_[index].get());
        D3D11_MAPPED_SUBRESOURCE map{};HRESULT hr=context_->Map(staging_.get(),0,D3D11_MAP_READ,0,&map);
        if(FAILED(hr)){pixels.clear();return failHr("GPU readback failed",hr);}
        if(map.RowPitch<static_cast<UINT>(width_)*4u){context_->Unmap(staging_.get(),0);pixels.clear();return fail("GPU readback pitch invalid");}
        for(int y=0;y<height_;++y)std::memcpy(pixels.data()+std::size_t(y)*std::size_t(width_),
            static_cast<const unsigned char*>(map.pData)+std::size_t(y)*map.RowPitch,std::size_t(width_)*4u);
        context_->Unmap(staging_.get(),0);return true;
    }
    void setVisible(bool visible){if(child_)ShowWindow(child_,visible?SW_SHOWNOACTIVATE:SW_HIDE);}
    void setClipWidth(int width){
        if(!child_)return;
        HRGN r=CreateRectRgn(0,0,std::max(0,std::min(width,width_)),height_);
        if(r && !SetWindowRgn(child_,r,TRUE))DeleteObject(r);
    }
    void clear(){setVisible(false);frames_.clear();staging_.reset();allocated_=0;current_=std::size_t(-1);presentFailed_=false;uploadStats_.clear();}
    void destroy(){
        clear();back_.reset();swap_.reset();context_.reset();device_.reset();
        if(child_ && IsWindow(child_))DestroyWindow(child_);
        child_=nullptr;parent_=nullptr;width_=height_=0;cap_=0;available_=std::numeric_limits<std::uint64_t>::max();
    }
};
}
