#ifndef QFT_ADMISSION_SHELL_H
#define QFT_ADMISSION_SHELL_H

#include "qft_talbot.h"

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_SHELL_INLINE static __attribute__((device,always_inline)) inline
#else
#define QFT_SHELL_INLINE static inline
#endif

enum { QFT_SHELL_ADMISSION, QFT_SHELL_HANDOFF, QFT_SHELL_CUTOFF };
typedef struct {
    double scale, warp, freq_p, freq_q, amp[16];
} QftAdmissionShellMap;

typedef struct {
    double rho0, rho1;
    unsigned cutoff;  /* 0 = base pair fails; depth+1 = a witness survives. */
} QftAdmissionShellSample;

/* CriticalTransfer's unit torus convention is Lambda e_k=2*pi*|k| e_k.
   In normalized volume, cos(2*pi*k*X1)e2 / sqrt(pi*k) and the analogous
   sine are orthonormal in Hdot^(1/2). Each seed below is a real finite
   sum of these fields. (u.grad)h=0 for every such pair, so the exact heat
   paths E a and E a_star satisfy F(E a_star)=E a_star and DF(E a_star)
   acts as identity on E(a-a_star). Let B=||Q||>0 in the homogeneous graph
   metric and measure amplitudes in units R=1/(4B). With ||E b||_X=||b||_H,
   the heat path v=E(R e) for the first cosine basis vector e has norm R.
   Thus ||2Q(v,.)||<=1/2, ||DF(v)^(-1)||<=2 by the Neumann series, and
   beta_v=||DF(v)^(-1) Q||<=2B. In R units the first squared score is the
   true gamma_0^2. The second is 4||a-e||^2, a sufficient upper bound on
   gamma_v^2. Failure of either strict test only describes that certificate.

   Sources (attack-on-stokes, c5ed3080): B-Tier-Major/GGH.txt (gamma,
   beta and heat trace isometry), B-Tier-Major-Major/T3_CriticalTransfer.txt
   (Fourier normalization). R remains symbolic until B has been calibrated. */
#ifndef __HIP_DEVICE_COMPILE__
static inline QftAdmissionShellMap qft_admission_shell_map(double linear,double quadratic,double c,
                                                           double s,double tr,double ti) {
    QftAdmissionShellMap m={0};
    double u=c*tr-s*ti,v=s*tr+c*ti;
    double drive[4]={u,v,-u,-v};
    m.scale=.455+.08*(linear-1.);
    m.warp=.20+.105*s+.06*v;
    m.freq_p=.78+.12*c+.08*u;
    m.freq_q=.66+.09*s-.065*v;
    double decay=.905+.030*(quadratic-1.);
    double amplitude=.91+.24*(quadratic-1.);
    for (unsigned j=0;j<16;++j) {
        m.amp[j]=amplitude*(.94+.34*drive[j&3u]);
        amplitude*=decay;
    }
    return m;
}
#endif

/* p,q are the two signed k=1 Hilbert coordinates. Each consecutive mode
   k=j+1, 1<=j<=depth, adds the coefficient amp[j-1]*sin(jP)*sin(jQ).
   The chart folds solely in coefficient space. Time redistributes amplitudes
   among four residue classes of modes. It is a seed loop, not PDE time.
   This real sine recurrence keeps every accumulated energy nonnegative. */
QFT_SHELL_INLINE QftAdmissionShellSample qft_admission_shell_evaluate(const QftAdmissionShellMap *m,
                                                                      double p,double q,unsigned depth) {
    if (depth>16u) depth=16u;
    double q2=q*q;
    double base0=p*p+q2,base1=(p-1.)*(p-1.)+q2;
    unsigned cutoff=base0>=1. && base1>=.25 ? 0u : depth+1u;
    QftWave a=qft_talbot_unit(m->freq_p*(p+m->warp*q*q));
    QftWave b=qft_talbot_unit(m->freq_q*q*(1.+m->warp*(p-.5)));
    double px=a.im,qy=b.im,prev_p=0.,prev_q=0.;
    double twice_p=2.*a.re,twice_q=2.*b.re;
    double tail=0.;
    for (unsigned j=0;j<depth;++j) {
        double coeff=m->amp[j]*px*qy;
        tail+=coeff*coeff;
        if (cutoff==depth+1u && base0+tail>=1. && base1+tail>=.25) cutoff=j+1u;
        double next_p=twice_p*px-prev_p,next_q=twice_q*qy-prev_q;
        prev_p=px; px=next_p;
        prev_q=qy; qy=next_q;
    }
    return (QftAdmissionShellSample){base0+tail,4.*(base1+tail),cutoff};
}

/* Project a nonzero datum to b=a/||a||. Then ||b||=1 exactly by construction
   and ||b-e||^2=2-2p/||a||. To guarantee ||b-e||^2<1/4, use these
   two comparisons, including equality, without a square root. */
QFT_SHELL_INLINE int qft_admission_shell_handoff(double p,double rho0) {
    return rho0>0. && p>0. && 64.*p*p>49.*rho0;
}

#undef QFT_SHELL_INLINE
#endif
