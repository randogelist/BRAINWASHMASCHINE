#ifndef QFT_STRUCTURE_MAPS_DEVICE_H
#define QFT_STRUCTURE_MAPS_DEVICE_H
#include "qft_structure_maps.h"

static __attribute__((device)) inline Ink structure_map_ink(unsigned kind,QftMapReading r,unsigned view,float gain) {
    const Ink dark[]={{.019f,.035f,.055f},{.028f,.023f,.052f},{.040f,.024f,.026f},
                      {.016f,.036f,.039f},{.034f,.019f,.041f}};
    const Ink light[]={{.55f,.81f,1.f},{.79f,.66f,1.f},{1.f,.67f,.46f},
                       {.52f,1.f,.79f},{.99f,.56f,.76f}};
    const Ink alternate[]={{.99f,.58f,.39f},{.52f,.96f,.71f},{.53f,.78f,1.f},
                           {.83f,.64f,1.f},{.53f,.86f,1.f}};
    Ink background=dark[kind],main=light[kind];
    float weight=(float)r.intensity;
    float relief=1.59f*weight/(1.f+1.59f*weight);
    float p=(float)r.polarity,absolute=__builtin_fabsf(p);
    float signed_weight=absolute/(.43f+absolute);
    Ink signed_light=p>=0.f?main:alternate[kind];
    float scale=.82f+.36f*gain/(1.f+gain);
    float level=3.7f*(float)r.level,offset=level-__builtin_floorf(level+.5f);
    float line=1.f/(1.f+475.f*offset*offset);
    Ink paper={1.f,.95f,.84f};
    if (view==1) return mix_ink(mix_ink(background,signed_light,scale*__builtin_sqrtf(signed_weight)),
                                paper,.41f*relief*relief);
    Ink tone=mix_ink(background,view?signed_light:main,scale*relief);
    return mix_ink(tone,paper,view?line*(.19f+.62f*relief):.35f*relief*relief+.19f*line*relief);
}

#define QFT_STRUCTURE_PIXEL(NAME,KIND) \
static __attribute__((device)) inline Ink structure_pixel_##NAME(const QftStructureField *map,double x,double y, \
                                                                 unsigned depth,unsigned view,float gain) { \
    return structure_map_ink(KIND,qft_structure_read(KIND,map,x,y,depth),view,gain); \
}
QFT_STRUCTURE_MAPS(QFT_STRUCTURE_PIXEL)
#undef QFT_STRUCTURE_PIXEL

static __attribute__((device)) inline Ink structure_map_reference(const QftStructureField *map,double x,double y,
                                                                  unsigned depth,unsigned view,float gain) {
    return structure_map_ink(map->kind,qft_structure_read(map->kind,map,x,y,depth),view,gain);
}
#endif
