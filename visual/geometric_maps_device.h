#ifndef QFT_GEOMETRIC_MAPS_DEVICE_H
#define QFT_GEOMETRIC_MAPS_DEVICE_H
#include "qft_geometric_maps.h"

static __attribute__((device)) inline Ink geometric_map_ink(unsigned kind,QftMapReading r,unsigned view,float gain) {
    const Ink dark[]={{.021f,.031f,.05f},{.035f,.023f,.047f},{.016f,.036f,.038f},
                      {.031f,.02f,.043f},{.022f,.027f,.051f}};
    const Ink luminous[]={{.91f,.68f,.36f},{.88f,.58f,1.f},{.45f,.92f,.84f},
                          {.94f,.57f,.72f},{.49f,.73f,1.f}};
    const Ink alternate[]={{.43f,.78f,.98f},{.49f,.99f,.70f},{.99f,.60f,.34f},
                           {.40f,.87f,1.f},{1.f,.55f,.49f}};
    Ink background=dark[kind],light=luminous[kind];
    float weight=(float)r.intensity;
    float relief=1.48f*weight/(1.f+1.48f*weight);
    float p=(float)r.polarity,absolute=__builtin_fabsf(p);
    float sign_density=absolute/(.39f+absolute);
    Ink signed_light=p>=0.f?light:alternate[kind];
    float scale=.82f+.36f*gain/(1.f+gain);
    float level=3.6f*(float)r.level,offset=level-__builtin_floorf(level+.5f);
    float line=1.f/(1.f+510.f*offset*offset);
    if (view==1) return mix_ink(mix_ink(background,signed_light,scale*__builtin_sqrtf(sign_density)),
                                (Ink){.98f,.95f,.84f},.39f*relief*relief);
    Ink color=mix_ink(background,view?signed_light:light,scale*relief);
    float highlight=view?line*(.19f+.62f*relief):.37f*relief*relief+.20f*line*relief;
    return mix_ink(color,(Ink){1.f,.96f,.86f},highlight);
}

#define QFT_GEOMETRIC_PIXEL(NAME,KIND) \
static __attribute__((device)) inline Ink geometric_pixel_##NAME(const QftGeometricMap *map,double x,double y, \
                                                                 unsigned depth,unsigned view,float gain) { \
    return geometric_map_ink(KIND,qft_geometric_read(KIND,map,x,y,depth),view,gain); \
}
QFT_GEOMETRIC_MAPS(QFT_GEOMETRIC_PIXEL)
#undef QFT_GEOMETRIC_PIXEL

static __attribute__((device)) inline Ink geometric_reference_pixel(const QftGeometricMap *map,double x,double y,
                                                                    unsigned depth,unsigned view,float gain) {
    return geometric_map_ink(map->kind,qft_geometric_read(map->kind,map,x,y,depth),view,gain);
}
#endif
