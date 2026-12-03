#pragma once
// SM5 experimental FP32 portraits for NSE-B candidates 247..256.
// The host must perform policy/precision gating and retain CPU fallback.
// Source is specialized once per candidate and has the same cbuffer layout
// as amp::Uniforms. refA.x contains the scene bailout.
#include <string>
#include <stdexcept>

namespace nse_b_gpu_shader {
inline std::string source(int candidate) {
    if(candidate<0 || candidate>=10)throw std::out_of_range("NSE-B GPU candidate");
    return std::string("#define B_KIND ")+std::to_string(candidate)+"\n"+R"HLSL(
cbuffer Settings : register(b0) {
 uint4 sizeRow; uint4 mode; float4 view; float4 param; float4 option;
 float4 refA; float4 refB; uint4 flags; uint4 garden; uint4 record;
};
RWTexture2D<uint> pixels : register(u0);
static const float PI=3.14159265358979323846;
float2 mulc(float2 a,float2 b){return float2(a.x*b.x-a.y*b.y,a.x*b.y+a.y*b.x);}
float2 divc(float2 a,float2 b){float d=dot(b,b);return float2(dot(a,b),a.y*b.x-a.x*b.y)/d;}
float2 sqrtc(float2 z){float r=length(z);return float2(sqrt(max(0.,(r+z.x)*.5)),(z.y<0.?-1.:1.)*sqrt(max(0.,(r-z.x)*.5)));}
float phase(float2 z){return dot(z,z)==0.?0.:atan2(z.y,z.x);}
bool finite2(float2 z){return all(isfinite(z));}
bool rational(float2 z,float a,out float2 r){
 float2 d1=float2(1.,0.)-a*z,d2=z-float2(a,0.);
 if(length(d1)<1.e-12 || length(d2)<1.e-12){r=0.;return false;}
 r=.5*(divc(a*z,d1)+divc(float2(a,0.),d2));return finite2(r);
}
bool derivatives(float2 z,float a,out float2 r,out float2 dr,out float2 ddr){
 float2 d1=float2(1.,0.)-a*z,d2=z-float2(a,0.);
 if(length(d1)<1.e-12 || length(d2)<1.e-12){r=dr=ddr=0.;return false;}
 r=.5*(divc(a*z,d1)+divc(float2(a,0.),d2));
 dr=.5*a*(divc(float2(1.,0.),mulc(d1,d1))-divc(float2(1.,0.),mulc(d2,d2)));
 ddr=a*(divc(float2(a,0.),mulc(mulc(d1,d1),d1))+divc(float2(1.,0.),mulc(mulc(d2,d2),d2)));
 return finite2(r)&&finite2(dr)&&finite2(ddr);
}
int root_basin(float2 z,float2 c,float a){
 float2 A=a*(float2(.5,0.)+c), B=float2(-a*a,0.)-c*(1.+a*a);
 if(length(A)<1.e-14)return 0;
 float2 h=divc(-B,2.*A),d=sqrtc(mulc(h,h)-float2(1.,0.));
 return length(z-(h+d))<=length(z-(h-d))?0:1;
}
struct Result {float2 z; int n; int basin; bool escaped; bool converged; bool pole; bool cutoff;};
Result evaluate(float2 pixel){
 Result o;o.z=0.;o.n=0;o.basin=-1;o.escaped=false;o.converged=false;o.pole=false;o.cutoff=false;
 bool julia=(mode.x==1);float2 c=julia?param.xy:pixel;
 float2 z=julia?pixel:(B_KIND>=8?float2(.6,.2):float2(0.,0.));
 float a=exp(-clamp(param.w,.25,2.5)), strength=param.z;
 float cap=clamp(refA.x,2.,1000.);int count=clamp((int)mode.w,1,4096);
 o.z=z;
 [loop]for(int n=0;n<count;++n){
  o.n=n;
  if(!finite2(z)){o.cutoff=true;break;}
  if(length(z)>cap){o.escaped=true;break;}
  float2 r=0.,r2=0.,next=0.;
  if(strength==0.){
   if(B_KIND>=8){o.n=count;break;}
   float2 z2=mulc(z,z);next=(B_KIND==1?mulc(z2,z):z2)+c;
  }else if(B_KIND>=8){
   float2 dr,ddr;
   if(!derivatives(z,a,r,dr,ddr)){o.pole=true;break;}
   float2 f=r-c;
   if(length(f)<1.e-9*(1.+length(c))){o.converged=true;o.basin=root_basin(z,c,a);break;}
   float2 den=B_KIND==8?dr:2.*mulc(dr,dr)-mulc(f,ddr);
   if(!finite2(den)){o.cutoff=true;break;}
   if(length(den)<1.e-12){o.pole=true;break;}
   next=B_KIND==8?z-strength*divc(f,den):z-strength*divc(2.*mulc(f,dr),den);
  }else{
   float2 argument=B_KIND==2?mulc(z,z):(B_KIND==7?-z:z);
   if(!finite2(argument)){o.cutoff=true;break;}
   if(!rational(argument,a,r)){o.pole=true;break;}
   if((B_KIND==3||B_KIND==4)&&!rational(z,a*a,r2)){o.pole=true;break;}
   if(B_KIND==3)r-=r2;else if(B_KIND==4)r+=r2;else if(B_KIND==5)r=mulc(r,r);else if(B_KIND==6)r=mulc(z,r);
   float2 z2=mulc(z,z);next=(B_KIND==1?mulc(z2,z):z2)+c+strength*r;
  }
  if(!finite2(next)){o.cutoff=true;o.n=n+1;break;}
  z=next;o.n=n+1;
 }
 o.z=z;return o;
}
float3 colour(Result o){
 if(o.pole)return float3(1.,0.,1.);
 float3 b;
 if(o.cutoff){float t=.061*o.n+.07*phase(o.z);b=floor(255.*saturate(.5+.46*cos(2.*PI*t+float3(0.,2.1,4.2)))+.5)/255.;return b;}
 if(!o.converged&&!o.escaped)b=float3(6.,19.,33.)/255.;
 else{
  float angle=finite2(o.z)?phase(o.z):0.,mag=finite2(o.z)?length(o.z):0.;
  float t=o.converged?(.173*o.basin+.009*o.n+.05*angle):(.023*o.n+.16*angle/(2.*PI)+.012*log(1.+mag));
  if(mode.z==1)t+=.19; if(mode.z==2)t=-t;
  float light=o.converged?(.69+.25*exp(-o.n/25.)):(.42+.52*(1.-exp(-o.n/30.)));
  b=floor(255.*saturate(light*(.54+.46*cos(2.*PI*t+float3(.1,2.1,4.2))))+.5)/255.;
 }
 if(option.z==0. && option.w==1.)return b;
 float hi=max(b.r,max(b.g,b.b)),lo=min(b.r,min(b.g,b.b)),delta=hi-lo;
 float v=pow(saturate(hi),1./clamp(option.w,.2,3.));
 if(delta<=1.e-15||hi<=1.e-15)return v.xxx;
 float sat=delta/hi,h;
 if(hi==b.r)h=(b.g-b.b)/delta;else if(hi==b.g)h=2.+(b.b-b.r)/delta;else h=4.+(b.r-b.g)/delta;
 h=frac(h/6.+option.z);float cc=v*sat,hh=6.*h,x=cc*(1.-abs(fmod(hh,2.)-1.)),m=v-cc;
 if(hh<1.)return float3(cc+m,x+m,m);if(hh<2.)return float3(x+m,cc+m,m);
 if(hh<3.)return float3(m,cc+m,x+m);if(hh<4.)return float3(m,x+m,cc+m);
 if(hh<5.)return float3(x+m,m,cc+m);return float3(cc+m,m,x+m);
}
[numthreads(16,8,1)]
void main(uint3 id:SV_DispatchThreadID){
 uint x=id.x,y=id.y+sizeRow.z;if(x>=sizeRow.x||y>=sizeRow.y||id.y>=sizeRow.w)return;
 float3 rgb=0.;uint samples=max(flags.z,1u);
 [loop]for(uint sy=0;sy<samples;++sy)[loop]for(uint sx=0;sx<samples;++sx){
  float2 uv=(float2(x,y)+(float2(sx,sy)+.5)/samples)/float2(sizeRow.xy);
  float2 p=view.xy+(uv-float2(.5,.5))*float2(view.z,-view.z*view.w);
  rgb+=colour(evaluate(p));
 }
 rgb/=float(samples*samples);
 uint3 b=(uint3)clamp(pow(max(rgb,0.),.88)*255.+.5,0.,255.);
 pixels[uint2(x,y)]=b.b|(b.g<<8)|(b.r<<16);
}
)HLSL";
}
} // namespace nse_b_gpu_shader
