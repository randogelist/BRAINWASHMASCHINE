#ifndef QFT_SPONGE_H
#define QFT_SPONGE_H

#if defined(__HIP_DEVICE_COMPILE__)
#define SPONGE_INLINE static __attribute__((device,always_inline)) inline
#else
#define SPONGE_INLINE static inline
#endif

typedef struct { double scale,height,tilt_x,tilt_y; } QftSpongeMap;
typedef struct { unsigned inside,level,mask; double wall2; } QftSpongeSample;

#ifndef __HIP_DEVICE_COMPILE__
static inline QftSpongeMap qft_sponge_map(double linear,double quadratic,double c,double s,double tr,double ti) {
    double tilt=.25+.22*quadratic;
    return (QftSpongeMap){.205-.028*linear, .48+.17*tr+.12*ti,
                           tilt*(.70*c-.35*s)+.47*ti, tilt*(.35*c+.70*s)-.43*tr};
}
#endif

/* A cube is deleted when at least two of its three ternary digits are 1.
   The half-open cube resolves shared faces by the same convention at every
   level. wall2 measures distance squared to leave this level's removed
   cross, in units of one child width. */
SPONGE_INLINE QftSpongeSample qft_sponge_evaluate(double x,double y,double z,unsigned depth) {
    QftSpongeSample out={0,0,0,0.};
    if (!(x>=0. && x<1. && y>=0. && y<1. && z>=0. && z<1.)) return out;
    out.inside=1;
    for (unsigned j=0;j<depth && j<16;++j) {
        x*=3.;y*=3.;z*=3.;
        unsigned a=(unsigned)x,b=(unsigned)y,c=(unsigned)z;
        x-=a;y-=b;z-=c;
        unsigned mask=(a==1u) | ((b==1u)<<1) | ((c==1u)<<2);
        if (mask==3u || mask>=5u) {
            double dx=x<.5?x:1.-x,dy=y<.5?y:1.-y,dz=z<.5?z:1.-z;
            out.mask=mask;
            out.level=j+1;
            if (mask==7u) {
                /* Leaving the three-way intersection requires two faces. */
                if (dx>=dy && dx>=dz) out.wall2=dy*dy+dz*dz;
                else if (dy>=dz) out.wall2=dx*dx+dz*dz;
                else out.wall2=dx*dx+dy*dy;
            } else {
                double d=mask==3u?(dx<dy?dx:dy):mask==5u?(dx<dz?dx:dz):(dy<dz?dy:dz);
                out.wall2=d*d;
            }
            return out;
        }
    }
    return out;
}

#undef SPONGE_INLINE
#endif
