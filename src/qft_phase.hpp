#pragma once
#include "qft_types.hpp"
#include "system_resources.hpp"
#include "render_workers.hpp"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <thread>

namespace qft {

inline bool phaseFinite(C z) { return std::isfinite(z.real()) && std::isfinite(z.imag()); }
inline double phaseQ(double q) { return std::clamp(q, .005, .995); }

struct KickResult { C value; double denominator; bool valid; };

inline bool neutralKickShaping(const PhaseSettings& s) {
    return s.drivePhase==0&&s.linearGain==1&&s.quadraticGain==1&&s.poleGain==1&&
        s.stepRelaxation==1&&s.incrementPhase==0;
}
inline bool validKickShaping(const PhaseSettings& s) {
    return std::isfinite(s.drivePhase)&&s.drivePhase>=-Pi&&s.drivePhase<=Pi&&
        std::isfinite(s.linearGain)&&s.linearGain>=0&&s.linearGain<=2&&
        std::isfinite(s.quadraticGain)&&s.quadraticGain>=0&&s.quadraticGain<=2&&
        std::isfinite(s.poleGain)&&s.poleGain>=0&&s.poleGain<=2&&
        std::isfinite(s.stepRelaxation)&&s.stepRelaxation>=0&&s.stepRelaxation<=2&&
        std::isfinite(s.incrementPhase)&&s.incrementPhase>=-Pi&&s.incrementPhase<=Pi;
}
inline bool neutralOperatorChannels(const PhaseSettings& s) {
    return s.sourceGain==0&&s.cubicGain==0&&s.conjugateGain==0;
}
inline bool validOperatorChannels(const PhaseSettings& s) {
    return std::isfinite(s.sourceGain)&&s.sourceGain>=0&&s.sourceGain<=1&&
        std::isfinite(s.sourcePhase)&&s.sourcePhase>=-Pi&&s.sourcePhase<=Pi&&
        std::isfinite(s.cubicGain)&&s.cubicGain>=0&&s.cubicGain<=.5&&
        std::isfinite(s.cubicPhase)&&s.cubicPhase>=-Pi&&s.cubicPhase<=Pi&&
        std::isfinite(s.conjugateGain)&&s.conjugateGain>=0&&s.conjugateGain<=1&&
        std::isfinite(s.conjugatePhase)&&s.conjugatePhase>=-Pi&&s.conjugatePhase<=Pi;
}
inline C phaseUnit(double angle) { return {std::cos(angle),std::sin(angle)}; }

inline bool neutralDomainShaping(const PhaseSettings& s) {
    return s.domainRotation==0&&s.domainScale==1&&s.domainAspect==1&&s.domainShear==0&&
        s.radialPower==1&&s.angularTwist==0;
}
inline bool validDomainShaping(const PhaseSettings& s) {
    return std::isfinite(s.domainRotation)&&s.domainRotation>=-Pi&&s.domainRotation<=Pi&&
        std::isfinite(s.domainScale)&&s.domainScale>=.25&&s.domainScale<=4&&
        std::isfinite(s.domainAspect)&&s.domainAspect>=.25&&s.domainAspect<=4&&
        std::isfinite(s.domainShear)&&s.domainShear>=-2&&s.domainShear<=2&&
        std::isfinite(s.radialPower)&&s.radialPower>=.25&&s.radialPower<=3&&
        std::isfinite(s.angularTwist)&&s.angularTwist>=-8&&s.angularTwist<=8;
}
// A neutral early return preserves every historical seed bit. Non-neutral
// controls reshape only the initial label around the existing anchor; the
// finite kick, memory law, and time grid remain unchanged.
inline C phaseDomainSeed(C seed,const PhaseSettings& s) {
    const double inf=std::numeric_limits<double>::infinity();
    if(!phaseFinite(seed)||!validDomainShaping(s))return {inf,inf};
    if(neutralDomainShaping(s))return seed;
    const C relative=seed-s.anchor;
    const double x=s.domainAspect*relative.real()+s.domainShear*relative.imag();
    const double y=relative.imag()/s.domainAspect;
    C mapped=s.domainScale*phaseUnit(s.domainRotation)*C(x,y);
    const double radius=std::abs(mapped);
    if(radius>0){
        const double warped=std::pow(radius,s.radialPower);
        const C twist=phaseUnit(s.angularTwist*std::log1p(radius));
        mapped=(mapped/radius)*warped*twist;
    }
    const C value=s.anchor+mapped;
    return phaseFinite(value)?value:C(inf,inf);
}

// Exact low-shell quotient of (I + eta (g S+ - conjugate(g) S-)) E_q(z),
// followed by an optional complex relaxation of the quotient increment.
// Neutral shaping is exactly the original v0.8.2 kick.
inline KickResult kick(C z, C g, double eta, const PhaseSettings& s) {
    const double inf=std::numeric_limits<double>::infinity();
    if (!phaseFinite(z) || !phaseFinite(g) || !std::isfinite(eta) ||
        !std::isfinite(s.q) || !validKickShaping(s) || !validOperatorChannels(s))
        return {{inf,inf},std::numeric_limits<double>::quiet_NaN(),false};
    const double q=phaseQ(s.q);
    const double r=std::sqrt(1-q), b=std::sqrt(q)/std::sqrt(1-q*q);
    // Preserve the historical arithmetic graph exactly at the neutral point.
    // In particular, do not rewrite quotient as z+(quotient-z): that can alter
    // low bits after cancellation and would invalidate existing cached images.
    if(neutralKickShaping(s)&&neutralOperatorChannels(s)) {
        const C den=C(1,0)-(eta/r)*std::conj(g)*z;
        const double d=std::abs(den);
        if (!std::isfinite(d) || std::norm(den)<1e-18)
            return {{inf,inf},d,false};
        const C num=z+eta*r*g-eta*b*std::conj(g)*z*z;
        const C value=num/den;
        return {value,d,phaseFinite(value)};
    }
    const C drive=phaseUnit(s.drivePhase)*g;
    const C conjugateDrive=std::conj(drive);
    const C den=C(1,0)-(eta*s.poleGain/r)*conjugateDrive*z;
    const double d=std::abs(den);
    if (!std::isfinite(d) || std::norm(den)<1e-18)
        return {{inf,inf},d,false};
    const C source=s.sourceGain*phaseUnit(s.sourcePhase);
    const C cubic=s.cubicGain*phaseUnit(s.cubicPhase);
    const C conjugateChannel=s.conjugateGain*phaseUnit(s.conjugatePhase);
    const C operatorChannels=source+cubic*z*z*z+conjugateChannel*std::conj(z);
    const C num=z+eta*s.linearGain*r*drive-
        eta*s.quadraticGain*b*conjugateDrive*z*z+eta*operatorChannels;
    const C quotient=num/den;
    const C multiplier=s.stepRelaxation*phaseUnit(s.incrementPhase);
    const C value=z+multiplier*(quotient-z);
    return {value,d,phaseFinite(value)};
}

// Legacy neutral-kick overload retained for mathematical fixtures and callers
// that intentionally test the historical quotient in isolation.
inline KickResult kick(C z, C g, double eta, double q) {
    PhaseSettings s;s.q=q;return kick(z,g,eta,s);
}

inline double phaseRho(const PhaseSettings& s) {
    if (s.continuousMemory) {
        if (!(s.memoryTime>0) || !std::isfinite(s.memoryTime) || !(s.dt>=0)) return 0;
        return std::exp(-s.dt/s.memoryTime);
    }
    return std::clamp(s.rho,0.0,.9995);
}

// The host determines the integer grid before any float32 conversion. Exact
// represented multiples k*dt have zero remainder; adjacent doubles retain their
// side of that boundary. No absolute epsilon erases small positive times.
struct PhaseTimePlan {
    int fullSteps=0;
    double remainder=0,fullEta=0,partialEta=0,fullRho=1,partialRho=1;
    int stepCount() const {return fullSteps+(remainder>0?1:0);}
};
inline double phaseGridTime(int step,double dt) {
    // This is the represented binary64 grid coordinate. The stored product
    // must not be contracted into the subsequent t-step*dt subtraction.
    volatile double rounded=double(step)*dt;
    return rounded;
}
inline PhaseTimePlan phaseTimePlan(const PhaseSettings& s) {
    const double legacyHorizon=phaseGridTime(s.iterations,s.dt);
    const double horizon=s.timeHorizonOverride>0?s.timeHorizonOverride:legacyHorizon;
    if(s.iterations<1||s.iterations>4096||!(s.dt>0)||!std::isfinite(s.dt)||
       !std::isfinite(s.time)||s.time<0||!std::isfinite(horizon)||s.time>horizon||
       !std::isfinite(s.timeHorizonOverride)||s.timeHorizonOverride<0)
        throw std::invalid_argument("QFT field time lies outside its finite time horizon");
    // The UI may evolve for 120 seconds while N continues to specify only the
    // historical *static* kick count. The represented grid law is unchanged.
    // The native parameter domain dt >= 1e-6 keeps the integral count in int.
    const double capacity=std::ceil(horizon/s.dt);
    if(!(capacity>0)||!std::isfinite(capacity)||capacity>double(std::numeric_limits<int>::max()-1))
        throw std::invalid_argument("QFT time interval exceeds the finite step capacity");
    const int maxSteps=s.timeHorizonOverride>0?int(capacity):s.iterations;
    PhaseTimePlan p;
    p.fullSteps=std::min(maxSteps,int(std::floor(s.time/s.dt)));
    while(p.fullSteps>0&&s.time<phaseGridTime(p.fullSteps,s.dt))--p.fullSteps;
    while(p.fullSteps<maxSteps&&s.time>=phaseGridTime(p.fullSteps+1,s.dt))++p.fullSteps;
    if(p.fullSteps<maxSteps)p.remainder=std::max(0.0,s.time-phaseGridTime(p.fullSteps,s.dt));
    p.fullEta=s.epsilon*s.dt;p.partialEta=s.epsilon*p.remainder;
    p.fullRho=phaseRho(s);
    if(p.remainder>0){
        const double nominal=std::clamp(s.rho,0.0,.9995);
        p.partialRho=s.continuousMemory?std::exp(-p.remainder/s.memoryTime):
            nominal==0?0:std::pow(nominal,p.remainder/s.dt);
    }
    return p;
}

inline C phaseMemory(C previous,C relative,double rho) {
    // Static, timed and finite-difference paths use one binary64 rounding
    // contract. Separate stores prevent context-dependent FMA contraction of
    // either weighted product into the addition (without global FP flags).
    const double complement=1-rho;
    volatile double oldReal=rho*previous.real(),newReal=complement*relative.real();
    volatile double oldImag=rho*previous.imag(),newImag=complement*relative.imag();
    return {oldReal+newReal,oldImag+newImag};
}

inline C phaseStep(C z, C& m, int mode, double eta, const PhaseSettings& s) {
    const C relative=z-s.anchor;
    if (mode==1) {
        const double rho=phaseRho(s);
        m=phaseMemory(m,relative,rho);
    } else m=relative;
    return kick(z,m,eta,s).value;
}

struct PhaseSample {
    C z{},m{};
    double minDenominator=std::numeric_limits<double>::infinity();
    int escaped=-1; // -1: no escape; otherwise one-based exit step.
    // Uncomputed/invalid = NaN. Static normalization is /N; time mode is /t.
    double logSensitivity=std::numeric_limits<double>::quiet_NaN();
};

namespace phase_detail {
using RealVector=std::array<double,4>;
using RealMatrix=std::array<double,16>;
inline RealVector coordinates(C z,C m) { return {z.real(),z.imag(),m.real(),m.imag()}; }
inline bool next(const RealVector& x,int mode,double eta,const PhaseSettings& s,RealVector& y) {
    C m{x[2],x[3]};
    const C z=phaseStep(C(x[0],x[1]),m,mode,eta,s);
    y=coordinates(z,m);
    return phaseFinite(z)&&phaseFinite(m);
}
inline bool jacobian(C z,C m,int mode,double eta,const PhaseSettings& s,RealMatrix& j) {
    const int dim=mode==1?4:2;
    const RealVector x=coordinates(z,m);
    for (int col=0;col<dim;++col) {
        RealVector xp=x,xm=x,yp{},ym{};
        const double h=1e-6*std::max(1.0,std::abs(x[col]));
        xp[col]+=h; xm[col]-=h;
        if (!next(xp,mode,eta,s,yp)||!next(xm,mode,eta,s,ym)) return false;
        for (int row=0;row<dim;++row) {
            const double v=(yp[row]-ym[row])/(2*h);
            if (!std::isfinite(v)) return false;
            j[row*4+col]=v;
        }
    }
    return true;
}
inline bool nextTimed(const RealVector& x,int mode,double eta,double rho,const PhaseSettings& s,RealVector& y) {
    const C z{x[0],x[1]},oldMemory{x[2],x[3]};
    const C m=mode==1?phaseMemory(oldMemory,z-s.anchor,rho):z-s.anchor;
    const C nextZ=kick(z,m,eta,s).value;
    y=coordinates(nextZ,m);return phaseFinite(nextZ)&&phaseFinite(m);
}
inline bool jacobianTimed(C z,C m,int mode,double eta,double rho,const PhaseSettings& s,RealMatrix& j) {
    const int dim=mode==1?4:2;const RealVector x=coordinates(z,m);
    for(int col=0;col<dim;++col){
        RealVector xp=x,xm=x,yp{},ym{};
        const double h=1e-6*std::max(1.0,std::abs(x[col]));xp[col]+=h;xm[col]-=h;
        if(!nextTimed(xp,mode,eta,rho,s,yp)||!nextTimed(xm,mode,eta,rho,s,ym))return false;
        for(int row=0;row<dim;++row){
            const double v=(yp[row]-ym[row])/(2*h);if(!std::isfinite(v))return false;j[row*4+col]=v;
        }
    }
    return true;
}
inline bool accumulate(const RealMatrix& j,RealMatrix& product,int dim,double& logScale) {
    RealMatrix nextProduct{};
    double norm=0;
    for (int row=0;row<dim;++row) for (int col=0;col<dim;++col) {
        double value=0;
        for (int k=0;k<dim;++k) value+=j[row*4+k]*product[k*4+col];
        if (!std::isfinite(value)) return false;
        nextProduct[row*4+col]=value;
        norm=std::hypot(norm,value);
    }
    if (!(norm>0) || !std::isfinite(norm)) return false;
    for (double& x:nextProduct) x/=norm;
    logScale+=std::log(norm); product=nextProduct;
    return true;
}
// Small symmetric Jacobi diagonalization of J^T J avoids power-iteration
// dependence on a chosen initial direction. J has already been rescaled.
inline double spectralNorm(const RealMatrix& j,int dim) {
    RealMatrix a{};
    for (int r=0;r<dim;++r) for (int c=0;c<dim;++c)
        for (int k=0;k<dim;++k) a[r*4+c]+=j[k*4+r]*j[k*4+c];
    for (int sweep=0;sweep<48;++sweep) {
        int p=0,q=1; double largest=0;
        for (int r=0;r<dim;++r) for (int c=r+1;c<dim;++c)
            if (std::abs(a[r*4+c])>largest) { largest=std::abs(a[r*4+c]);p=r;q=c; }
        if (largest<1e-15) break;
        const double angle=.5*std::atan2(2*a[p*4+q],a[q*4+q]-a[p*4+p]);
        const double cs=std::cos(angle),sn=std::sin(angle);
        const double app=a[p*4+p],aqq=a[q*4+q],apq=a[p*4+q];
        for (int k=0;k<dim;++k) if (k!=p && k!=q) {
            const double akp=a[k*4+p],akq=a[k*4+q];
            a[k*4+p]=a[p*4+k]=cs*akp-sn*akq;
            a[k*4+q]=a[q*4+k]=sn*akp+cs*akq;
        }
        a[p*4+p]=cs*cs*app-2*cs*sn*apq+sn*sn*aqq;
        a[q*4+q]=sn*sn*app+2*cs*sn*apq+cs*cs*aqq;
        a[p*4+q]=a[q*4+p]=0;
    }
    double largest=0;
    for (int k=0;k<dim;++k) largest=std::max(largest,a[k*4+k]);
    return std::sqrt(largest);
}
}

inline PhaseSample portraitAtTime(C seed,int mode,const PhaseSettings& s,bool computeSensitivity=false) {
    const auto plan=phaseTimePlan(s);const int dim=mode==1?4:2;
    PhaseSample out;out.z=seed;out.m=seed-s.anchor;
    if(s.time==0){if(computeSensitivity)out.logSensitivity=0;return out;}
    phase_detail::RealMatrix product{};
    for(int k=0;k<dim;++k)product[k*4+k]=1;
    // The finite-difference tangent cannot resolve a rate at arbitrarily small
    // positive time. Preserve the field while masking that diagnostic.
    bool sensitivityValid=computeSensitivity&&s.time>=1e-6*std::max(1.0,s.dt);
    double logScale=0;
    for(int n=0;n<plan.stepCount();++n){
        const bool partial=n==plan.fullSteps;
        const double eta=partial?plan.partialEta:plan.fullEta;
        const double rho=partial?plan.partialRho:plan.fullRho;
        if(sensitivityValid){
            phase_detail::RealMatrix j{};
            sensitivityValid=phase_detail::jacobianTimed(out.z,out.m,mode,eta,rho,s,j)&&
                phase_detail::accumulate(j,product,dim,logScale);
        }
        const C relative=out.z-s.anchor;
        if(mode==1)out.m=phaseMemory(out.m,relative,rho);else out.m=relative;
        const auto result=kick(out.z,out.m,eta,s);
        out.minDenominator=std::min(out.minDenominator,result.denominator);out.z=result.value;
        if(!result.valid||std::abs(out.z-s.anchor)>s.escapeRadius){out.escaped=n+1;sensitivityValid=false;break;}
    }
    if(sensitivityValid){
        const double sigma=phase_detail::spectralNorm(product,dim);
        if(sigma>0&&std::isfinite(sigma))out.logSensitivity=(logScale+std::log(sigma))/s.time;
    }
    return out;
}

inline PhaseSample portrait(C seed,int mode,const PhaseSettings& settings,bool computeSensitivity=false) {
    if(settings.timeEnabled)return portraitAtTime(seed,mode,settings,computeSensitivity);
    PhaseSettings s=settings;
    // Ordinary historical portraits use epsilon and nominal per-kick rho.
    // Matched portraits explicitly adopt the live eta and memory timescale.
    if (!s.matchedStep) s.continuousMemory=false;
    const double eta=s.epsilon*(s.matchedStep?s.dt:1.0);
    const int count=std::max(1,s.iterations),dim=mode==1?4:2;
    PhaseSample out;out.z=seed;out.m=seed-s.anchor;
    phase_detail::RealMatrix product{};
    for(int k=0;k<dim;++k) product[k*4+k]=1;
    bool sensitivityValid=computeSensitivity;
    double logScale=0;
    for (int n=0;n<count;++n) {
        if (sensitivityValid) {
            phase_detail::RealMatrix j{};
            sensitivityValid=phase_detail::jacobian(out.z,out.m,mode,eta,s,j)
                && phase_detail::accumulate(j,product,dim,logScale);
        }
        const C relative=out.z-s.anchor;
        if (mode==1) { const double rho=phaseRho(s);out.m=phaseMemory(out.m,relative,rho); }
        else out.m=relative;
        const KickResult result=kick(out.z,out.m,eta,s);
        out.minDenominator=std::min(out.minDenominator,result.denominator);
        out.z=result.value;
        if (!result.valid || std::abs(out.z-s.anchor)>s.escapeRadius) {
            out.escaped=n+1;sensitivityValid=false;break;
        }
    }
    if (sensitivityValid) {
        const double sigma=phase_detail::spectralNorm(product,dim);
        if (sigma>0 && std::isfinite(sigma)) out.logSensitivity=(logScale+std::log(sigma))/count;
    }
    return out;
}

class PhaseEvolution {
    static constexpr int HistoryCapacity=128;
    static constexpr int TrackedCapacity=32;
    std::array<std::vector<PhaseParticle>,2> particles_;
    std::array<std::vector<C>,2> history_;
    std::array<std::vector<std::uint64_t>,2> trackedReinjections_;
    std::vector<int> trackedIndices_;
    int historySlot_=0,historyLength_=0;
    std::uint64_t reinjections_=0,poles_=0;
    renderworkers::Pool workers_;

