#ifndef QFT_DYNAMIC_SHEAR_DEVICE_H
#define QFT_DYNAMIC_SHEAR_DEVICE_H

#include "qft_dynamic_shear.h"

static __attribute__((device)) inline Ink qft_ds_return_color(const QftDynamicShearSample *s,
                                                              float width,float contrast) {
    const Ink night={.037f,.043f,.10f};
    const Ink periods[4]={{.99f,.64f,.30f},{.30f,.82f,.83f},{.69f,.50f,.89f},{.92f,.40f,.48f}};
    if (!s->return_step) return night;
    float near=width/(width+(float)s->return2);
    return mix_ink(night,periods[(s->return_step-1u)&3u],
                   (.10f+.86f*near)*contrast/(.32f+.68f*contrast));
}

static __attribute__((device)) inline Ink qft_ds_rotor_color(QftDynamicShearSample r,unsigned view,float contrast) {
    const Ink night={.032f,.037f,.085f},chalk={.98f,.90f,.69f};
    if (view==QFT_DS_ROTOR_RETURN) return qft_ds_return_color(&r,.0045f,contrast);
    if (view==QFT_DS_ROTOR_TRANSPORT) {
        float impulse=(float)r.impulse,mag=__builtin_fabsf(impulse)*contrast;
        Ink sign=impulse<0.f ? (Ink){.22f,.47f,.88f} : (Ink){.95f,.40f,.27f};
        return mix_ink(chalk,sign,mag/(.055f+mag));
    }
    float e=(float)(r.tx*r.tx+r.ty*r.ty)*contrast;
    float stretch=.31f*e/(1.f+e)+.32f*e/(24.f+e)+.23f*e/(512.f+e)+.14f*e/(16384.f+e);
    Ink flank=r.tx<0. ? (Ink){.86f,.36f,.42f} : (Ink){.14f,.70f,.75f};
    if (stretch<.60f) return mix_ink(night,flank,stretch/.60f);
    return mix_ink(flank,chalk,(stretch-.60f)/.40f);
}

static __attribute__((device)) inline Ink qft_dynamic_shear_pixel(const QftDynamicShearMap *m,
                                    double x,double y,unsigned depth,unsigned view,float gain) {
    const Ink night={.032f,.037f,.085f},chalk={.98f,.90f,.69f};
    float contrast=.55f+.48f*gain;
    x*=m->scale; y*=m->scale;
    if (m->variant==QFT_DS_ROTOR) return qft_ds_rotor_color(qft_ds_rotor(m,x,y,depth,view),view,contrast);
    QftDynamicShearSample r=qft_ds_vortex(m,x,y,depth,view);
    if (view==QFT_DS_VORTEX_RETURN) return qft_ds_return_color(&r,.014f,contrast);
    if (view==QFT_DS_VORTEX_EXCHANGE) {
        unsigned visits=r.left+r.right;
        if (!visits) return night;
        float balance=(float)r.right/(float)visits;
        float residence=(float)visits/(float)depth;
        Ink core=mix_ink((Ink){.20f,.64f,.90f},(Ink){.95f,.38f,.26f},balance);
        return mix_ink(night,core,(.28f+.70f*residence)*contrast/(.30f+.70f*contrast));
    }
    /* Pull back two families of dye stripes through the composed forward
       map. The two stripe coordinates live at the endpoint of each orbit. */
    float broad=(float)(2.*__builtin_fabs(qft_ds_representative(.72*r.x+.16*r.y)));
    float fine=(float)(2.*__builtin_fabs(qft_ds_representative(2.35*r.x-.47*r.y)));
    Ink silk=mix_ink((Ink){.055f,.14f,.27f},(Ink){.22f,.74f,.79f},broad);
    float seam=.048f/(.048f+fine*fine);
    return mix_ink(silk,chalk,seam*contrast/(.28f+.72f*contrast));
}
#endif
