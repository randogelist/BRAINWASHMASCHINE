#ifndef ZG_PARAMETERS_H
#define ZG_PARAMETERS_H
#include "qft_base.h"

/* In snapshots these occupy phase, linear_gain, quadratic_gain and dual_gain.
   Values are physical. The range and meaning travel with the candidate. */
typedef struct { double phase,ratio,shape,extent; } ZgParameters;
typedef struct { const char *name; double lo,hi,initial; } ZgRange;
typedef struct { ZgRange phase,ratio,shape,extent; } ZgLimits;

static inline ZgLimits zg_limits(unsigned base_id) {
    ZgLimits r={{"Branch bias (rad)",-1.25,1.25,0.},
                {"Length ratio",.33,.84,.695},
                {"Zeta turn gain",0.,2.,1.},
                {"Root radius",.05,1.8,.55}};
    switch(base_id) {
    case QFT_BASE_ZG_TREE: break;
    case QFT_BASE_ZG_SPIRAL:
        r.shape=(ZgRange){"Spiral drift",0.,2.,1.}; break;
    case QFT_BASE_ZG_CONCENTRIC:
        r.shape=(ZgRange){"Layer twist",0.,2.,1.};
        r.extent=(ZgRange){"Layer ratio",.46,.985,1./1.2020569031595942854}; break;
    case QFT_BASE_ZG_PRIME:
    case QFT_BASE_ZG_GRADED:
    case QFT_BASE_ZG_RESONANCE:
        r.phase=(ZgRange){base_id==QFT_BASE_ZG_PRIME?"Prime phase (rad)":
                base_id==QFT_BASE_ZG_GRADED?"Prefix phase (rad)":"Tail phase (rad)",-0x1.921fb54442d18p+1,0x1.921fb54442d18p+1,0.};
        r.shape=(ZgRange){"Turn amplitude",0.,2.,1.}; break;
    case QFT_BASE_ZG_COMMUTATOR:
        r.ratio=(ZgRange){"Contraction",.34,.93,.695};
        r.shape=(ZgRange){"Shift progression",.3,2.,1.};
        r.extent=(ZgRange){"First shift gain",.15,1.45,1.}; break;
    case QFT_BASE_ZG_BERNOULLI:
        r.phase=(ZgRange){"Step twist (rad)",-1.6,1.6,0.};
        r.ratio=(ZgRange){"Weight ratio",.33,.84,.695};
        r.shape=(ZgRange){"Zeta phase gain",0.,2.,1.};
        r.extent=(ZgRange){"First weight",.05,1.9,1.}; break;
    case QFT_BASE_ZG_WREATH:
        r.phase=(ZgRange){"Wave step (rad)",-1.6,1.6,0.};
        r.ratio=(ZgRange){"Harmonic decay",.33,.84,.695};
        r.shape=(ZgRange){"Wave amplitude",.05,2.,1.};
        r.extent=(ZgRange){"Base radius",.05,2.1,.55}; break;
    case QFT_BASE_ZG_MOBIUS:
        r.ratio=(ZgRange){"Contraction",.33,.715,.695};
        r.shape=(ZgRange){"Disk shift gain",.1,1.25,1.};
        r.extent=(ZgRange){"Turn gain",.1,2.5,1.}; break;
    case QFT_BASE_ZG_HANKEL:
        r.shape=(ZgRange){"Spectral gain",0.,2.,1.}; break;
    case QFT_BASE_ZG_CRYSTAL:
        r.extent=(ZgRange){"Crystal stretch",.56,1.9,1.2020569031595942854}; break;
    case QFT_BASE_ZG_EULER:
        r.shape=(ZgRange){"Product power",0.,2.,1.}; break;
    default: return (ZgLimits){0};
    }
    return r;
}
static inline ZgParameters zg_defaults(unsigned id) {
    ZgLimits r=zg_limits(id);
    return (ZgParameters){r.phase.initial,r.ratio.initial,r.shape.initial,r.extent.initial};
}
static inline int zg_in_range(double x,ZgRange r) { return x>=r.lo && x<=r.hi; }
static inline int zg_valid(unsigned id,ZgParameters p) {
    ZgLimits r=zg_limits(id);
    return r.phase.name && zg_in_range(p.phase,r.phase) && zg_in_range(p.ratio,r.ratio) &&
           zg_in_range(p.shape,r.shape) && zg_in_range(p.extent,r.extent);
}
/* A clock coordinate is a displacement from the slider value. Shorten
   the outward half of its orbit near a bound. Do not quantize the slider
   or accumulate edits from the preceding frame. */
static inline double zg_excursion(double x,ZgRange r,double signal,double fraction) {
    if(signal==0.)return x;
    double room=signal>0.?r.hi-x:x-r.lo;
    double amplitude=(r.hi-r.lo)*fraction;
    double y=x+signal*(amplitude<room?amplitude:room);
    return y<r.lo?r.lo:y>r.hi?r.hi:y;
}
static inline ZgParameters zg_evolve(unsigned base_id,ZgParameters p,double u,double v) {
    if(u==0. && v==0.)return p;
    ZgLimits r=zg_limits(base_id);
    p.phase=zg_excursion(p.phase,r.phase,u,.115);
    p.ratio=zg_excursion(p.ratio,r.ratio,v,.077);
    p.shape=zg_excursion(p.shape,r.shape,.6*u+.8*v,.235);
    p.extent=zg_excursion(p.extent,r.extent,.6*v-.8*u,.145);
    return p;
}
static inline int zg_same(ZgParameters a,ZgParameters b) {
    return a.phase==b.phase && a.ratio==b.ratio && a.shape==b.shape && a.extent==b.extent;
}
#endif
