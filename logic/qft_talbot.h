#ifndef QFT_TALBOT_H
#define QFT_TALBOT_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_D_INLINE static __attribute__((device,always_inline)) inline
#define QFT_D_ABS(x) __builtin_fabs(x)
#define QFT_D_TRUNC(x) __builtin_trunc(x)
#else
#include <math.h>
#define QFT_D_INLINE static inline
#define QFT_D_ABS(x) fabs(x)
#define QFT_D_TRUNC(x) trunc(x)
#endif

enum {QFT_D_INTENSITY,QFT_D_PHASE,QFT_D_CURRENT};
typedef struct { double re,im; } QftWave;
typedef struct { QftWave axis,diagonal; } QftTalbotBand;
typedef struct {
    double zoom,weight_x,weight_y;
    QftTalbotBand bands[16];
} QftTalbotMap;
typedef struct { QftWave wave,dx,dy; } QftTalbotSample;

/* exp(i*2*pi*turn), reduced to [-pi/4,pi/4] about an exact quadrant.
   The initial trigonometric polynomials have truncation error below 2^-55.
   On quarter turns the result is an exact signed unit axis. */
QFT_D_INLINE QftWave qft_talbot_unit(double turn) {
    double m=QFT_D_ABS(turn);
    m-=QFT_D_TRUNC(m);
    unsigned q=(unsigned)(4.*m+.5);
    double x=(m-.25*(double)q)*0x1.921fb54442d18p+2;
    double z=x*x;
    double c=1.+z*(-1./2.+z*(1./24.+z*(-1./720.+z*(1./40320.+z*(-1./3628800.+
             z*(1./479001600.+z*(-1./87178291200.+z/20922789888000.)))))));
    double s=x*(1.+z*(-1./6.+z*(1./120.+z*(-1./5040.+z*(1./362880.+z*(-1./39916800.+
               z*(1./6227020800.+z*(-1./1307674368000.+z/355687428096000.))))))));
    QftWave u;
    switch (q&3u) {
    case 0:u=(QftWave){c,s};break;
    case 1:u=(QftWave){-s,c};break;
    case 2:u=(QftWave){-c,-s};break;
    default:u=(QftWave){s,-c};break;
    }
    if (turn<0.) u.im=-u.im;
    return u;
}

QFT_D_INLINE QftWave qft_talbot_double(QftWave p) {
    return (QftWave){p.re*p.re-p.im*p.im,(2.*p.re)*p.im};
}

#ifndef __HIP_DEVICE_COMPILE__
/* Coefficients are prepared once per native frame. Exact modulus reduction
   of binary turns reanchors every fourth octave, bounding angular drift
   before raising the temporal phase to k^2 (up to 4^15). */
static inline QftTalbotMap qft_talbot_map(double linear,double quadratic,double c,double s,double turn) {
    QftTalbotMap map={0};
    map.zoom=.25+.09375*(linear-1.);
    map.weight_x=.875+.25*s;
    map.weight_y=.6875+.25*c;
    double diagonal=-.8125+.1875*s;
    double weight=1.,decay=.46875+.09375*(quadratic-1.);
    double t=turn-trunc(turn);
    QftWave axis={1.,0.};
    for (unsigned j=0;j<16;++j) {
        if (!(j&3u)) axis=qft_talbot_unit(-t);
        QftWave diagonal_phase=qft_talbot_double(axis);
        map.bands[j].axis=(QftWave){weight*axis.re,weight*axis.im};
        map.bands[j].diagonal=(QftWave){(diagonal*weight)*diagonal_phase.re,(diagonal*weight)*diagonal_phase.im};
        axis=qft_talbot_double(diagonal_phase);
        t*=4.;t-=trunc(t);
        weight*=decay;
    }
    return map;
}
#endif

/* DC and two standing axial modes (|k|^2=k^2), plus the two diagonals
   cos(kx)cos(ky) (|k|^2=2k^2). x and y supplied here are turns. Different
   time phases act on each frequency while the sample coordinates stay fixed.
   Spatial doubling spans at most fifteen steps (angular error O(2^15*eps)). */
QFT_D_INLINE QftTalbotSample qft_talbot_evaluate(const QftTalbotMap *map,double x,double y,
                                                unsigned depth,int gradient) {
    QftTalbotSample out={{.4375,0.},{0.,0.},{0.,0.}};
    if (!map || depth>16) return (QftTalbotSample){0};
    QftWave px=qft_talbot_unit(x),py=qft_talbot_unit(y);
    double k=1.;
    for (unsigned j=0;j<depth;++j) {
        QftTalbotBand band=map->bands[j];
        double axial=map->weight_x*px.re+map->weight_y*py.re;
        double diagonal=px.re*py.re;
        out.wave.re+=band.axis.re*axial+band.diagonal.re*diagonal;
        out.wave.im+=band.axis.im*axial+band.diagonal.im*diagonal;
        if (gradient) {
            double sx=-k*px.im,sy=-k*py.im;
            out.dx.re+=sx*(band.axis.re*map->weight_x+band.diagonal.re*py.re);
            out.dx.im+=sx*(band.axis.im*map->weight_x+band.diagonal.im*py.re);
            out.dy.re+=sy*(band.axis.re*map->weight_y+band.diagonal.re*px.re);
            out.dy.im+=sy*(band.axis.im*map->weight_y+band.diagonal.im*px.re);
        }
        px=qft_talbot_double(px);py=qft_talbot_double(py);k*=2.;
    }
    return out;
}

#undef QFT_D_INLINE
#undef QFT_D_ABS
#undef QFT_D_TRUNC
#endif
