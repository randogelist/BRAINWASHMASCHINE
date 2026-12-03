#pragma once
#include "qft_types.hpp"
#include "qft_phase.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d11.h>
#include "shader_cache.hpp"
#endif

namespace qft {
// Compute-only device. All calls belong to the single QFT render worker.
// State evolution remains CPU double; this backend evaluates observables.
class GpuBackend {
    bool attempted_=false, ready_=false, unavailable_=false;
    std::string status_="GPU not initialized";
#ifdef _WIN32
    template<class T> struct Ptr {
        T* p=nullptr;
        ~Ptr(){if(p)p->Release();}
        T** put(){if(p)p->Release();p=nullptr;return &p;}
        T* operator->()const{return p;}
    };
    Ptr<ID3D11Device> device_;
    Ptr<ID3D11DeviceContext> context_;
    Ptr<ID3D11ComputeShader> shader_;
    Ptr<ID3D11Buffer> parameters_, matrix_, output_, readback_;
    Ptr<ID3D11ShaderResourceView> matrixView_;
    Ptr<ID3D11UnorderedAccessView> outputView_;
    std::size_t capacity_=0;
    struct Params {
        int dims[4];
        float camera[4];
        float phase0[4];
        float phase1[4];
        int config[4];
        float extra[4];
        int timePlan[4];
        float timeKick[4];
        float timeInfo[4];
    };
    static_assert(sizeof(Params)==144,"QFT constant-buffer layout");
    static const char* source(){return R"QFTHLSL(
cbuffer Parameters : register(b0) {
    int4 dims;
    float4 camera;
    float4 phase0;
    float4 phase1;
    int4 config;
    float4 extra;
    int4 timePlan;
    float4 timeKick;
    float4 timeInfo;
};
StructuredBuffer<float2> Prop : register(t0);
RWStructuredBuffer<uint> Pixels : register(u0);
static const float PI=3.14159265358979323846;
float2 mulc(float2 a,float2 b){return float2(a.x*b.x-a.y*b.y,a.x*b.y+a.y*b.x);}
float2 conjc(float2 a){return float2(a.x,-a.y);}
float absc(float2 a){return sqrt(dot(a,a));}
float2 divc(float2 a,float2 b){return mulc(a,conjc(b))/dot(b,b);}
uint rgb(float3 c){
    uint3 b=(uint3)floor(saturate(c)*255.0+0.5);
    return 0xff000000u|(b.x<<16)|(b.y<<8)|b.z;
}
float3 hsv(float h,float s,float v) {
    float3 p=abs(frac(h+float3(0,2.0/3.0,1.0/3.0))*6.0-3.0);
    return v*lerp(float3(1,1,1),saturate(p-1.0),s);
}
uint phcolor(float2 value,float gain,float scale){
    float a=absc(value);
    if(!(a>1e-12)||!isfinite(a))return 0xff080c16u;
    float h=atan2(value.y,value.x)/(2*PI)+0.5;
    float v=0.07+0.93*(1-exp(-gain*scale*log(1+a)));
    return rgb(hsv(h,.82,v));
}
float2 world(int x,int y,int width,int height) {
    return float2(camera.x+camera.z*(float(width)/height)*(2*(x+.5)/width-1),
                  camera.y+camera.z*(1-2*(y+.5)/height));
}
uint phasePixel(int x,int y){
    int left=dims.x/2, mode=x>=left?1:0;
    int pw=mode==0?left:dims.x-left;
    int lx=mode==0?x:x-left;
    float2 seed=world(lx,y,pw,dims.y), z=seed, m=z-phase1.xy;
    float q=clamp(phase0.y,.005,.995), r=sqrt(1-q);
    float b=sqrt(q)/sqrt(1-q*q);
    float eta=phase0.x*(config.w!=0?phase0.w:1);
    float rho=clamp(phase0.z,0,.9995);
    if(config.w!=0 && extra.x>0.5)rho=exp(-phase0.w/max(extra.y,1e-8));
    float minimum=1e30;
    int escaped=-1;
    bool validState=true;
    int iterations=timePlan.z!=0?timePlan.w:clamp(config.y,1,2048);
    for(int n=0;n<iterations;++n){
        if(timePlan.z!=0){
            bool partial=n==timePlan.x;
            eta=partial?timeKick.y:timeKick.x;
            rho=partial?timeKick.w:timeKick.z;
        }
        float2 g=z-phase1.xy;
        if(mode==1){m=rho*m+(1-rho)*g;g=m;}else m=g;
        float2 den=float2(1,0)-eta*mulc(conjc(g),z)/r;
        float d2=dot(den,den);
        minimum=min(minimum,sqrt(max(0,d2)));
        if(d2<1e-18 || !isfinite(d2)){escaped=n+1;validState=false;break;}
        float2 num=z+eta*r*g-eta*b*mulc(conjc(g),mulc(z,z));
        z=divc(num,den);
        float2 relative=z-phase1.xy;
        if(any(!isfinite(z)) || dot(relative,relative)>phase1.z*phase1.z){escaped=n+1;break;}
    }
    if(dims.w==1){
        float t=1-exp(-camera.w*.15/(.05+max(0,minimum)));
        return rgb(hsv(.64-.62*t,.87,.06+.94*t));
    }
    if(dims.w==2)return phcolor(m,camera.w,.35);
    if(dims.w==3){
        float2 r0=z-phase1.xy;
        if(!validState || minimum<1e-6 || dot(r0,r0)<1e-20 || dot(m,m)<1e-20 || any(!isfinite(z)))return 0xff080c16u;
        return phcolor(divc(m,r0),camera.w,.6);
    }
    if(escaped>=0){
        float t=timePlan.z!=0?
            (escaped<=timePlan.x?float(escaped)*timeInfo.z:1.0):
            float(escaped)/iterations;
        return rgb(hsv(mode==0?.02+.12*t:.57+.11*t,.88,.12+.72*(1-t)));
    }
    float2 rel=z-phase1.xy;
    float h=atan2(rel.y,rel.x)/(2*PI)+.5;
    float detail=.48*log(1+absc(rel))+.09*log(1+1/(.025+max(0,minimum)));
    float v=1-exp(-camera.w*(.12+detail));
    return rgb(hsv(h,.84,min(1,v)));
}
uint weylPixel(int x,int y){
    float2 z=world(x,y,dims.x,dims.y);
    float2 v[32], psi[32];
    float logs[32], radius=absc(z), maximum=0, lf=0;
    float lr=log(max(radius,1e-30));
    [unroll]for(int k=0;k<32;++k){
        if(k>0)lf+=log(float(k));
        logs[k]=k*lr-.5*lf;
        maximum=max(maximum,logs[k]);
    }
    float2 direction=radius>1e-25?z/radius:float2(1,0), power=float2(1,0);
    float norm=0;
    [unroll]for(int j=0;j<32;++j){
        float amplitude=radius>1e-25?exp(logs[j]-maximum):(j==0?1:0);
        v[j]=power*amplitude;norm+=dot(v[j],v[j]);
        power=mulc(power,direction);
    }
    float inv=rsqrt(max(norm,1e-30));
    [unroll]for(int a=0;a<32;++a)v[a]*=inv;
    [loop]for(int row=0;row<32;++row){
        float2 sum=float2(0,0);
        [loop]for(int col=0;col<32;++col)sum+=mulc(Prop[row*32+col],v[col]);
        psi[row]=sum;
    }
    float total=0,meanN=0,even=0;
    float2 ret=float2(0,0),ma=float2(0,0),m4=float2(0,0),m6=float2(0,0),m8=float2(0,0),baseline=float2(0,0);
    [loop]for(int k2=0;k2<32;++k2){
        float pk=dot(psi[k2],psi[k2]);total+=pk;meanN+=k2*pk;
        if((k2&1)==0)even+=pk;
        ret+=mulc(conjc(v[k2]),psi[k2]);
        if(k2<31)ma+=sqrt(float(k2+1))*mulc(conjc(psi[k2]),psi[k2+1]);
        if(dims.w==5){
            float angle=(k2+.5)*phase1.w;
            baseline+=mulc(mulc(conjc(v[k2]),float2(cos(angle),sin(angle))),psi[k2]);
        }
        if(dims.w>=7 && dims.w<=12){
            float factor=1;
            [unroll]for(int d=1;d<=8;++d){
                factor*=float(k2+d);
                if(k2+d<32){
                    float2 term=sqrt(factor)*mulc(conjc(psi[k2]),psi[k2+d]);
                    if(d==4)m4+=term;
                    if(d==6)m6+=term;
                    if(d==8)m8+=term;
                }
            }
        }
    }
    float it=1/max(total,1e-30);
    ma*=it;m4*=it;m6*=it;m8*=it;meanN*=it;even*=it;
    if(dims.w==0)return phcolor(ma,camera.w,.7);
    if(dims.w==1)return phcolor(ret*sqrt(it),camera.w,1.6);
    if(dims.w==2){
        float p=saturate(dot(ret,ret)*it),t=1-exp(-camera.w*2*p);
        return rgb(hsv(.63-.13*p,.75,.035+.965*t));
    }
    if(dims.w==3){
        float t=saturate(meanN/31),v0=1-exp(-camera.w*3*t);
        return rgb(hsv(.68-.65*t,.82,.04+.96*v0));
    }
    if(dims.w==4){
        int shell=clamp(config.z,0,31);
        return phcolor(psi[shell]*sqrt(it),camera.w,3.5);
    }
    if(dims.w==5){
        float defect=saturate(1-dot(baseline,baseline)*it);
        float t=1-exp(-camera.w*24*defect);
        return rgb(hsv(.62-.6*t,.84,.025+.975*t));
    }
    if(dims.w==7)return phcolor(m4,camera.w,.32);
    if(dims.w==8)return phcolor(m6,camera.w,.22);
    if(dims.w==9)return phcolor(mulc(m6,conjc(m4)),camera.w,.15);
    if(dims.w==10)return phcolor(m8,camera.w,.15);
    if(dims.w==11)return phcolor(mulc(mulc(m4,m8),conjc(mulc(m6,m6))),camera.w,.055);
    if(dims.w==12)return phcolor(mulc(mulc(m4,m4),conjc(m8)),camera.w,.075);
    if(dims.w==13){
        float t=saturate(even);
        return rgb(lerp(float3(.98,.39,.18),float3(.12,.78,.95),t)*min(1,.25+.75*camera.w));
    }
    return 0xff080c16u;
}
[numthreads(8,8,1)]
void main(uint3 id:SV_DispatchThreadID){
    int x=int(id.x)*dims.z,y=int(id.y)*dims.z;
    if(x>=dims.x||y>=dims.y)return;
    int sx=min(x+dims.z/2,dims.x-1),sy=min(y+dims.z/2,dims.y-1);
    uint value=config.x==0?weylPixel(sx,sy):phasePixel(sx,sy);
    for(int dy=0;dy<dims.z&&y+dy<dims.y;++dy)
        for(int dx=0;dx<dims.z&&x+dx<dims.x;++dx)
            Pixels[(y+dy)*dims.x+x+dx]=value;
}
)QFTHLSL";}
    bool fail(const std::string& text){status_=text;ready_=false;return false;}
    bool buffers(std::size_t count){
        if(count<=capacity_ && output_.p && readback_.p)return true;
        if(count>std::size_t(16384)*16384)return fail("QFT GPU image exceeds device bounds");
        outputView_.put(); output_.put(); readback_.put();capacity_=0;
        D3D11_BUFFER_DESC d{};
        d.ByteWidth=static_cast<UINT>(count*sizeof(std::uint32_t));
        d.Usage=D3D11_USAGE_DEFAULT;d.BindFlags=D3D11_BIND_UNORDERED_ACCESS;
        d.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;d.StructureByteStride=4;
        HRESULT h=device_->CreateBuffer(&d,nullptr,output_.put());
        if(FAILED(h))return fail("QFT GPU output allocation failed");
        D3D11_UNORDERED_ACCESS_VIEW_DESC u{};u.Format=DXGI_FORMAT_UNKNOWN;
        u.ViewDimension=D3D11_UAV_DIMENSION_BUFFER;u.Buffer.NumElements=static_cast<UINT>(count);
        h=device_->CreateUnorderedAccessView(output_.p,&u,outputView_.put());
        if(FAILED(h))return fail("QFT GPU output view failed");
        d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        d.MiscFlags=0;d.StructureByteStride=0;
        h=device_->CreateBuffer(&d,nullptr,readback_.put());
        if(FAILED(h))return fail("QFT GPU readback allocation failed");
        capacity_=count;return true;
    }
#endif
public:
    GpuBackend()=default;
    GpuBackend(const GpuBackend&)=delete;
    GpuBackend& operator=(const GpuBackend&)=delete;
    bool ready()const{return ready_;}
    bool unavailable()const{return unavailable_;}
    const std::string& status()const{return status_;}
    bool initialize(){
        if(attempted_)return ready_;
        attempted_=true;
#ifdef _WIN32
        D3D_FEATURE_LEVEL want=D3D_FEATURE_LEVEL_11_0, actual{};
        HRESULT h=D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&want,1,
            D3D11_SDK_VERSION,device_.put(),&actual,context_.put());
        if(FAILED(h)){unavailable_=true;return fail("D3D11 hardware unavailable; CPU double active");}
        std::string error;shadercache::Result cache{};
        h=shadercache::create(device_.p,source(),"QFT_structure_v0_1_0","main",
            D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_ENABLE_STRICTNESS,shader_.put(),error,&cache);
        if(FAILED(h))return fail("QFT shader compilation failed: "+error);
        D3D11_BUFFER_DESC d{};d.ByteWidth=sizeof(Params);d.Usage=D3D11_USAGE_DEFAULT;
        d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        if(FAILED(device_->CreateBuffer(&d,nullptr,parameters_.put())))return fail("QFT constant buffer failed");
        d={};d.ByteWidth=Levels*Levels*2*sizeof(float);d.Usage=D3D11_USAGE_DEFAULT;
        d.BindFlags=D3D11_BIND_SHADER_RESOURCE;d.MiscFlags=D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        d.StructureByteStride=2*sizeof(float);
        if(FAILED(device_->CreateBuffer(&d,nullptr,matrix_.put())))return fail("QFT operator buffer failed");
        D3D11_SHADER_RESOURCE_VIEW_DESC s{};s.Format=DXGI_FORMAT_UNKNOWN;
        s.ViewDimension=D3D11_SRV_DIMENSION_BUFFER;s.Buffer.NumElements=Levels*Levels;
        if(FAILED(device_->CreateShaderResourceView(matrix_.p,&s,matrixView_.put())))return fail("QFT operator view failed");
        ready_=true;status_=cache.cacheHit?"D3D11 compute / shader cache hit":"D3D11 compute / compiled";
        return true;
#else
        unavailable_=true;status_="D3D11 unavailable on this platform";return false;
#endif
    }
    bool render(const RenderRequest& r,std::vector<std::uint32_t>& pixels){
        if(!initialize())return false;
#ifdef _WIN32
        if(r.width<2||r.height<1||r.width>16384||r.height>16384)return fail("QFT GPU dimensions invalid");
        if((r.settings.view.model==Model::Weyl && r.settings.view.observable==6) ||
           (r.settings.view.model==Model::Phase &&
            (r.settings.view.observable>=4||!neutralKickShaping(r.settings.phase)||
             !neutralOperatorChannels(r.settings.phase)||!neutralDomainShaping(r.settings.phase))))return false;
        const std::size_t count=std::size_t(r.width)*r.height;
        if(!buffers(count))return false;
        Params p{};
        p.dims[0]=r.width;p.dims[1]=r.height;p.dims[2]=std::clamp(r.stride,1,32);p.dims[3]=r.settings.view.observable;
        p.camera[0]=float(r.settings.view.camera.cx);p.camera[1]=float(r.settings.view.camera.cy);
        p.camera[2]=float(r.settings.view.camera.scale);p.camera[3]=float(r.settings.view.gain);
        p.phase0[0]=float(r.settings.phase.epsilon);p.phase0[1]=float(r.settings.phase.q);
        p.phase0[2]=float(r.settings.phase.rho);p.phase0[3]=float(r.settings.phase.dt);
        p.phase1[0]=float(r.settings.phase.anchor.real());p.phase1[1]=float(r.settings.phase.anchor.imag());
        p.phase1[2]=float(r.settings.phase.escapeRadius);
        // H0 reference fidelity is unchanged by a common global phase. Reduce
        // its time modulo 2*pi before FP32 upload to retain phase accuracy.
        p.phase1[3]=float(std::remainder(r.snapshot.weylTime,2*Pi));
        p.config[0]=int(r.settings.view.model);p.config[1]=r.settings.phase.iterations;
        p.config[2]=r.settings.view.selectedShell;p.config[3]=r.settings.phase.matchedStep?1:0;
        p.extra[0]=r.settings.phase.continuousMemory?1.f:0.f;p.extra[1]=float(r.settings.phase.memoryTime);
        if(r.settings.view.model==Model::Phase&&r.settings.phase.timeEnabled){
            const auto plan=phaseTimePlan(r.settings.phase);
            p.timePlan[0]=plan.fullSteps;p.timePlan[1]=plan.remainder>0?1:0;
            p.timePlan[2]=1;p.timePlan[3]=plan.stepCount();
            p.timeKick[0]=float(plan.fullEta);p.timeKick[1]=float(plan.partialEta);
            p.timeKick[2]=float(plan.fullRho);p.timeKick[3]=float(plan.partialRho);
            p.timeInfo[0]=float(r.settings.phase.time);p.timeInfo[1]=float(r.settings.phase.dt);
            p.timeInfo[2]=plan.fullSteps>0?float(r.settings.phase.dt/r.settings.phase.time):0.f;
        }
        std::array<float,Levels*Levels*2> matrixData{};
        for(std::size_t i=0;i<r.snapshot.propagator.size();++i){
            matrixData[2*i]=float(r.snapshot.propagator[i].real());
            matrixData[2*i+1]=float(r.snapshot.propagator[i].imag());
        }
        context_->UpdateSubresource(parameters_.p,0,nullptr,&p,0,0);
        context_->UpdateSubresource(matrix_.p,0,nullptr,matrixData.data(),0,0);
        ID3D11Buffer* cb=parameters_.p;ID3D11ShaderResourceView* srv=matrixView_.p;
        ID3D11UnorderedAccessView* uav=outputView_.p;
        context_->CSSetShader(shader_.p,nullptr,0);context_->CSSetConstantBuffers(0,1,&cb);
        context_->CSSetShaderResources(0,1,&srv);context_->CSSetUnorderedAccessViews(0,1,&uav,nullptr);
        const int cw=(r.width+p.dims[2]-1)/p.dims[2],ch=(r.height+p.dims[2]-1)/p.dims[2];
        context_->Dispatch((cw+7)/8,(ch+7)/8,1);
        srv=nullptr;uav=nullptr;
        context_->CSSetShaderResources(0,1,&srv);context_->CSSetUnorderedAccessViews(0,1,&uav,nullptr);
        context_->CopyResource(readback_.p,output_.p);
        D3D11_MAPPED_SUBRESOURCE map{};
        HRESULT h=context_->Map(readback_.p,0,D3D11_MAP_READ,0,&map);
        if(FAILED(h))return fail("QFT GPU readback failed");
        pixels.resize(count);std::memcpy(pixels.data(),map.pData,count*sizeof(std::uint32_t));
        context_->Unmap(readback_.p,0);
        if(FAILED(device_->GetDeviceRemovedReason()))return fail("QFT D3D11 device removed");
        return true;
#else
        (void)r;(void)pixels;return false;
#endif
    }
};
}
