#ifndef QFT_SEEDED_WITNESS_H
#define QFT_SEEDED_WITNESS_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_SW_INLINE static __attribute__((device,always_inline)) inline
#define QFT_SW_ABS(x) __builtin_fabs(x)
#else
#include <math.h>
#include "qft_seed.h"
#include "qft_talbot.h"
#define QFT_SW_INLINE static inline
#define QFT_SW_ABS(x) fabs(x)
#endif

enum { QFT_SW_ATLAS, QFT_SW_SYLVESTER };
enum { QFT_SW_FIRST_ENTRY, QFT_SW_RESCUE, QFT_SW_TERMINAL };
enum { QFT_SW_INERTIA, QFT_SW_SWITCHES, QFT_SW_FIRST_LOSS };
typedef struct {
    unsigned variant;
    double zoom,azc,azs,elc,els,damping;
    double a[4],b[4],c[4],d[4];
} QftSeededWitnessMap;
typedef struct { double p,q,w; } QftSwPoint;
typedef struct { double t,u,v; } QftSwForm;
typedef struct {
    unsigned group,step,switches;
    double margin;
} QftSwReading;

#ifndef __HIP_DEVICE_COMPILE__
static inline QftSeededWitnessMap qft_seeded_witness_map(unsigned variant,uint64_t seed,double linear,
                                             double quadratic,double c,double s,double tr,double ti) {
    QftSeededWitnessMap m={0};
    m.variant=variant;
    double u=c*tr-s*ti,v=s*tr+c*ti;
    double drive[4]={u,v,-u,-v};
    QftWave az=qft_talbot_unit(qft_seed_unit(&seed));
    QftWave el=qft_talbot_unit(.12*qft_seed_signed(&seed));
    m.azc=az.re; m.azs=az.im; m.elc=el.re; m.els=el.im;
    m.zoom=.36+.065*linear;
    m.damping=variant==QFT_SW_ATLAS?.57+.085*quadratic:.80+.035*linear;
    for (unsigned j=0;j<4;++j) {
        double g=qft_seed_signed(&seed),h=qft_seed_signed(&seed);
        if (variant==QFT_SW_ATLAS) {
            m.a[j]=1.20+.40*quadratic+.50*g+.45*drive[j];
            m.b[j]=-1.04-.37*linear+.42*h+.37*drive[(j+1u)&3u];
            m.c[j]=.28*qft_seed_signed(&seed)+.19*drive[j];
            m.d[j]=.48+.38*qft_seed_signed(&seed)+.25*drive[(j+1u)&3u];
        } else {
            QftWave angle=qft_talbot_unit(.13+.09*g+.095*drive[j]+.03*s);
            m.a[j]=m.damping*angle.re; m.b[j]=m.damping*angle.im;
            m.c[j]=.19+.44*h+.30*drive[(j+1u)&3u];
            m.d[j]=.92+.25*quadratic+.27*qft_seed_signed(&seed)+.16*drive[j];
        }
    }
    return m;
}
#endif

/* Physical basis on T^3 consists of cos(2pi X1)e2/sqrt(pi),
   sin(2pi X1)e2/sqrt(pi), cos(4pi X1)e2/sqrt(2pi); unit normalized volume,
   Lambda multiplier 2pi|k|. These shears are orthonormal in Hdot^(1/2).
   Rotate by the seed's azimuth/elevation to obtain Hilbert coordinates p,q,w.
   As in qft_admission_shell.h, let B=||Q||>0 in the homogeneous graph norm,
   R=1/(4B). In physical amplitude units R the zero ball has radius 1.
   For both exact unit-axis heat references Q vanishes on transverse shears;
   ||2Q(E(R e),.)||<=1/2 implies beta_e<=2B. Thus each radius-1/2
   off-center ball suffices. R remains symbolic. The chart iteration below
   drives a succession of distinct data; its stage index is not heat time. */
QFT_SW_INLINE QftSwPoint qft_sw_point(const QftSeededWitnessMap *m,double x,double y) {
    x*=m->zoom; y*=m->zoom;
    double h=-m->azs*x+m->azc*y;
    return (QftSwPoint){m->azc*x+m->azs*y,m->elc*h,-m->els*h};
}
QFT_SW_INLINE double qft_sw_wrap(double t) { return t>1.5?t-3.:t< -1.5?t+3.:t; }
QFT_SW_INLINE void qft_sw_mix(const QftSeededWitnessMap *m,QftSwPoint *z,unsigned j) {
    double q=z->q;
    z->p=qft_sw_wrap(z->p+m->a[j]*q*(1.-(2./3.)*QFT_SW_ABS(q))+m->c[j]);
    double p=z->p;
    z->q=qft_sw_wrap(q+m->b[j]*p*(1.-(2./3.)*QFT_SW_ABS(p))-.5*m->c[j]);
    z->w=m->damping*z->w+m->d[j]*p*z->q;
}

