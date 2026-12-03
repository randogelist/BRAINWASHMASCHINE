#include "qft_regime.h"
#include <float.h>
#include <stdint.h>
#include <string.h>

/* The native Windows target uses IEEE binary64 with gradual underflow. */
_Static_assert(FLT_RADIX==2 && DBL_MANT_DIG==53 && DBL_MAX_EXP==1024 &&
               DBL_MIN_EXP==-1021 && sizeof(double)==sizeof(uint64_t),"binary64 required");
static const double ln2=0x1.62e42fefa39efp-1;

static double from_bits(uint64_t u) {
    double x;
    memcpy(&x,&u,sizeof x);
    return x;
}

/* Exact for every representable integer power of two. */
static double power2(int k) {
    if(k < -1074) return 0.;
    if(k < -1022) return from_bits(UINT64_C(1)<<(k+1074));
    return from_bits((uint64_t)(k+1023)<<52);
}

/* x must be positive and finite. Scaling a subnormal first preserves every bit. */
static int split(double x,double *mantissa) {
    int correction=0;
    if(x<DBL_MIN) { x*=0x1p52; correction=-52; }
    uint64_t bits;
    memcpy(&bits,&x,sizeof bits);
    *mantissa=from_bits((bits&UINT64_C(0xfffffffffffff))|UINT64_C(0x3ff0000000000000));
    return (int)(bits>>52)-1023+correction;
}

/* log2(m) on [1,2]. The series in z=(m-1)/(m+1) has |z|<=1/3;
   the mathematical tail after z^39 is below 3e-21 in log2 units. */
static double log_fraction(double m) {
    if(m==2.) return 1.;
    double z=(m-1.)/(m+1.), z2=z*z;
    double sum=1./39.;
    for(int j=37;j>0;j-=2) sum=1./j+z2*sum;
    double f=(2./ln2)*z*sum;
    return f<1. ? f : 0x1.fffffffffffffp-1;
}

/* exp(f*ln(2)) on [0,1], through degree 18. Force both octave knots. */
static double log_mantissa(double f) {
    if(f==0.) return 1.;
    if(f==1.) return 2.;
    double x=ln2*f, m=1.;
    for(int j=18;j>0;--j) m=1.+x*m/j;
    return m;
}

int qft_regime_init(QftRegime *r,double x) {
    if(!r || !(x>=-DBL_MAX && x<=DBL_MAX)) return 0;
    double m;
    int k=x==0. ? 0 : split(x<0.?-x:x,&m);
    *r=(QftRegime){x,k,QFT_DYADIC};
    return 1;
}

int qft_regime_mode(QftRegime *r,QftRegimeMode mode) {
    if(!r || (mode!=QFT_DYADIC && mode!=QFT_LINEAR)) return 0;
    r->mode=mode;
    return 1;
}

int qft_regime_step(QftRegime *r,int direction) {
    if(!r || r->value==0. || (direction!=1 && direction!=-1)) return 0;
    int k=r->octave+direction;
    if(k < -1074 || k>1023) return 0;
    double x=r->value;
    if(direction>0 && (x>DBL_MAX*.5 || x< -DBL_MAX*.5)) return 0;
    double next=direction>0?x*2.:x*.5;
    /* A halved odd subnormal may fall between two representable values. */
    if(direction<0 && next*2.!=x) return 0;
    r->value=next; r->octave=k;
    return 1;
}

double qft_regime_local(const QftRegime *r) {
    if(r->value==0.) return 0.;
    double mag=r->value<0.?-r->value:r->value;
    double m=mag/power2(r->octave);
    return r->mode==QFT_DYADIC ? log_fraction(m) : m-1.;
}

static int set_magnitude(QftRegime *r,int k,double m,int negative) {
    if(k < -1074 || k>1023 || (k==1023 && m==2.)) return 0;
    double x=m*power2(k);
    r->value=negative?-x:x;
    r->octave=k;
    return 1;
}

int qft_regime_edit(QftRegime *r,double f) {
    if(!r || r->value==0. || !(f>=0. && f<=1.)) return 0;
    if(f==qft_regime_local(r)) return 1;
    double m=r->mode==QFT_DYADIC ? log_mantissa(f) : 1.+f;
    return set_magnitude(r,r->octave,m,r->value<0.);
}

QftProjection qft_regime_project(const QftRegime *r,int signed_axis) {
    double x=r->value;
    if(x==0.) return (QftProjection){signed_axis?.5:0.,0};
    double m;
    int k=split(x<0.?-x:x,&m);
    double f=log_fraction(m);
    /* Compute the distance to the closer endpoint directly. In particular
       the left tail of the signed axis retains coordinates for large -x. */
    double u;
    if(k<0) {
        double p=(power2(k)*(1.+f))*.5;
        u=signed_axis ? .5+(x<0.?-.5:.5)*p : p;
    } else {
        double gap=power2(-k-1)*(1.-.5*f);
        u=!signed_axis ? 1.-gap : x<0.? .5*gap : 1.-.5*gap;
    }
    if(u>=1.) return (QftProjection){0x1.fffffffffffffp-1,1};
    if(u<=0.) return (QftProjection){0x1p-1074,1};
    if(signed_axis && u==.5)
        return (QftProjection){x<0.?0x1.fffffffffffffp-2:0x1.0000000000001p-1,1};
    return (QftProjection){u,0};
}

int qft_regime_seek(QftRegime *r,double u,int signed_axis,int negative_ray) {
    if(!r || !(u>=0. && u<1.) || (signed_axis && u==0.)) return 0;
    int negative=signed_axis ? u<.5 : negative_ray;
    if((!signed_axis && u==0.) || (signed_axis && u==.5))
        return qft_regime_init(r,negative?-0.:0.);

    /* p=P(|x|), gap=1-p. One of them can round to one, so keep both. */
    double p=u,gap=1.-u;
    if(signed_axis) {
        p=u<.5 ? 1.-2.*u : 2.*u-1.;
        gap=2.*(u<.5?u:1.-u);
    }
    double m,f;
    int k;
    if(p<.5) {
        k=split(p,&m)+1;
        f=m-1.;
    } else {
        int e=split(gap,&m);
        k=m==1.? -e-1 : -e-2;
        f=m==1.? 0. : 2.-m;
    }
    if(!set_magnitude(r,k,log_mantissa(f),negative)) return 0;
    r->mode=QFT_DYADIC;
    return 1;
}
