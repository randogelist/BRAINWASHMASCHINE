#ifndef QFT_DYNAMIC_WAVE_H
#define QFT_DYNAMIC_WAVE_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_DW_INLINE static __attribute__((device,always_inline)) inline
#else
#define QFT_DW_INLINE static inline
#endif

enum { QFT_DW_SITES=32, QFT_DW_MASK=31 };
typedef struct { double r,l; } QftWalkPorts;
typedef struct {
    unsigned variant;
    double scatter,defect,drive_re,drive_im;
    double kick_c,kick_s,twist,offset;
    QftWalkPorts ring[QFT_DW_SITES];
} QftDynamicWaveMap;
typedef struct { double intensity,current,coherence; } QftWalkReadout;
typedef struct { double x,y,z; } QftSpinVector;
typedef struct { QftSpinVector end; double overlap,shear2; } QftSpinReadout;

#ifndef __HIP_DEVICE_COMPILE__
static inline double qft_dw_bounded(double x) {
    return x/(1.+(x<0.?-x:x));
}

static inline QftDynamicWaveMap qft_dynamic_wave_map(unsigned variant,double linear,double quadratic,
                                                     double c,double s,double tr,double ti) {
    QftDynamicWaveMap m={0};
    double a=qft_dw_bounded(linear),b=qft_dw_bounded(quadratic);
    m.variant=variant;
    m.scatter=.12+.34*a+.14*s;
    m.defect=.63+.42*b+.21*c;
    m.drive_re=.39*tr+.17*ti;
    m.drive_im=.47*ti-.18*tr;
    double kick=.48+.40*a+.17*c+.40*tr-.37*ti;
    double w=1./(1.+kick*kick);
    m.kick_c=(1.-kick*kick)*w;
    m.kick_s=2.*kick*w;
    m.twist=1.9+1.35*b+.42*tr+.22*s;
    m.offset=.12*s+.49*ti-.17*tr;
    return m;
}

static inline int qft_dw_station(unsigned j) {
    /* The 32-site unit cell has three scatterer types in an irregular sequence. */
    return (int)((0x19a64c95u>>j)&1u)-(int)((0x66083322u>>j)&1u);
}

/* R,L are counterpropagating real amplitudes. Each site rotates its incoming
   pair before sending the two outputs to opposite neighbours. Orthogonal
   scattering and a permutation preserve total ring energy without a grid
   integration. The complex-time drive changes the two successive coins. */
static inline void qft_dynamic_wave_prepare(QftDynamicWaveMap *m,unsigned depth) {
    if (m->variant) return;
    QftWalkPorts field[QFT_DW_SITES]={{0}},next[QFT_DW_SITES];
    field[7].r=.5; field[8].r=.5; field[9].r=-.5;
    field[21].l=.25; field[22].l=-.25; field[23].l=.25; field[24].l=.25;
    QftWalkPorts coin[2][3];
    for (unsigned parity=0;parity<2;++parity) {
        double drive=parity?m->drive_im:m->drive_re;
        for (int d=-1;d<=1;++d) {
            double t=m->scatter+d*m->defect+drive*(1.+.5*d);
            double w=1./(1.+t*t);
            coin[parity][d+1]=(QftWalkPorts){(1.-t*t)*w,2.*t*w};
        }
    }
    for (unsigned n=0;n<depth;++n) {
        for (unsigned j=0;j<QFT_DW_SITES;++j) {
            QftWalkPorts v=field[j],u=coin[n&1u][1+qft_dw_station(j)];
            next[(j+1u)&QFT_DW_MASK].r=u.r*v.r-u.l*v.l;
            next[(j-1u)&QFT_DW_MASK].l=u.l*v.r+u.r*v.l;
        }
        for (unsigned j=0;j<QFT_DW_SITES;++j) field[j]=next[j];
    }
    for (unsigned j=0;j<QFT_DW_SITES;++j) m->ring[j]=field[j];
}
#endif

/* A five-site triangular Fourier window on each outgoing port. Sub-site
   position linearly interpolates amplitudes on the periodic ring. The
   vertical chart t=tan(k/2) gives cos(k),sin(k) using arithmetic alone. */
