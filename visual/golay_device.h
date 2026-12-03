#ifndef QFT_GOLAY_DEVICE_H
#define QFT_GOLAY_DEVICE_H

#include "qft_golay.h"

static __attribute__((device)) inline Ink qft_golay_cached_pixel(const QftGolayMap *map,QftGolayAxis x,
                                                                 QftGolayAxis y,unsigned view,float gain) {
    (void)map;
    QftGolayReadout r=qft_golay_readout(x,y);
    const Ink ink={.028f,.039f,.095f},cobalt={.12f,.29f,.65f},ice={.56f,.92f,.88f};
    const Ink saffron={.98f,.58f,.24f},pearl={1.f,.94f,.78f};
    float contrast=.48f+.52f*gain;
    if (view==QFT_GOLAY_OVERLAP) {
        float v=(float)r.overlap;
        v=v<0.f ? 0.f : v>1.f ? 1.f : v;
        v=(contrast*v)/(1.f-v+contrast*v);
        if (v<.32f) return mix_ink(ink,cobalt,v/.32f);
        if (v<.68f) return mix_ink(cobalt,ice,(v-.32f)/.36f);
        if (v<.90f) return mix_ink(ice,saffron,(v-.68f)/.22f);
        return mix_ink(saffron,pearl,(v-.90f)/.10f);
    }
    float re=(float)r.split,im=(float)r.quadrature;
    if (view==QFT_GOLAY_SPLIT) {
        float amount=__builtin_fabsf(re)*contrast;
        float magnitude=amount/(.35f+amount);
        Ink flank=re<0.f ? (Ink){.27f,.32f,.92f} : (Ink){.95f,.30f,.24f};
        return mix_ink(pearl,flank,magnitude);
    }
    /* Quadrature phase is undefined at zero visibility; those pixels fade
       to ink. The two components directly select opposing color tints. */
    float power=re*re+im*im;
    float light=contrast*power/(.16f+contrast*power);
    Ink direction={.55f+.40f*re,.49f+.40f*im,.54f-.30f*re-.34f*im};
    return mix_ink(ink,direction,light);
}

static __attribute__((device)) inline Ink qft_golay_pixel(const QftGolayMap *map,double seed_x,double seed_y,
                                                          unsigned depth,unsigned view,float gain) {
    QftGolayAxis x=qft_golay_axis(map,0,seed_x,depth);
    QftGolayAxis y=qft_golay_axis(map,1,seed_y,depth);
    return qft_golay_cached_pixel(map,x,y,view,gain);
}

extern "C" __attribute__((global))
void qft_prepare_golay(unsigned w,unsigned h,unsigned depth,QftGolayMap map,QftGolayAxis *axes) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned side=w<h?w:h;
    if (i<w) {
        double seed=(6.*(i+.5-.5*w))/side;
        axes[i]=qft_golay_axis(&map,0,seed,depth);
    }
    if (i<h) {
        double seed=(6.*(i+.5-.5*h))/side;
        axes[w+i]=qft_golay_axis(&map,1,seed,depth);
    }
}
#endif
