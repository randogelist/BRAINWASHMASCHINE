#ifndef QFT_DYNAMIC_SHEAR_H
#define QFT_DYNAMIC_SHEAR_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_DS_INLINE static __attribute__((device,always_inline)) inline
#define QFT_DS_FABS(x) __builtin_fabs(x)
#define QFT_DS_TRUNC(x) __builtin_trunc(x)
#else
#include <math.h>
#define QFT_DS_INLINE static inline
#define QFT_DS_FABS(x) fabs(x)
#define QFT_DS_TRUNC(x) trunc(x)
#endif

enum { QFT_DS_ROTOR, QFT_DS_VORTEX };
enum { QFT_DS_ROTOR_STRETCH, QFT_DS_ROTOR_RETURN, QFT_DS_ROTOR_TRANSPORT };
enum { QFT_DS_VORTEX_DYE, QFT_DS_VORTEX_EXCHANGE, QFT_DS_VORTEX_RETURN };

typedef struct {
    double drive[4], scale, separation, falloff;
    unsigned variant;
} QftDynamicShearMap;

typedef struct {
    double x,y,tx,ty,impulse,return2;
    unsigned return_step,left,right;
} QftDynamicShearSample;

#ifndef __HIP_DEVICE_COMPILE__
static inline QftDynamicShearMap qft_dynamic_shear_map(unsigned variant,double linear,double quadratic,
                                                        double c,double s,double tr,double ti) {
    QftDynamicShearMap m={0};
    double u=c*tr-s*ti,v=s*tr+c*ti;
    double phase[4]={c+.7*u,s+.7*v,-c-.7*u,-s-.7*v};
    m.variant=variant;
    if (variant==QFT_DS_ROTOR) {
        m.scale=.138+.018*linear;
        for (unsigned j=0;j<4;++j)
            m.drive[j]=(.90+.88*quadratic+(.22+.14*linear)*phase[j])*0x1.45f306dc9c883p-3;
    } else {
        m.scale=.48+.025*linear;
        m.separation=.56+.12*linear;
        m.falloff=1.48+.38*quadratic;
        for (unsigned j=0;j<4;++j) {
            double pulse=1.40+.68*quadratic+.40*phase[j];
            m.drive[j]=(j&1u) ? -pulse : pulse;
        }
    }
    return m;
}
#endif

/* A single wrap suffices for updated representatives in [-1.5,1.5).
   Fully reduce user coordinates once before entering the map. */
QFT_DS_INLINE double qft_ds_wrap(double a) {
    return a>=.5 ? a-1. : a<-.5 ? a+1. : a;
}

QFT_DS_INLINE double qft_ds_representative(double a) { return qft_ds_wrap(a-QFT_DS_TRUNC(a)); }

/* Fold the torus half-turn to [0,pi/2]; these Taylor tails are below
   2^-53. Exact axes handle fixed points and tangent signs at quarter turns. */
QFT_DS_INLINE double qft_ds_fold(double q) {
    double a=QFT_DS_FABS(q);
    return (a<.25 ? a : .5-a)*0x1.921fb54442d18p+2;
}

QFT_DS_INLINE double qft_ds_sine(double q,double z,double z2) {
    double s=1./51090942171709440000.;
    s=__builtin_fma(z2,s,-1./121645100408832000.);
    s=__builtin_fma(z2,s,1./355687428096000.);
    s=__builtin_fma(z2,s,-1./1307674368000.);
    s=__builtin_fma(z2,s,1./6227020800.);
    s=__builtin_fma(z2,s,-1./39916800.);
    s=__builtin_fma(z2,s,1./362880.);
    s=__builtin_fma(z2,s,-1./5040.);
    s=__builtin_fma(z2,s,1./120.);
    s=__builtin_fma(z2,s,-1./6.);
    s=__builtin_fma(z2,s,1.);
    s*=z;
    if (QFT_DS_FABS(q)==.25) s=1.;
    return q<0. ? -s : s;
}

QFT_DS_INLINE double qft_ds_cosine(double q,double z2) {
    double c=1./2432902008176640000.;
    c=__builtin_fma(z2,c,-1./6402373705728000.);
    c=__builtin_fma(z2,c,1./20922789888000.);
    c=__builtin_fma(z2,c,-1./87178291200.);
    c=__builtin_fma(z2,c,1./479001600.);
    c=__builtin_fma(z2,c,-1./3628800.);
    c=__builtin_fma(z2,c,1./40320.);
    c=__builtin_fma(z2,c,-1./720.);
    c=__builtin_fma(z2,c,1./24.);
    c=__builtin_fma(z2,c,-1./2.);
    c=__builtin_fma(z2,c,1.);
    double a=QFT_DS_FABS(q);
    return a==.25 ? 0. : a>.25 ? -c : c;
}

/* On (R/Z)^2 first kick momentum p by drive[n] sin(2pi q), then drift q by
   the new momentum. Each shear has determinant one. Tangent (0,1) measures
   sensitivity to initial momentum. Impulse is the net unwrapped change in
   p, including all deck crossings. Closest return uses the torus metric. */
