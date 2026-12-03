#ifndef QFT_QQRH_H
#define QFT_QQRH_H

#include "qft_talbot.h" /* QftWave is a plain pair of doubles. */
#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_QQRH_INLINE static __attribute__((device,always_inline)) inline
#define QFT_QQRH_ABS(x) __builtin_fabs(x)
#else
#define QFT_QQRH_INLINE static inline
#define QFT_QQRH_ABS(x) fabs(x)
#endif

enum { QFT_QQRH_ESCAPE, QFT_QQRH_WEDGE, QFT_QQRH_ROOT };
typedef struct {
    unsigned candidate;
    QftWave gain,inverse_gain,constant[2];
    double zoom,cutoff[2],root_im[2],twice_m[2],m2_minus_one[2];
} QftQqrhMap;
typedef struct {
    unsigned steps,escaped,visits;
    double closest2,last2;
} QftQqrhSample;

#ifndef __HIP_DEVICE_COMPILE__
/* For a wedge of slope m, the two angular boundary rays in the squared
   plane meet the unit circle at c +/- i s, where c=(1-m^2)/(1+m^2)
   and s=2m/(1+m^2). Using these points as MODEL roots gives the QQRH
   conjugate factor H_j(w)=1-2c_j w+w^2. The alternation and gain are
   exploratory dynamics. No numerical zeros of xi or zeta enter the map.

   For w'=g H_j(w), change charts at each step: W=g(w-c_j).
   Then W'=W^2+K_j with K_j=g^2*s_j^2-g*c_(1-j).
   The imaginary part of g exceeds .46 throughout the control disk.
   The component bounds |Re(g)|<.39, |Im(g)|<.84 yield |g|<1
   and |K_j|<2. Every orbit crossing radius four therefore escapes. */
static inline QftQqrhMap qft_qqrh_map(double linear,double quadratic,double c,double s,double tr,double ti) {
    QftQqrhMap map={0};
    map.zoom=.55;
    QftWave gain={.1875+.0390625*c+.15625*(c*tr-s*ti),
                  .6484375+.046875*s+.140625*(s*tr+c*ti)};
    map.gain=gain;
    double norm=gain.re*gain.re+gain.im*gain.im;
    map.inverse_gain=(QftWave){gain.re/norm,-gain.im/norm};
    double slope[2]={1.+linear,5.+6.*quadratic};
    for (unsigned j=0;j<2;++j) {
        double m=slope[j],square=m*m;
        map.twice_m[j]=2.*m;
        map.m2_minus_one[j]=square-1.;
        map.cutoff[j]=(1.-square)/(1.+square);
        map.root_im[j]=2.*m/(1.+square);
    }
    QftWave gain2={gain.re*gain.re-gain.im*gain.im,2.*gain.re*gain.im};
    for (unsigned j=0;j<2;++j) {
        double sine2=map.root_im[j]*map.root_im[j],next_cutoff=map.cutoff[1-j];
        map.constant[j]=(QftWave){gain2.re*sine2-gain.re*next_cutoff,
                                  gain2.im*sine2-gain.im*next_cutoff};
    }
    return map;
}
#endif

/* For m>=1, the open angular wedge is Re(w)/|w|>c. Its two sides can
   be tested without roots or division. This also excludes the origin. */
QFT_QQRH_INLINE unsigned qft_qqrh_in_wedge(const QftQqrhMap *map,unsigned j,double re,double im) {
    return map->twice_m[j]*re+map->m2_minus_one[j]*QFT_QQRH_ABS(im)>0.;
}

QFT_QQRH_INLINE QftQqrhSample qft_qqrh_evaluate(const QftQqrhMap *map,double x,double y,
                                                  unsigned depth,unsigned view) {
    QftQqrhSample out={0,0,0,0.,0.};
    double xx=x*x,yy=y*y;
    for (unsigned n=0;n<depth && n<16;++n) {
        unsigned j=n&1u,next=1u-j;
        QftWave k=map->constant[j];
        double next_y=2.*x*y+k.im;
        x=xx-yy+k.re; y=next_y;
        xx=x*x; yy=y*y;
        out.steps=n+1; out.last2=xx+yy;
        /* Observe the new point in its own chart, including the first
           escaping point. Exactly one branch is live per observer. */
        if (view!=QFT_QQRH_ESCAPE) {
            double dx=x*map->inverse_gain.re-y*map->inverse_gain.im;
            double im=x*map->inverse_gain.im+y*map->inverse_gain.re;
            if (view==QFT_QQRH_WEDGE)
                out.visits+=qft_qqrh_in_wedge(map,next,dx+map->cutoff[next],im);
            else {
                double dy=QFT_QQRH_ABS(im)-map->root_im[next];
                double distance2=dx*dx+dy*dy;
                if (!n || distance2<out.closest2) out.closest2=distance2;
            }
        }
        if (out.last2>16.) { out.escaped=1; break; }
    }
    return out;
}

#undef QFT_QQRH_INLINE
#undef QFT_QQRH_ABS
#endif
