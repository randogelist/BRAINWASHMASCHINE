#ifndef QFT_TWIST_H
#define QFT_TWIST_H

#include "qft_field.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_T_INLINE static __attribute__((device,always_inline)) inline
#define QFT_T_ABS(x) __builtin_fabs(x)
#define QFT_T_TRUNC(x) __builtin_trunc(x)
#else
#define QFT_T_INLINE static inline
#define QFT_T_ABS(x) fabs(x)
#define QFT_T_TRUNC(x) trunc(x)
#endif

enum { QFT_T_WINDING, QFT_T_STRETCH, QFT_T_RETURN, QFT_T_ALL };
typedef struct {
    double wind_x,wind_y,stretch2,return2;
    unsigned return_step;
    int valid;
} QftTwistSample;

/* R/(2Z). Keep either representative at the seam to preserve odd symmetry.
   The shear and its first derivative agree at -1 and +1. */
QFT_T_INLINE double qft_twist_period(double t) {
    double s=t-2.*QFT_T_TRUNC(.5*t);
    return s>1.?s-2.:s< -1.?s+2.:s;
}

QFT_T_INLINE double qft_twist_cross(double t) {
    return t>1.?2.:t< -1.?-2.:0.;
}

/* H(x,y)=(x+A*f(y)*(1-2*lambda*|y|),y), V(x,y)=(x,y+B*f(x)),
   f(t)=t*(1-|t|). For lambda>1/2, H reverses beyond |y|=1/(2*lambda).
   Each shear has determinant one, as does V o H. All orbits stay on the
   torus. The lifted displacement measures winding in units of one period.
   The derivative propagates the initial horizontal unit tangent exactly
   by the chain rule. Returns use the shortest toroidal distance to the seed. */
QFT_T_INLINE QftTwistSample qft_twist_observe(const QftFieldMap *map,double x,double y,int depth,
                                             double c,double s,unsigned view) {
    QftTwistSample out={0};
    /* Each kick is bounded by |gain|/4, so a coordinate crosses at most one
       seam per step throughout this domain. Rotate before reducing modulo 2. */
    if (!map || !(QFT_T_ABS(map->c.re)<=8.) || !(QFT_T_ABS(map->c.im)<=8.) ||
        !(map->a>=0. && map->a<=1.) ||
        !(QFT_T_ABS(c*c+s*s-1.)<=0x1p-49) || depth<0 || depth>16 || view>QFT_T_ALL) return out;
    x*=.3125;y*=.3125;
    double x0=qft_twist_period(x*c+y*s),y0=qft_twist_period(y*c-x*s);
    if (!(QFT_T_ABS(x0)<=1.) || !(QFT_T_ABS(y0)<=1.)) return out;
    out.valid=1;
    double u=x0,v=y0,deck_x=0.,deck_y=0.,du=1.,dv=0.;
    double reversal=2.*map->a;
    /* With r=|y|, the horizontal slope is 1+r*(-2-4*lambda+6*lambda*r).
       It interpolates between 1-2*r and 1-6*r+6*r*r; both stay in [-1,1]. */
    double slope_linear=-2.-2.*reversal,slope_quadratic=3.*reversal;
    double closest=3.; /* Every squared toroidal distance is at most 2. */
    for (int k=1;k<=depth;++k) {
        double av=QFT_T_ABS(v);
        double kick=v*(1.-av)*(1.-reversal*av);
        double h=u+map->c.re*kick,cross_x=qft_twist_cross(h);
        u=h-cross_x;
        double au=QFT_T_ABS(u);
        double j=v+map->c.im*(u*(1.-au)),cross_y=qft_twist_cross(j);
        v=j-cross_y;
        if (view==QFT_T_WINDING || view==QFT_T_ALL) {
            deck_x+=cross_x;deck_y+=cross_y;
        }
        if (view==QFT_T_STRETCH || view==QFT_T_ALL) {
            double slope=1.+av*(slope_linear+slope_quadratic*av);
            du+=(map->c.re*slope)*dv;
            dv+=(map->c.im*(1.-2.*au))*du;
        }
        if (view==QFT_T_RETURN || view==QFT_T_ALL) {
            double dx=QFT_T_ABS(u-x0),dy=QFT_T_ABS(v-y0);
            if (dx>1.) dx=2.-dx;
            if (dy>1.) dy=2.-dy;
            double dist=dx*dx+dy*dy;
            if (dist<closest) {closest=dist;out.return_step=(unsigned)k;}
        }
    }
    out.wind_x=.5*((u-x0)+deck_x);
    out.wind_y=.5*((v-y0)+deck_y);
    out.stretch2=du*du+dv*dv;
    out.return2=out.return_step?closest:0.;
    return out;
}

#undef QFT_T_INLINE
#undef QFT_T_ABS
#undef QFT_T_TRUNC
#endif