QFT_DS_INLINE QftDynamicShearSample qft_ds_rotor(const QftDynamicShearMap *m,double x,double y,
                                                 unsigned depth,unsigned view) {
    QftDynamicShearSample out={0};
    double q0=qft_ds_representative(x),p0=qft_ds_representative(y);
    double q=q0,p=p0,tx=0.,ty=1.,impulse=0.,closest=1.;
    for (unsigned i=0;i<depth && i<16u;++i) {
        double g=m->drive[i&3u],z=qft_ds_fold(q),z2=z*z;
        double kick=g*qft_ds_sine(q,z,z2);
        if (view==QFT_DS_ROTOR_STRETCH) {
            ty+=(0x1.921fb54442d18p+2*g*qft_ds_cosine(q,z2))*tx;
            tx+=ty;
        }
        p=qft_ds_wrap(p+kick);
        q=qft_ds_wrap(q+p);
        if (view==QFT_DS_ROTOR_TRANSPORT) impulse+=kick;
        if (view==QFT_DS_ROTOR_RETURN) {
            double dx=qft_ds_wrap(q-q0),dy=qft_ds_wrap(p-p0);
            double distance=dx*dx+dy*dy;
            if (distance<closest) { closest=distance; out.return_step=i+1u; }
        }
    }
    out.x=q; out.y=p; out.tx=tx; out.ty=ty; out.impulse=impulse;
    out.return2=out.return_step?closest:0.;
    return out;
}

/* One blink rotates the displacement r about (center,0) through
   theta=2 atan(g/D), D=1+b|r|^2. The Cayley form uses one quotient.
   In polar variables the map is (radius, angle+theta(radius)); the area
   element r dr dtheta is invariant. Successive opposite-center blinks
   generally do not commute. Applying -g exactly reverses one blink. */
QFT_DS_INLINE void qft_ds_blink(double *x,double *y,double center,double g,double b) {
    double rx=*x-center,ry=*y,d=1.+b*(rx*rx+ry*ry);
    double f=(2.*g)/(d*d+g*g);
    *x-=f*(g*rx+d*ry);
    *y+=f*(d*rx-g*ry);
}

/* Store (x/h,y/h) between blinks. With r=x-center*h, the two
   Cayley arguments are D=h^2+b(r^2+y^2) and G=g*h^2. The real and
   imaginary parts of (D+iG)^2 rotate r+i y, while K=D^2+G^2 is the
   common positive denominator. Normalize the homogeneous triple by an
   exact power of two each step. No quotient appears in the recurrence. */
QFT_DS_INLINE QftDynamicShearSample qft_ds_vortex(const QftDynamicShearMap *m,double x,double y,
                                                  unsigned depth,unsigned view) {
    QftDynamicShearSample out={0};
    double x0=x,y0=y,h=1.,best=0.,best_h2=1.;
    for (unsigned i=0;i<depth && i<16u;++i) {
        double center=(i&1u)?m->separation:-m->separation;
        double r=__builtin_fma(-center,h,x),h2=h*h;
        double radius2=__builtin_fma(r,r,y*y);
        double d=__builtin_fma(m->falloff,radius2,h2),g=m->drive[i&3u]*h2;
        double g2=g*g,k=__builtin_fma(d,d,g2),a=__builtin_fma(d,d,-g2),b=(2.*g)*d;
        double next_h=k*h;
        double next_x=__builtin_fma(center,next_h,__builtin_fma(a,r,-b*y));
        double next_y=__builtin_fma(b,r,a*y);
        unsigned long long exponent;
        double scale;
        __builtin_memcpy(&exponent,&next_h,sizeof exponent);
        exponent=(2046ull-(exponent>>52))<<52;
        __builtin_memcpy(&scale,&exponent,sizeof scale);
        h=next_h*scale; x=next_x*scale; y=next_y*scale;
        if (view==QFT_DS_VORTEX_EXCHANGE) {
            /* The two core disks are disjoint; on either half plane,
               the strict disk inequality reduces to x²+y² < 2 c h |x|. */
            if (__builtin_fma(x,x,y*y)<(2.*m->separation*h)*QFT_DS_FABS(x)) {
                out.left+=x<0.; out.right+=x>=0.;
            }
        }
        if (view==QFT_DS_VORTEX_RETURN) {
            double dx=__builtin_fma(-x0,h,x),dy=__builtin_fma(-y0,h,y);
            double distance=__builtin_fma(dx,dx,dy*dy),den=h*h;
            if (!i || distance*best_h2<best*den) {
                best=distance; best_h2=den; out.return_step=i+1u;
            }
        }
    }
    double inverse=1./h;
    out.x=x*inverse; out.y=y*inverse; out.return2=best/best_h2;
    return out;
}

#undef QFT_DS_INLINE
#undef QFT_DS_FABS
#undef QFT_DS_TRUNC
#endif
