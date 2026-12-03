#ifndef QFT_PACKING_DEVICE_H
#define QFT_PACKING_DEVICE_H
#include "qft_packing.h"

static __attribute__((device)) inline Ink qft_packing_pixel(const QftPackingMap *map,double x,double y,
                                                            unsigned depth,unsigned view,float gain) {
    QftPackingSample p=qft_packing_evaluate(map,x,y,depth);
    const Ink night={.032f,.070f,.115f},blue={.105f,.30f,.46f},sea={.080f,.59f,.62f};
    const Ink cream={.98f,.90f,.67f},clay={.81f,.31f,.20f},rose={.62f,.24f,.40f};
    const Ink paper={.90f,.87f,.76f},green={.20f,.46f,.34f};
    if (p.kind==QFT_PACKING_OUTSIDE) return night;
    if (p.kind==QFT_PACKING_GAP) return view==QFT_PACKING_GENERATION?clay:night;

    /* In screen-disk units, m=(R^2-|z-C|^2)/(2R) exactly for the
       identified physical disk. The screen-space rims are concentric. */
    float m=(float)p.margin;
    float rim=1.f/(1.f+(550.f+150.f*gain)*m);
    float shade=m/(m+.025f);
    if (view==QFT_PACKING_DISKS) {
        Ink body;
        if (!p.steps) body=p.kind==QFT_PACKING_LINE?sea:(p.word&1u?blue:green);
        else body=(p.steps%3u==1u)?clay:(p.steps%3u==2u)?sea:rose;
        Ink interior=mix_ink(body,paper,.21f*shade);
        return mix_ink(interior,cream,rim);
    }
    if (view==QFT_PACKING_GENERATION) {
        float t=(float)p.steps/((float)p.steps+2.25f);
        Ink band=t<.47f?mix_ink(blue,sea,t/.47f):mix_ink(sea,cream,(t-.47f)/.53f);
        return mix_ink(band,night,.70f*rim);
    }
    const Ink tile[]={clay,blue,sea,cream,green,rose,{.89f,.61f,.28f},{.42f,.39f,.66f}};
    return mix_ink(tile[p.word&7u],night,.86f*rim);
}
#endif