    void recordHistory() {
        if (trackedIndices_.empty()) return;
        if (historyLength_>0) historySlot_=(historySlot_+1)%HistoryCapacity;
        historyLength_=std::min(HistoryCapacity,historyLength_+1);
        for (int pane=0;pane<2;++pane) for (std::size_t i=0;i<trackedIndices_.size();++i) {
            const PhaseParticle& p=particles_[pane][trackedIndices_[i]];
            C value=p.z;
            if (p.reinjections!=trackedReinjections_[pane][i]) {
                const double nan=std::numeric_limits<double>::quiet_NaN();
                value=C(nan,nan); // a discontinuity, not an orbit segment.
            }
            trackedReinjections_[pane][i]=p.reinjections;
            history_[pane][i*HistoryCapacity+historySlot_]=value;
        }
    }
public:
    double time=0;
    std::uint64_t steps=0;
    void reset(const PhaseSettings& s,const Camera& camera,int count=9000) {
        count=std::max(1,count);
        time=0;steps=0;reinjections_=poles_=0;historySlot_=0;historyLength_=0;
        particles_[0].resize(static_cast<std::size_t>(count));
        // Deterministic viewport seeding: fixed aspect 1.5; golden-angle dust
        // cloud covers a bounded elliptical subdomain. The kick itself is
        // unchanged. At scale2.6, vertical radii span the old .10.. .82 range.
        const double scale=std::isfinite(camera.scale)?std::max(1e-9,std::abs(camera.scale)):2.6;
        const C center{camera.cx,camera.cy};
        const double golden=2.39996322972865332;
        for (int i=0;i<count;++i) {
            const double u=(i+.5)/count, radius=scale*(.10+.72*std::sqrt(u))/2.6;
            const double angle=golden*i;
            const C seed=center+C(1.5*radius*std::cos(angle),radius*std::sin(angle));
            particles_[0][i]={seed,seed-s.anchor,seed,seed,0};
        }
        particles_[1]=particles_[0];
        const int tracked=std::min(TrackedCapacity,count);
        trackedIndices_.resize(tracked);
        for (int i=0;i<tracked;++i) trackedIndices_[i]=int((std::uint64_t(i)*count)/tracked);
        for (auto& h:history_) h.assign(static_cast<std::size_t>(tracked)*HistoryCapacity,C{});
        for (auto& counts:trackedReinjections_) counts.assign(tracked,0);
        recordHistory();
    }
    void advance(const PhaseSettings& s,int n=1) {
        if (n<=0 || particles_[0].empty() || !std::isfinite(s.epsilon)
            || std::abs(s.epsilon)<=1e-12 || !(s.dt>0) || !std::isfinite(s.dt)) return;
        const std::size_t count=particles_[0].size(),total=2*count;
        const unsigned available=system_resources::logicalProcessors();
        const unsigned target=system_resources::fullUtilization()?available:std::min(8u,available);
        const unsigned useful=static_cast<unsigned>(std::min<std::size_t>(system_resources::MaxWorkers,(total+127u)/128u));
        const unsigned workerCount=total<4096?1u:std::max(1u,std::min(target,useful));
        for (int step=0;step<n;++step) {
            std::atomic<std::size_t> next{0};
            std::atomic<std::uint64_t> reinjected{0},poles{0};
            workers_.run(workerCount,[&] {
                std::uint64_t localReinjected=0,localPoles=0;
                for (;;) {
                    const std::size_t begin=next.fetch_add(128,std::memory_order_relaxed);
                    if (begin>=total) break;
                    const std::size_t end=std::min(total,begin+128);
                    for (std::size_t flat=begin;flat<end;++flat) {
                        const int mode=int(flat/count);
                        PhaseParticle& p=particles_[mode][flat%count];
                        p.previous=p.z;
                        const C relative=p.z-s.anchor;
                        if (mode==1) { const double rho=phaseRho(s);p.m=phaseMemory(p.m,relative,rho); }
                        else p.m=relative;
                        const KickResult result=kick(p.z,p.m,s.epsilon*s.dt,s);
                        p.z=result.value;
                        if (!result.valid && std::isfinite(result.denominator) && result.denominator<1e-9) ++localPoles;
                        if (!result.valid || std::abs(p.z-s.anchor)>3*s.escapeRadius) {
                            p.z=p.previous=p.seed;p.m=p.seed-s.anchor;
                            ++p.reinjections;++localReinjected;
                        }
                    }
                }
                reinjected.fetch_add(localReinjected,std::memory_order_relaxed);
                poles.fetch_add(localPoles,std::memory_order_relaxed);
            });
            reinjections_+=reinjected.load();poles_+=poles.load();
            ++steps;time+=s.dt;recordHistory();
        }
    }
    PhaseSnapshot snapshot() const {
        PhaseSnapshot out;
        out.particles=particles_;out.tracked=int(trackedIndices_.size());out.history=historyLength_;
        out.time=time;out.steps=steps;out.reinjections=reinjections_;out.poles=poles_;
        const int oldest=(historySlot_+HistoryCapacity-historyLength_+1)%HistoryCapacity;
        for (int pane=0;pane<2;++pane) {
            out.trails[pane].resize(static_cast<std::size_t>(out.tracked)*out.history);
            for (int i=0;i<out.tracked;++i) for (int t=0;t<out.history;++t)
                out.trails[pane][static_cast<std::size_t>(i)*out.history+t]
                    =history_[pane][static_cast<std::size_t>(i)*HistoryCapacity+(oldest+t)%HistoryCapacity];
        }
        return out;
    }
};
} // namespace qft
