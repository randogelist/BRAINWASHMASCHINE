#ifndef QFT_BAKER_H
#define QFT_BAKER_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_BK_INLINE static __attribute__((device,always_inline)) inline
#define QFT_BK_FLOOR(x) __builtin_floor(x)
#else
#include <math.h>
#define QFT_BK_INLINE static inline
#define QFT_BK_FLOOR(x) floor(x)
#endif

enum { QFT_BAKER_SURVIVAL,QFT_BAKER_BALANCE,QFT_BAKER_ITINERARY };
typedef struct {
    double left,right_start,inverse_left,inverse_right,inverse_hole;
    double cosine,sine,bend_x,bend_y;
} QftBakerMap;
typedef struct { double x,y; } QftBakerPoint;
typedef struct { unsigned survived,word; double position; } QftBakerLeg;

#ifndef __HIP_DEVICE_COMPILE__
/* The strip widths L,R and the middle opening 1-L-R stay positive
   throughout both shape rails and the complex time disk. */
static inline QftBakerMap qft_baker_map(double linear,double quadratic,double c,double s,double tr,double ti) {
    double left=.34+.055*linear+.038*tr+.018*ti;
    double right=.335+.055*quadratic-.027*tr+.038*ti;
    double start=1.-right;
    return (QftBakerMap){left,start,1./left,1./(1.-start),1./(start-left),
                         c,s,1.05+.28*tr-.10*ti,-.78+.22*ti};
}
#endif

QFT_BK_INLINE double qft_baker_wrap(double t) {
    double f=t-QFT_BK_FLOOR(t);
    return f<1. ? f : 0x1.fffffffffffffp-1;
}

/* On the torus a horizontal shear followed by a vertical shear is
   invertible and preserves area. This periodic cubic is C1 at the seam.
   Coordinates here are turns on a unit square. */
QFT_BK_INLINE double qft_baker_curve(double t) {
    double u=t-.5;
    return u*(1.-4.*u*u);
}

QFT_BK_INLINE QftBakerPoint qft_baker_chart(const QftBakerMap *m,double x,double y) {
    double u=.5+(m->cosine*x-m->sine*y)/6.;
    double v=qft_baker_wrap(.5+(m->sine*x+m->cosine*y)/6.);
    u=qft_baker_wrap(u+m->bend_x*qft_baker_curve(v));
    v=qft_baker_wrap(v+m->bend_y*qft_baker_curve(u));
    return (QftBakerPoint){u,v};
}

/* A strip I=[o,o+w) maps to a horizontal strip by
   B(u,v)=((u-o)/w,o+w*v). Its Jacobian determinant is one.
   B^-1 is the same formula after interchanging coordinates. A forward
   survivor therefore only tests u, and a past survivor only tests v. */
QFT_BK_INLINE QftBakerLeg qft_baker_leg(const QftBakerMap *m,double t,unsigned depth) {
    QftBakerLeg leg={0,0,t};
    while(leg.survived<depth && leg.survived<16) {
        unsigned digit;
        if(t<m->left) {
            digit=0; t*=m->inverse_left;
        } else if(t>=m->right_start) {
            digit=1; t=(t-m->right_start)*m->inverse_right;
        } else {
            leg.position=(t-m->left)*m->inverse_hole;
            return leg;
        }
        /* The last representable point in a half-open strip can round
           to the upper endpoint when multiplied by its reciprocal. */
        if(t>=1.) t=0x1.fffffffffffffp-1;
        leg.word=2u*leg.word+digit;
        ++leg.survived;
    }
    leg.position=t;
    return leg;
}

#undef QFT_BK_INLINE
#undef QFT_BK_FLOOR
#endif
