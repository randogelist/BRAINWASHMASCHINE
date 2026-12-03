#ifndef QFT_SEEDED_ORBITS_H
#define QFT_SEEDED_ORBITS_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_SO_INLINE static __attribute__((device,always_inline)) inline
#define QFT_SO_ABS(x) __builtin_fabs(x)
#else
#include <math.h>
#include "qft_seed.h"
#define QFT_SO_INLINE static inline
#define QFT_SO_ABS(x) fabs(x)
#endif

enum { QFT_SEEDED_RELAY,QFT_SEEDED_SCHUR,QFT_SEEDED_CONE };
enum { QFT_RELAY_MARGIN,QFT_RELAY_ITINERARY,QFT_RELAY_HANDOFFS };
enum { QFT_SCHUR_LIFETIME,QFT_SCHUR_SLACK,QFT_SCHUR_PHASE };
enum { QFT_CONE_SLACK,QFT_CONE_FIRST_LOSS,QFT_CONE_SHEETS };

typedef struct { double x,y,r2,real,imag,tx,ty; } QftRelayDisk;
typedef struct { double ar,ai,br,bi,cr,ci; } QftSchurStage;
typedef struct {
    unsigned variant;
    double scale;
    union {
        QftRelayDisk relay[3];
        QftSchurStage schur[4];
        double potential[16];
    } op;
} QftSeededOrbitsMap;
typedef struct {
    double slack,x,y,address;
    unsigned admitted,switches,word,last;
} QftSeededOrbitSample;

#ifndef __HIP_DEVICE_COMPILE__
/* A rational unit complex number gives a rotation using only base arithmetic. */
static inline void qft_seeded_unit_rotation(double k,double *c,double *s) {
    double inv=1./(1.+k*k);
    *c=(1.-k*k)*inv; *s=2.*k*inv;
}

static inline QftSeededOrbitsMap qft_seeded_orbits_map(unsigned variant,uint64_t seed,double linear,
                                        double quadratic,double c,double s,double tr,double ti) {
    QftSeededOrbitsMap m={0};
    m.variant=variant;
    uint64_t state=seed;
    double u=c*tr-s*ti,v=s*tr+c*ti,clock[4]={u,v,-u,-v};
    if(variant==QFT_SEEDED_RELAY) {
        const double px[3]={-.55,.56,-.02},py[3]={-.30,-.24,.57};
        m.scale=.46+.025*linear;
        for(unsigned j=0;j<3;++j) {
            QftRelayDisk *a=m.op.relay+j;
            a->x=px[j]+.19*qft_seed_signed(&state)+.21*clock[j];
            a->y=py[j]+.19*qft_seed_signed(&state)+.18*clock[(j+1)&3u];
            double radius=.68+.09*linear+.09*qft_seed_unit(&state);
            a->r2=radius*radius;
            double k=(j==1?-.82:.82)+.48*qft_seed_signed(&state)+.29*clock[(j+1)&3u]+.16*s;
            double stretch=1.30+.24*quadratic+.12*qft_seed_unit(&state);
            qft_seeded_unit_rotation(k,&a->real,&a->imag);
            a->real*=stretch; a->imag*=stretch;
        }
        for(unsigned j=0;j<3;++j) {
            const QftRelayDisk *next=m.op.relay+(j+1)%3u;
            m.op.relay[j].tx=next->x+.13*qft_seed_signed(&state);
            m.op.relay[j].ty=next->y+.13*qft_seed_signed(&state);
        }
    } else if(variant==QFT_SEEDED_SCHUR) {
        m.scale=.43+.025*linear;
        for(unsigned j=0;j<4;++j) {
            double ac,as,rc,rs,hc,hs;
            double k=qft_seed_signed(&state);
            qft_seeded_unit_rotation(1.7*k+.30*clock[j],&ac,&as);
            if(j&1u) { ac=-ac; as=-as; }
            double radius=.55+.13*linear+.09*qft_seed_unit(&state);
            double ax=radius*ac,ay=radius*as;
            qft_seeded_unit_rotation(.78*qft_seed_signed(&state)+.32*clock[(j+1)&3u]+.32*s,&rc,&rs);
            if(j&2u) { rc=-rc; rs=-rs; }
            qft_seeded_unit_rotation(1.8*qft_seed_signed(&state)+.48*clock[j],&hc,&hs);
            if(j&1u) { hc=-hc; hs=-hs; }
            double force=.115+.085*quadratic+.06*qft_seed_unit(&state);
            double hx=force*hc,hy=force*hs;
            /* N=R(U²-aV²)+hD, D=V²-conj(a)U². */
            QftSchurStage *a=m.op.schur+j;
            a->cr=-ax; a->ci=ay;
            a->ar=rc+hx*a->cr-hy*a->ci; a->ai=rs+hx*a->ci+hy*a->cr;
            a->br=hx-(rc*ax-rs*ay); a->bi=hy-(rc*ay+rs*ax);
        }
    } else {
        m.scale=.92+.10*linear;
        for(unsigned j=0;j<16;++j) {
            double a=qft_seed_signed(&state),b=qft_seed_signed(&state);
            double carrier=clock[j&3u],quadrature=clock[(j+1u)&3u];
            m.op.potential[j]=(.36+.51*quadratic)*a+.49*b*carrier+.28*a*quadrature
                             +.17*(j&1u?s:-s)+.13*(j&2u?c:-c);
        }
    }
    return m;
}
#endif