QFT_SW_INLINE unsigned qft_sw_witness(QftSwPoint z,double *margin) {
    double p2=z.p*z.p,q2=z.q*z.q,w2=z.w*z.w;
    double a=1.-(p2+q2+w2);
    double b=.25-((z.p-1.)*(z.p-1.)+q2+w2);
    double c=.25-(p2+(z.q-1.)*(z.q-1.)+w2);
    *margin=a>b?a:b; if (c>*margin) *margin=c;
    return (unsigned)(a>0.)+2u*(unsigned)(b>0.)+4u*(unsigned)(c>0.);
}

QFT_SW_INLINE QftSwReading qft_sw_atlas(const QftSeededWitnessMap *m,double x,double y,
                                        unsigned depth,unsigned view) {
    if (depth>16u) depth=16u;
    QftSwPoint z=qft_sw_point(m,x,y);
    QftSwReading r={0,depth+1u,0,0.};
    for (unsigned n=0;;++n) {
        if (view!=QFT_SW_TERMINAL || n==depth) {
            r.group=qft_sw_witness(z,&r.margin);
            if ((view==QFT_SW_FIRST_ENTRY && r.group) ||
                (view==QFT_SW_RESCUE && (r.group==2u || r.group==4u))) {
                r.step=n; break;
            }
        }
        if (n==depth) break;
        qft_sw_mix(m,&z,n&3u);
    }
    return r;
}

/* Encode [[t+u,v],[v,t-u]]. With L=[[1+.20x,0],[y,.75+.125x]],
   A0=L L^T + I/8 is strictly positive, even if L is singular. */
QFT_SW_INLINE QftSwForm qft_sw_initial_form(const QftSeededWitnessMap *m,double x,double y) {
    double px=m->zoom*(m->azc*x+m->azs*y),py=m->zoom*(m->azc*y-m->azs*x);
    double l=1.+.20*px,j=.75+.125*px;
    double a=.125+l*l,d=.125+py*py+j*j;
    return (QftSwForm){.5*(a+d),.5*(a-d),l*py};
}

/* A <- damping R A R^T followed by a signed rank-one pulse 2 delta e1 e1^T.
   In traceless coordinates physical rotation R(theta) rotates (u,v) by
   2 theta. Pulse strength samples the Rayleigh value e1^T A e1 at the
   rotated stage. The saturated tent changes sign at |rayleigh + bias|=1/2. */
QFT_SW_INLINE void qft_sw_pulse(const QftSeededWitnessMap *m,QftSwForm *f,unsigned j) {
    double u=m->a[j]*f->u-m->b[j]*f->v;
    double v=m->b[j]*f->u+m->a[j]*f->v;
    double t=m->damping*f->t;
    double r=QFT_SW_ABS(t+u+m->c[j]);
    double delta=m->d[j]*(1.-2.*(r<1.?r:1.));
    f->t=t+delta; f->u=u+delta; f->v=v;
}

enum { QFT_SW_SINGULAR, QFT_SW_POSITIVE, QFT_SW_INDEFINITE, QFT_SW_NEGATIVE };
QFT_SW_INLINE unsigned qft_sw_inertia(QftSwForm f,double *det) {
    *det=(f.t+f.u)*(f.t-f.u)-f.v*f.v;
    return *det>0. ? (f.t>0.?QFT_SW_POSITIVE:QFT_SW_NEGATIVE) :
           *det<0. ? QFT_SW_INDEFINITE : QFT_SW_SINGULAR;
}

QFT_SW_INLINE QftSwReading qft_sw_sylvester(const QftSeededWitnessMap *m,double x,double y,
                                            unsigned depth,unsigned view) {
    if (depth>16u) depth=16u;
    QftSwForm f=qft_sw_initial_form(m,x,y);
    QftSwReading r={QFT_SW_POSITIVE,depth+1u,0,0.};
    for (unsigned j=0;j<depth;++j) {
        qft_sw_pulse(m,&f,j&3u);
        if (view!=QFT_SW_INERTIA) {
            unsigned group=qft_sw_inertia(f,&r.margin);
            r.switches+=group!=r.group;
            r.group=group;
            if (view==QFT_SW_FIRST_LOSS && group!=QFT_SW_POSITIVE) { r.step=j+1u;return r; }
        }
    }
    r.group=qft_sw_inertia(f,&r.margin);
    return r;
}
#undef QFT_SW_INLINE
#undef QFT_SW_ABS
#endif
