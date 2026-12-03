#ifndef QFT_ADMISSION_SHELL_DEVICE_H
#define QFT_ADMISSION_SHELL_DEVICE_H

#include "qft_admission_shell.h"

static __attribute__((device)) inline Ink qft_admission_shell_pixel(const QftAdmissionShellMap *map,
                               double x,double y,unsigned depth,unsigned view,float gain) {
    double p=.5+map->scale*x,q=map->scale*y;
    QftAdmissionShellSample s=qft_admission_shell_evaluate(map,p,q,depth);
    const Ink dark={.026f,.037f,.072f},lagoon={.092f,.64f,.68f};
    const Ink ochre={.94f,.48f,.19f},pearl={1.f,.92f,.72f};
    float contrast=.48f+.60f*gain;
    int a=s.rho0<1.,b=s.rho1<1.;
    if (view==QFT_SHELL_HANDOFF) {
        if (s.rho0==0.) return dark;
        float direction=(float)((p<0.?-1.:1.)*p*p/s.rho0);
        float offset=direction-.765625f;
        float distance=__builtin_fabsf(offset);
        float rim=.014f/(.014f+distance);
        int handed=qft_admission_shell_handoff(p,s.rho0);
        Ink field=handed ? mix_ink(lagoon,(Ink){.76f,.99f,.63f},distance)
                         : mix_ink((Ink){.43f,.18f,.39f},dark,distance/(.27f+distance));
        return mix_ink(field,pearl,rim*contrast/(.28f+rim*contrast));
    }
    float d0=(float)__builtin_fabs(1.-s.rho0),d1=(float)__builtin_fabs(1.-s.rho1);
    float d=d0<d1 ? d0 : d1;
    float rim=.012f/(.012f+d);
    if (view==QFT_SHELL_CUTOFF) {
        if (s.cutoff==depth+1u) {
            Ink survivor=a&&b ? pearl : a ? lagoon : ochre;
            return mix_ink(dark,survivor,.62f+.32f*rim);
        }
        if (!s.cutoff) return mix_ink(dark,(Ink){.20f,.22f,.33f},rim);
        const Ink bands[5]={{.40f,.25f,.59f},{.79f,.34f,.39f},{.91f,.64f,.33f},
                            {.32f,.74f,.60f},{.18f,.46f,.71f}};
        float late=(float)s.cutoff/(float)depth;
        return mix_ink(dark,bands[(s.cutoff-1u)%5u],(.48f+.45f*late)*contrast/
                                                        (.24f+.76f*contrast));
    }
    Ink field=a&&b ? (Ink){.65f,.82f,.62f} : a ? lagoon : b ? ochre : (Ink){.13f,.13f,.23f};
    float body=a||b ? .63f+.24f*d/(.24f+d) : .20f+.53f/(1.f+3.f*d);
    return mix_ink(mix_ink(dark,field,body),pearl,.92f*contrast*rim/(.32f+contrast*rim));
}
#endif
