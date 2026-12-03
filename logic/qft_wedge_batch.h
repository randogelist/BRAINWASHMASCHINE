#ifndef QFT_WEDGE_BATCH_H
#define QFT_WEDGE_BATCH_H

#include "qft_base.h"
#include "qft_qqrh.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_WB_INLINE static __attribute__((device,always_inline)) inline
#define QFT_WB_ABS(x) __builtin_fabs(x)
#else
#define QFT_WB_INLINE static inline
#define QFT_WB_ABS(x) fabs(x)
#endif

enum { QFT_WEDGE_RETURN=3,QFT_WEDGE_SWITCHES=4 };

/* Views are stored in their presentation order, including in snapshot JSON. */
QFT_WB_INLINE unsigned qft_wedge_observer(unsigned candidate,unsigned view) {
    switch (candidate) {
    case QFT_BASE_WEDGE_CLOVER: return view==0?QFT_QQRH_ROOT:view==1?QFT_QQRH_ESCAPE:QFT_QQRH_WEDGE;
    case QFT_BASE_WEDGE_MIRROR: return view==0?QFT_QQRH_WEDGE:view==1?QFT_QQRH_ROOT:QFT_QQRH_ESCAPE;
    case QFT_BASE_WEDGE_ECHO:   return view==0?QFT_WEDGE_RETURN:view==1?QFT_QQRH_ESCAPE:QFT_QQRH_ROOT;
    case QFT_BASE_WEDGE_FOLD:   return view==0?QFT_QQRH_ESCAPE:view==1?QFT_QQRH_WEDGE:QFT_QQRH_ROOT;
    default:                    return view==0?QFT_WEDGE_SWITCHES:view==1?QFT_QQRH_ROOT:QFT_QQRH_ESCAPE;
    }
}

/* All five use the two constants K_j obtained from the QQRH conjugate
   factors. See qft_qqrh_map for the two model boundary points and gain.
   The first image is even in the pixel seed. Delay history begins there. */
QFT_WB_INLINE QftQqrhSample qft_wedge_evaluate(const QftQqrhMap *map,unsigned candidate,
                                               double x,double y,unsigned depth,unsigned observe) {
    QftQqrhSample out={0,0,0,0.,0.};
    double previous_x=0.,previous_y=0.;
    unsigned prior_branch=0;
    for (unsigned n=0;n<depth && n<16;++n) {
        double sx=x*x-y*y,sy=(2.*x)*y;
        unsigned branch=n&1u;
        if (candidate==QFT_BASE_WEDGE_GATE)
            branch=qft_qqrh_in_wedge(map,0,sx,sy)?0u:1u;
        QftWave k=map->constant[branch];
        double u=sx+k.re,v=sy+k.im;
        switch (candidate) {
        case QFT_BASE_WEDGE_CLOVER: {
            /* Multiply both shifted squares before adding the complex gain. */
            QftWave a=map->constant[0],b=map->constant[1];
            double ar=sx+a.re,ai=sy+a.im,br=sx+b.re,bi=sy+b.im;
            u=ar*br-ai*bi+map->gain.re; v=ar*bi+ai*br+map->gain.im;
            break;
        }
        case QFT_BASE_WEDGE_MIRROR: v=k.im-sy; break;
        case QFT_BASE_WEDGE_ECHO:
            u-=.4375*previous_x; v-=.4375*previous_y;
            if (n) { previous_x=x; previous_y=y; }
            break;
        case QFT_BASE_WEDGE_FOLD: v=QFT_WB_ABS(sy)-k.im; break;
        default: break;
        }
        out.steps=n+1;
        out.last2=u*u+v*v;
        if (observe==QFT_QQRH_ROOT || observe==QFT_QQRH_WEDGE) {
            unsigned next=1u-branch;
            if (candidate==QFT_BASE_WEDGE_GATE)
                next=qft_qqrh_in_wedge(map,0,u*u-v*v,2.*u*v)?0u:1u;
            double dx=u*map->inverse_gain.re-v*map->inverse_gain.im;
            double im=u*map->inverse_gain.im+v*map->inverse_gain.re;
            if (observe==QFT_QQRH_WEDGE)
                out.visits+=qft_qqrh_in_wedge(map,next,dx+map->cutoff[next],im);
            else {
                double dy=QFT_WB_ABS(im)-map->root_im[next];
                double d2=dx*dx+dy*dy;
                if (n==0 || d2<out.closest2) out.closest2=d2;
            }
        } else if (observe==QFT_WEDGE_RETURN && n) {
            double dx=u-x,dy=v-y,d2=dx*dx+dy*dy;
            if (n==1 || d2<out.closest2) out.closest2=d2;
        } else if (observe==QFT_WEDGE_SWITCHES && n) {
            out.visits+=branch!=prior_branch;
        }
        if (out.last2>16.) { out.escaped=1; break; }
        prior_branch=branch;
        x=u; y=v;
    }
    return out;
}

#undef QFT_WB_INLINE
#undef QFT_WB_ABS
#endif
