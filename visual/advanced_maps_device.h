#ifndef QFT_ADVANCED_MAPS_DEVICE_H
#define QFT_ADVANCED_MAPS_DEVICE_H
#include "qft_advanced_maps.h"

static __attribute__((device)) inline Ink advanced_map_ink(unsigned kind,QftMapReading r,unsigned view,float gain) {
    const Ink dark[]={{.021f,.017f,.046f},{.025f,.034f,.043f},{.037f,.021f,.016f},
                      {.015f,.026f,.054f},{.023f,.034f,.035f}};
    const Ink vivid[]={{.78f,.55f,1.f},{.42f,1.f,.82f},{1.f,.69f,.32f},
                       {.52f,.73f,1.f},{.59f,1.f,.57f}};
    const Ink contrary[]={{.42f,1.f,.74f},{.95f,.50f,.73f},{.49f,.65f,1.f},
                          {1.f,.48f,.64f},{.92f,.51f,1.f}};
    Ink background=dark[kind],light=vivid[kind];
    float weight=(float)r.intensity;
    float relief=1.55f*weight/(1.f+1.55f*weight);
    float p=(float)r.polarity,mag=__builtin_fabsf(p);
    float sign_density=mag/(.43f+mag);
    Ink signed_light=p>=0.f?light:contrary[kind];
    float gain_scale=.84f+.32f*gain/(1.f+gain);
    float level=3.4f*(float)r.level,distance=level-__builtin_floorf(level+.5f);
    float line=1.f/(1.f+440.f*distance*distance);
    if (view==1) return mix_ink(mix_ink(background,signed_light,gain_scale*__builtin_sqrtf(sign_density)),
                                (Ink){.98f,.95f,.84f},.41f*relief*relief);
    Ink color=mix_ink(background,view?signed_light:light,gain_scale*relief);
    float highlight=view?line*(.20f+.61f*relief):.45f*relief*relief+.15f*line*relief;
    return mix_ink(color,(Ink){1.f,.96f,.86f},highlight);
}

#define QFT_ADVANCED_PIXEL(NAME,KIND) \
static __attribute__((device)) inline Ink advanced_pixel_##NAME(const QftAdvancedMap *map,double x,double y, \
                                                                unsigned depth,unsigned view,float gain) { \
    return advanced_map_ink(KIND,qft_advanced_read(KIND,map,x,y,depth),view,gain); \
}
QFT_ADVANCED_MAPS(QFT_ADVANCED_PIXEL)
#undef QFT_ADVANCED_PIXEL

static __attribute__((device)) inline Ink advanced_reference_pixel(const QftAdvancedMap *map,double x,double y,
                                                                   unsigned depth,unsigned view,float gain) {
    return advanced_map_ink(map->kind,qft_advanced_read(map->kind,map,x,y,depth),view,gain);
}
#endif
