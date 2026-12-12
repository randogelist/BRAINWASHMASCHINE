#ifndef QFT_RUNNER_MAPS_DEVICE_H
#define QFT_RUNNER_MAPS_DEVICE_H
#include "qft_runner_maps.h"

static __attribute__((device)) inline Ink runner_map_ink(unsigned kind,QftMapReading r,unsigned view,float gain) {
    const Ink dark[]={{.019f,.029f,.055f},{.042f,.020f,.051f},{.016f,.040f,.052f},
                      {.034f,.020f,.039f},{.014f,.039f,.055f},
                      {.031f,.022f,.049f},{.048f,.025f,.021f},{.013f,.035f,.055f},
                      {.036f,.024f,.043f},{.025f,.039f,.022f}};
    const Ink bright[]={{.43f,.78f,1.f},{.92f,.51f,.88f},{.34f,.91f,.76f},
                        {1.f,.64f,.36f},{.53f,.76f,1.f},
                        {.87f,.56f,1.f},{1.f,.68f,.39f},{.39f,.79f,1.f},
                        {.79f,.43f,1.f},{.71f,.94f,.43f}};
    const Ink opposite[]={{.99f,.52f,.26f},{.34f,.74f,1.f},{1.f,.55f,.34f},
                          {.54f,.56f,1.f},{.98f,.54f,.55f},
                          {.54f,1.f,.78f},{.48f,.72f,1.f},{.99f,.49f,.69f},
                          {.49f,.91f,.64f},{.84f,.52f,.96f}};
    float v=(float)r.intensity;
    float relief=1.63f*v/(1.f+1.63f*v);
    float p=(float)r.polarity,absolute=__builtin_fabsf(p);
    float sign_density=absolute/(.55f+absolute);
    Ink background=dark[kind],light=bright[kind],shade=p>=0.f?light:opposite[kind];
    float scale=.82f+.36f*gain/(1.f+gain);
    float level=3.6f*(float)r.level,d=level-__builtin_floorf(level+.5f);
    float line=1.f/(1.f+290.f*d*d);
    if (view==1) return mix_ink(mix_ink(background,shade,scale*__builtin_sqrtf(sign_density)),
                                (Ink){.98f,.96f,.86f},.39f*relief*relief);
    Ink color=mix_ink(background,view?shade:light,relief*scale);
    float gloss=view==2 ? line*(.22f+.57f*relief) : .42f*relief*relief+.13f*line*relief;
    return mix_ink(color,(Ink){.99f,.93f,.81f},gloss);
}
static __attribute__((device)) inline Ink runner_map_pixel(const QftRunnerMap *map,double x,double y,
                                                            unsigned depth,unsigned view,float gain) {
    return runner_map_ink(map->kind,qft_runner_read(map,x,y,depth),view,gain);
}

static __attribute__((device)) inline Ink extended_map_pixel(const QftRunnerMap *map,double x,double y,
                                                              unsigned depth,unsigned view,float gain) {
    return runner_map_ink(map->kind,qft_extended_map_read(map,x,y,depth),view,gain);
}
#endif
