#pragma once
// Portable, standalone mathematical reference for ten finite QFT geometry
// observables, catalogue slots 477..486. Not integrated into the renderer.
// Compile C++17 (no Lean, no GR/QM physical identification).
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <limits>
#include <vector>

namespace qgten {
using C=std::complex<double>;
constexpr double pi=3.141592653589793238462643383279502884;
constexpr double minLink=1e-12;
struct Vec { double x=0,y=0,z=0; };
inline Vec operator+(Vec a,Vec b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline Vec operator-(Vec a,Vec b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline Vec operator*(double k,Vec v){return {k*v.x,k*v.y,k*v.z};}
inline double dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline double norm2(Vec v){return dot(v,v);}
inline bool finite(double x){return std::isfinite(x);}
inline bool finite(C x){return finite(x.real())&&finite(x.imag());}
inline bool finite(Vec v){return finite(v.x)&&finite(v.y)&&finite(v.z);}
struct Qubit { C a{},b{}; bool valid=false; };
struct Datum { C value{}; bool valid=false; };
struct RealDatum { double value=0; bool valid=false; };
struct VectorDatum { Vec value{}; bool valid=false; };
inline Qubit qubit(C p,C s) {
    Qubit q;
    if(!finite(p)||!finite(s))return q;
    const double ap=std::abs(p),as=std::abs(s),scale=std::max(ap,as);
    if(!(scale>0)||!finite(scale))return q;
    p/=scale;s/=scale;
    const double d=std::sqrt(std::norm(p)+std::norm(s));
    if(!(d>0)||!finite(d))return q;
    q.a=p/d;q.b=s/d;q.valid=finite(q.a)&&finite(q.b);return q;
}
inline C overlap(Qubit u,Qubit v) {return std::conj(u.a)*v.a+std::conj(u.b)*v.b;}
inline Vec bloch(Qubit q) {return {2*std::real(std::conj(q.a)*q.b),2*std::imag(std::conj(q.a)*q.b),std::norm(q.a)-std::norm(q.b)};}
inline C spin2(Qubit q) {return 2.*std::conj(q.a)*q.b;}
inline RealDatum fidelity(Qubit u,Qubit v) {
    if(!u.valid||!v.valid)return {};
    const double x=std::norm(overlap(u,v));
    return {std::clamp(x,0.0,1.0),finite(x)};
}
inline Datum unit(C z) { const double n=std::abs(z);if(!finite(n)||!(n>minLink))return {};return {z/n,true}; }
inline Datum berry(const std::array<Qubit,4>& q) {
    C acc{1,0};
    for(int i=0;i<4;++i) {
        if(!q[i].valid||!q[(i+1)%4].valid)return {};
        const Datum link=unit(overlap(q[i],q[(i+1)%4]));
        if(!link.valid)return {};
        acc*=link.value;
    }
    return unit(acc);
}
struct Fisher { double gxx=0,gxy=0,gyy=0,det=0,flux=0; bool valid=false; };
inline Fisher fisher(Vec n,Vec dx,Vec dy) {
    Fisher f;
    if(!finite(n)||!finite(dx)||!finite(dy)||!(norm2(n)>0))return f;
    // Tangentialize finite differences. For exact derivatives this is the
    // identity; for centered numerical differences it enforces the exact
    // CP1 signed/unsigned area relationship at every sample.
    const Vec normal=(1/std::sqrt(norm2(n)))*n;
    const Vec tx=dx-dot(normal,dx)*normal;
    const Vec ty=dy-dot(normal,dy)*normal;
    const double a=dot(tx,tx)/4,b=dot(tx,ty)/4,c=dot(ty,ty)/4;
    f.gxx=a;f.gxy=b;f.gyy=c;
    f.det=std::max(0.0,a*c-b*b);
    f.flux=dot(normal,cross(tx,ty))/2;
    f.valid=finite(f.det)&&finite(f.flux);
    return f;
}
struct Spin2 { double z=0,mag=0,minSingular=0,maxSingular=0;C c{};bool valid=false; };
inline Spin2 caustic(C p,C s) {
    Spin2 r;
    if(!finite(p)||!finite(s))return r;
    const double ap=std::abs(p),as=std::abs(s),sc=std::max(ap,as);
    if(!(sc>0)||!finite(sc))return r;
    const C pn=p/sc,sn=s/sc;
    const double denom=std::norm(pn)+std::norm(sn);
    r.z=(std::norm(pn)-std::norm(sn))/denom;
    r.c=2.*std::conj(pn)*sn/denom;
    r.mag=std::abs(r.c);
    r.maxSingular=ap+as;
    r.minSingular=std::abs(ap-as);
    r.valid=finite(r.z)&&finite(r.c)&&finite(r.maxSingular)&&finite(r.minSingular);
    return r;
}
struct Winding { int value=0;bool valid=false; };
inline Winding polygonWinding(const std::vector<C>& loop) {
    if(loop.size()<3)return {};
    double sum=0;
    for(std::size_t i=0;i<loop.size();++i){
        const Datum au=unit(loop[i]),bu=unit(loop[(i+1)%loop.size()]);
        if(!au.valid||!bu.valid)return {};
        const C w=std::conj(au.value)*bu.value;
        // Straight polygon chord may not pass through 0. Opposite endpoints invalid.
        if(std::abs(w.imag())<1e-12&&w.real()<0)return {};
        sum+=std::atan2(w.imag(),w.real());
    }
    const double turns=sum/(2*pi);
    if(!finite(turns)||std::abs(turns-std::round(turns))>1e-8||std::abs(turns)>1.e6)return {};
    return {int(std::llround(turns)),true};
}
inline Datum monodromy(const std::vector<Qubit>& path){
    if(path.size()<3)return {};
    C w{1,0};
    for(std::size_t i=0;i<path.size();++i){
        if(!path[i].valid||!path[(i+1)%path.size()].valid)return {};
        auto li=unit(overlap(path[i],path[(i+1)%path.size()]));
        if(!li.valid)return {};
        w*=li.value;
    }
    return unit(w);
}
// O(1) memory incremental monodromy; invalid links restart a segment.
struct MonodromyStream {
    Qubit first{},last{};
    C chain{1,0};
    int length=0;
    void reset(){first={};last={};chain={1,0};length=0;}
    void push(Qubit s) {
        if(!s.valid){reset();return;}
        if(length==0){first=s;last=s;length=1;return;}
        const auto edge=unit(overlap(last,s));
        if(!edge.valid){reset();first=s;last=s;length=1;return;}
        chain*=edge.value;
        last=s;++length;
    }
    Datum value() const {
        if(length<3)return {};
        const auto closure=unit(overlap(last,first));
        if(!closure.valid)return {};
        return unit(chain*closure.value);
    }
};
inline Datum bargmann(Qubit a,Qubit b,Qubit c) {
    if(!a.valid||!b.valid||!c.valid)return {};
    C w=overlap(a,b)*overlap(b,c)*overlap(c,a);
    return {w,finite(w)};
}
struct Memory {double orientedArea=0, normalized=0;bool valid=false;};
inline Memory memoryTorsion(C z0,C z1,C m0,C m1) {
    Memory r;
    if(!finite(z0)||!finite(z1)||!finite(m0)||!finite(m1))return r;
    const C dr=z1-z0,dm=m1-m0;
    const double a=std::imag(std::conj(dr)*dm),d=1+std::norm(dr)+std::norm(dm);
    if(!(d>0)||!finite(a)||!finite(d))return r;
    r.orientedArea=a;r.normalized=2*a/d;r.valid=finite(r.normalized);return r;
}
struct Commutator {Vec generator{};double normF2=0,fs2=0;bool valid=false;};
inline Commutator commutator(Qubit previous,Qubit current) {
    Commutator k;
    if(!previous.valid||!current.valid)return k;
    const Vec a=bloch(previous),b=bloch(current);
    k.generator=cross(b,a);
    k.normF2=8*norm2(k.generator);
    k.fs2=1-fidelity(previous,current).value;
    k.valid=finite(k.normF2)&&finite(k.fs2)&&finite(k.generator);
    return k;
}
inline RealDatum chirality(Qubit a,Qubit b,Qubit c) {
    if(!a.valid||!b.valid||!c.valid)return {};
    return {dot(bloch(a),cross(bloch(b),bloch(c))),true};
}
struct Clock {double defect=0;bool valid=false;};
inline Clock clockUnits(C a,C b,C c) {
    Clock r;
    const Datum u=unit(a),v=unit(b),w=unit(c);
    if(!u.valid||!v.valid||!w.valid)return r;
    const C sum=u.value+v.value+w.value;
    r.defect=std::clamp(9-std::norm(sum),0.0,9.0);
    r.valid=finite(r.defect);return r;
}
inline Clock clockFromFrame(C spin,C dr,C dm) {
    auto a=unit(spin),b=unit(dr),c=unit(dm);
    if(!a.valid||!b.valid||!c.valid)return {};
    return clockUnits(a.value,b.value*b.value,c.value*c.value);
}
struct Oscillator {C h{},v{};bool valid=false;};
inline double sinc(double x){
    if(std::abs(x)<1e-4){const double x2=x*x;return 1-x2/6+x2*x2/120-x2*x2*x2/5040;}
    return std::sin(x)/x;
}
inline Oscillator oscillatorStep(Oscillator o,double omega,double coupling,C forcing,double dt) {
    if(!o.valid||!finite(omega)||omega<0||!finite(coupling)||!finite(forcing)||!finite(dt)||dt<0)return {};
    const double angle=omega*dt;
    if(!finite(angle))return {};
    const double co=std::cos(angle),si=dt*sinc(angle);
    const double forceH=dt*dt*sinc(angle/2)*sinc(angle/2)/2;
    // (1-cos(angle))/omega^2 = dt^2*sinc(angle/2)^2/2.
    Oscillator n;
    n.h=co*o.h+si*o.v+(coupling*forceH)*forcing;
    n.v=-(omega*omega*si)*o.h+co*o.v+(coupling*si)*forcing;
    n.valid=finite(n.h)&&finite(n.v);
    return n;
}
struct Excision { C estimate{}, residual{}, thirdSignal{};bool valid=false;};
inline Excision excise(C f0,C fH,C fXiH,C fXi2H,double xi,double h) {
    Excision x;
    if(!finite(f0)||!finite(fH)||!finite(fXiH)||!finite(fXi2H)||!(xi>0&&xi<1)||!(h>0)||!finite(xi)||!finite(h))return x;
    const double c0=xi*xi*xi/((1-xi)*(1-xi*xi));
    const double c1=-xi/((1-xi)*(1-xi));
    const double c2=1/((1-xi)*(1-xi*xi));
    x.estimate=c0*fH+c1*fXiH+c2*fXi2H;
    x.residual=x.estimate-f0;
    x.thirdSignal=x.residual/(h*h*h);
    x.valid=finite(x.estimate)&&finite(x.residual)&&finite(x.thirdSignal);
    return x;
}
} // namespace qgten