/* This branch resolves cancellations close to a strict boundary. Each
   product and its fused residual form an exact pair for the normal-range
   coordinates used here. Error-free TwoSum accumulates the nine signed
   terms into a nonoverlapping expansion, ordered by magnitude. */
#if defined(__HIP_DEVICE_COMPILE__)
static __attribute__((device,noinline))
#else
static inline
#endif
double qft_so_critical_gap(double constant,double pr,double pi,double nr,double ni) {
    double a=pr*pr,b=pi*pi,c=nr*nr,d=ni*ni;
    double terms[9]={constant,a,__builtin_fma(pr,pr,-a),b,__builtin_fma(pi,pi,-b),
                     -c,-__builtin_fma(nr,nr,-c),-d,-__builtin_fma(ni,ni,-d)};
    double parts[9];
    unsigned count=0;
    for(unsigned j=0;j<9;++j) {
        double term=terms[j];
        if(term==0.) continue;
        unsigned written=0;
        for(unsigned i=0;i<count;++i) {
            double prior=parts[i],sum=term+prior,bpart=sum-term;
            double low=(term-(sum-bpart))+(prior-bpart);
            if(low!=0.) parts[written++]=low;
            term=sum;
        }
        if(term!=0.) parts[written++]=term;
        count=written;
    }
    double gap=0.;
    for(unsigned i=0;i<count;++i) gap+=parts[i];
    return gap;
}

/* A strict open union admits the first positive disk in array order; its
   similarity advances the seed. Return the union slack, the exact ternary
   word and its reversed-address readout. Equality alone admits no witness. */
QFT_SO_INLINE QftSeededOrbitSample qft_seeded_relay(const QftSeededOrbitsMap *m,
                                                     double x,double y,unsigned depth) {
    QftSeededOrbitSample r={0};
    r.last=3; r.address=.5;
    for(unsigned n=0;n<depth && n<16u;++n) {
        unsigned branch=3;
        double slack=0.;
        for(unsigned j=0;j<3;++j) {
            const QftRelayDisk *a=m->op.relay+j;
            double dx=x-a->x,dy=y-a->y;
            double gap=__builtin_fma(-dx,dx,__builtin_fma(-dy,dy,a->r2));
            if(QFT_SO_ABS(gap)<=0x1p-48*a->r2) gap=qft_so_critical_gap(a->r2,0.,0.,dx,dy);
            if(!j || gap>slack) slack=gap;
            if(branch==3 && gap>0.) branch=j;
        }
        r.slack=slack;
        if(branch==3) break;
        const QftRelayDisk *a=m->op.relay+branch;
        double dx=x-a->x,dy=y-a->y;
        x=__builtin_fma(a->real,dx,__builtin_fma(-a->imag,dy,a->tx));
        y=__builtin_fma(a->imag,dx,__builtin_fma(a->real,dy,a->ty));
        r.switches+=(r.last!=3 && r.last!=branch);
        r.last=branch; r.word=3u*r.word+branch;
        r.address=(r.address+branch)/3.;
        ++r.admitted;
    }
    r.x=x; r.y=y;
    return r;
}

