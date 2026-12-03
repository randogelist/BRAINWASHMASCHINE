#ifndef QFT_SPONGE_DEVICE_H
#define QFT_SPONGE_DEVICE_H
#include "qft_sponge.h"

static __attribute__((device)) inline Ink qft_sponge_pixel(const QftSpongeMap *map,double x,double y,
                                                           unsigned depth,unsigned view,float gain) {
    double u=map->scale*x,v=map->scale*y;
    QftSpongeSample p=qft_sponge_evaluate(.5+u,.5+v,map->height+map->tilt_x*u+map->tilt_y*v,depth);
    const Ink night={.026f,.055f,.090f},forest={.055f,.32f,.29f},paper={.94f,.91f,.72f};
    const Ink ochre={.81f,.46f,.19f},blue={.18f,.51f,.69f},moss={.47f,.65f,.35f};
    if (!p.inside) return night;
    if (!p.mask) return paper;
    float level=(float)p.level,contrast=.55f+.45f*gain;
    float edge=1.f/(1.f+(float)p.wall2*180.f*contrast);
    if (view==2) return mix_ink(night,blue,edge);
    if (view==1) {
        Ink pair=p.mask==3u?ochre:p.mask==5u?blue:p.mask==6u?moss:forest;
        return mix_ink(pair,paper,.28f*edge);
    }
    float light=(level-1.f)/(level+1.5f);
    Ink cut=mix_ink(night,forest,.18f+.82f*light);
    return mix_ink(cut,paper,light*.52f+.28f*edge);
}
#endif
