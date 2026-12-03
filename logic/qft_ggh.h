#ifndef QFT_GGH_H
#define QFT_GGH_H

/* The existing turn polynomial and angle-doubling arithmetic are shared with
   the Talbot evaluator. Frequencies here are spatial cycles on the unit torus. */
#include "qft_talbot.h"
#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_GGH_INLINE static __attribute__((device,always_inline)) inline
#else
#define QFT_GGH_INLINE static inline
#endif

enum { QFT_GGH_DENSITY, QFT_GGH_HELICITY, QFT_GGH_ENSTROPHY };
enum { QFT_GGH_BANDS=16 };
typedef struct { double value,critical,derivative; } QftGghAxis;
typedef struct {
    unsigned depth;
    double zoom,z_offset,helicity_scale,enstrophy_scale;
    double root_lambda[QFT_GGH_BANDS],lambda[QFT_GGH_BANDS];
    QftWave coefficient[3][QFT_GGH_BANDS];
} QftGghMap;

#ifndef __HIP_DEVICE_COMPILE__
/* All calls have a finite positive argument. Normalize by powers of four,
   then use Newton arithmetic on [1,4). Used only when preparing the map. */
static inline double qft_ggh_sqrt(double value) {
    if (value==0.) return 0.;
    double scale=1.;
    while (value>=4.) { value*=.25; scale*=2.; }
    while (value<1.) { value*=4.; scale*=.5; }
    double root=1.5;
    for (unsigned j=0;j<6;++j) root=.5*(root+value/root);
    return scale*root;
}

/* u=(A(y),B(z),C(x)); coefficient axes are x:C, y:A, z:B. lambda is
   the eigenvalue of |grad|, 2*pi*2^j. For orthogonal real harmonics
   sum(lambda_j*|coefficient_aj|^2/2) is the homogeneous H^(1/2) norm
   squared. The common normalization makes that global scalar one.
   At the GGH zero reference the physical gauge is 4*beta_0*||a||.
   This family uses normalized seed units; there is no fitted beta_0.

   linear/quadratic are the native [0,2] gains, (c,s) is the phase rail
   and (tr,ti) the complex-time displacement on the unit disk. */
static inline QftGghMap qft_ggh_map(unsigned depth,double linear,double quadratic,double c,double s,
                                    double tr,double ti) {
    const double tau=0x1.921fb54442d18p+2;
    QftGghMap map={0};
    map.depth=depth<1 ? 1 : depth>QFT_GGH_BANDS ? QFT_GGH_BANDS : depth;
    map.zoom=.15+.20*linear;
    map.z_offset=.15625+.24*s+.12*c;
    const double decay=.56+.12*quadratic;
    double energy=0.,speed_energy=0.,curl_energy=0.;
    double shell_weight=1.,lambda=tau;
    for (unsigned j=0;j<map.depth;++j) {
        QftWave rail=qft_talbot_unit(.3125*j+.0625);
        double flow=tr*rail.re+ti*rail.im;
        double cross=ti*rail.re-tr*rail.im;
        double envelope=.83+.30*flow;
        double band_energy=shell_weight*envelope*envelope;
        double amplitude=qft_ggh_sqrt(2.*band_energy/lambda);
        QftWave azimuth=qft_talbot_unit(.111+.1875*j+.145*flow+.052*cross);
        QftWave latitude=qft_talbot_unit(.095+.375*j+.116*cross-.043*flow);
        double direction[3]={azimuth.re*latitude.re,azimuth.im*latitude.re,latitude.im};
        for (unsigned axis=0;axis<3;++axis) {
            double shift=.053+axis*.163+j*(.106+axis*.071)+.019*j*j;
            QftWave phase=qft_talbot_unit(shift);
            double signed_amplitude=amplitude*direction[axis];
            map.coefficient[axis][j]=(QftWave){signed_amplitude*phase.re,signed_amplitude*phase.im};
        }
        energy+=band_energy;
        speed_energy+=band_energy/lambda;
        curl_energy+=band_energy*lambda;
        map.lambda[j]=lambda;
        map.root_lambda[j]=qft_ggh_sqrt(lambda);
        shell_weight*=decay;
        lambda*=2.;
    }
    double norm=qft_ggh_sqrt(energy);
    for (unsigned axis=0;axis<3;++axis)
        for (unsigned j=0;j<map.depth;++j) {
            map.coefficient[axis][j].re/=norm;
            map.coefficient[axis][j].im/=norm;
        }
    map.enstrophy_scale=curl_energy/energy;
    map.helicity_scale=qft_ggh_sqrt(speed_energy*curl_energy)/energy;
    return map;
}
#endif

/* value is the shear component, critical is Lambda^(1/2) on that
   component, and derivative is d/dturn. There are no temporal steps. */
QFT_GGH_INLINE QftGghAxis qft_ggh_axis(const QftGghMap *map,unsigned axis,double turn) {
    QftGghAxis out={0.,0.,0.};
    QftWave unit=qft_talbot_unit(turn);
    for (unsigned j=0;j<map->depth;++j) {
        QftWave coefficient=map->coefficient[axis][j];
        double value=coefficient.re*unit.re+coefficient.im*unit.im;
        out.value+=value;
        out.critical+=map->root_lambda[j]*value;
        out.derivative+=map->lambda[j]*(coefficient.im*unit.re-coefficient.re*unit.im);
        unit=qft_talbot_double(unit);
    }
    return out;
}

/* Arguments are coordinate axes, so u=(y.value,z.value,x.value) and
   curl u=(-z.derivative,-x.derivative,-y.derivative) in physical order. */
QFT_GGH_INLINE double qft_ggh_observe(unsigned view,QftGghAxis x,QftGghAxis y,QftGghAxis z) {
    if (view==QFT_GGH_DENSITY) return x.critical*x.critical+y.critical*y.critical+z.critical*z.critical;
    if (view==QFT_GGH_HELICITY) return -(y.value*z.derivative+z.value*x.derivative+x.value*y.derivative);
    return x.derivative*x.derivative+y.derivative*y.derivative+z.derivative*z.derivative;
}

#undef QFT_GGH_INLINE
#endif