/* Given w=z², R(w-a)/(1-conj(a)w)+h is a forced degree-two disk map.
   Test the proposed point homogeneously. A projective pole exits with
   negative slack; the terminal (x,y) is its bounded Bloch projection. */
QFT_SO_INLINE QftSeededOrbitSample qft_seeded_schur(const QftSeededOrbitsMap *m,
                                                     double x,double y,unsigned depth) {
    QftSeededOrbitSample r={0};
    double ur=x,ui=y,vr=1.,vi=0.,nn=x*x+y*y,dd=1.,gap=0.;
    for(unsigned n=0;n<depth && n<16u;++n) {
        const QftSchurStage *a=m->op.schur+(n&3u);
        double wr=__builtin_fma(ur,ur,-ui*ui),wi=2.*(ur*ui);
        double zr=__builtin_fma(vr,vr,-vi*vi),zi=2.*(vr*vi);
        ur=__builtin_fma(a->ar,wr,__builtin_fma(-a->ai,wi,__builtin_fma(a->br,zr,-a->bi*zi)));
        ui=__builtin_fma(a->ai,wr,__builtin_fma(a->ar,wi,__builtin_fma(a->bi,zr,a->br*zi)));
        vr=__builtin_fma(a->cr,wr,__builtin_fma(-a->ci,wi,zr));
        vi=__builtin_fma(a->ci,wr,__builtin_fma(a->cr,wi,zi));
        nn=__builtin_fma(ur,ur,ui*ui); dd=__builtin_fma(vr,vr,vi*vi);
        gap=dd-nn;
        if(QFT_SO_ABS(gap)<=0x1p-48*(dd+nn)) gap=qft_so_critical_gap(0.,vr,vi,ur,ui);
        if(gap<=0.) break;
        ++r.admitted;
        if((n&3u)==3u || dd<0x1p-64 || dd>0x1p64) {
            /* Choose s from the squared denominator. Since the proposal
               is inside, scaling by s bounds both components. The same
               scale cancels from the strict test and from the quotient. */
            unsigned long long bits;
            double scale;
            __builtin_memcpy(&bits,&dd,sizeof bits);
            bits=((3070ull-(bits>>52))/2ull)<<52;
            __builtin_memcpy(&scale,&bits,sizeof scale);
            ur*=scale; ui*=scale; vr*=scale; vi*=scale;
            nn*=scale*scale; dd*=scale*scale; gap*=scale*scale;
        }
    }
    double inverse=1./(nn+dd);
    if(depth) r.slack=gap*inverse;
    r.x=2.*__builtin_fma(ur,vr,ui*vi)*inverse;
    r.y=2.*__builtin_fma(ui,vr,-ur*vi)*inverse;
    return r;
}

/* Successive Jacobi transfer matrices [[E-a_n,-1],[1,0]] have determinant
   one. The projective cone consists of lines admitting a representative
   with u>|v|. Track first loss but continue through re-entries and sign
   changes of the real lifted amplitude (the discrete nodal count). */
QFT_SO_INLINE QftSeededOrbitSample qft_seeded_cone(const QftSeededOrbitsMap *m,
                                                double energy,double slope,unsigned depth) {
    QftSeededOrbitSample r={0};
    double u=1.,v=slope;
    unsigned open=1;
    for(unsigned j=0;j<depth && j<16u;++j) {
        double next=__builtin_fma(energy-m->op.potential[j],u,-v);
        r.switches+=(next<0.)!=(u<0.);
        v=u; u=next;
        unsigned inside=QFT_SO_ABS(u)>QFT_SO_ABS(v);
        open&=inside; r.admitted+=open;
        r.word=2u*r.word+inside;
        if(QFT_SO_ABS(u)>0x1p200 || QFT_SO_ABS(v)>0x1p200) {
            u*=0x1p-200; v*=0x1p-200;
        }
    }
    double inverse=1./__builtin_fma(u,u,v*v);
    if(depth) r.slack=((u-v)*(u+v))*inverse;
    r.x=2.*u*v*inverse; r.y=u<0.?-1.:1.;
    return r;
}

#undef QFT_SO_ABS
#undef QFT_SO_INLINE
#endif