QFT_DW_INLINE QftWalkReadout qft_dynamic_walk_read(const QftDynamicWaveMap *m,double x,double y) {
    double pos=16.+4.8*x;
    int station=(int)pos;
    station-=pos<(double)station;
    double f=pos-(double)station,t=.9*y,w=1./(1.+t*t);
    double c=(1.-t*t)*w,s=2.*t*w,c2=c*c-s*s,s2=2.*c*s;
    QftWalkPorts a[5],lo=m->ring[((unsigned)station-2u)&QFT_DW_MASK];
    for (unsigned k=0;k<5;++k) {
        QftWalkPorts hi=m->ring[((unsigned)station+k-1u)&QFT_DW_MASK];
        a[k]=(QftWalkPorts){lo.r+f*(hi.r-lo.r),lo.l+f*(hi.l-lo.l)};
        lo=hi;
    }
    double rr=3.*a[2].r+2.*c*(a[1].r+a[3].r)+c2*(a[0].r+a[4].r);
    double ri=2.*s*(a[3].r-a[1].r)+s2*(a[4].r-a[0].r);
    double lr=3.*a[2].l+2.*c*(a[1].l+a[3].l)+c2*(a[0].l+a[4].l);
    double li=2.*s*(a[3].l-a[1].l)+s2*(a[4].l-a[0].l);
    double pr=rr*rr+ri*ri,pl=lr*lr+li*li;
    return (QftWalkReadout){pr+pl,pr-pl,2.*(ri*lr-rr*li)};
}

/* Stereographic seeds parameterize S^2. First rotate rigidly about y.
   Then turn around z through 2 atan(twist*z+offset), the conjugation
   action of the local quaternion (1,0,0,t) divided by 1+t^2. Each kick
   is an area-preserving map. In orthonormal latitude/longitude coordinates
   its twist is a shear of size (1-z^2)*d(angle)/dz. */
QFT_DW_INLINE QftSpinReadout qft_dynamic_spin_project(const QftDynamicWaveMap *m,double x,double y,
                                                     unsigned depth,int measure_shear) {
    x*=.70; y*=.70;
    double r=__builtin_fma(x,x,y*y),d=1./(1.+r);
    QftSpinVector start={2.*x*d,2.*y*d,(1.-r)*d},v=start;
    double w=1.,strain=0.;
    for (unsigned n=0;n<depth;++n) {
        /* Physical spin is v/w. Retain the common denominator of each
           quaternion rotation instead of dividing all three components. */
        double u=__builtin_fma(m->kick_c,v.x,m->kick_s*v.z);
        double z=__builtin_fma(m->kick_c,v.z,-m->kick_s*v.x);
        double t=__builtin_fma(m->twist,z,m->offset*w);
        double ww=w*w,cs=__builtin_fma(-t,t,ww),sn=(2.*t)*w;
        double den=__builtin_fma(t,t,ww);
        if (measure_shear) {
            /* strain/w^2 is the accumulated squared shear. With w'=w*den
               the new term contributes [w*(2k)*(w^2-z^2)]^2. */
            double add=(2.*m->twist*w)*__builtin_fma(-z,z,ww);
            strain=__builtin_fma(strain,den*den,add*add);
        }
        v=(QftSpinVector){__builtin_fma(cs,u,-sn*v.y),__builtin_fma(sn,u,cs*v.y),z*den};
        w*=den;
        if ((n&3u)==3u) {
            /* On the physical controls |twist*z/w+offset|<5. Starting
               with 1<=w<2 keeps w below 2^272 through four cubic lifts.
               Downscaling by its binary exponent is exact for v,w,strain. */
            unsigned long long bits;
            __builtin_memcpy(&bits,&w,sizeof w);
            bits=(2046ull-(bits>>52))<<52;
            double scale;
            __builtin_memcpy(&scale,&bits,sizeof scale);
            v.x*=scale; v.y*=scale; v.z*=scale; w*=scale;
            if (measure_shear) strain*=scale*scale;
        }
    }
    double inverse=1./w;
    v.x*=inverse; v.y*=inverse; v.z*=inverse;
    double overlap=__builtin_fma(start.x,v.x,__builtin_fma(start.y,v.y,start.z*v.z));
    double mean=measure_shear && depth?((strain*inverse)*inverse)/(double)depth:0.;
    return (QftSpinReadout){v,overlap,mean};
}

QFT_DW_INLINE QftSpinReadout qft_dynamic_spin_read(const QftDynamicWaveMap *m,double x,double y,unsigned depth) {
    return qft_dynamic_spin_project(m,x,y,depth,1);
}

#undef QFT_DW_INLINE
#endif
