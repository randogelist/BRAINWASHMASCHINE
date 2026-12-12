#ifndef QFT_MOVING_FIELDS_DEVICE_H
#define QFT_MOVING_FIELDS_DEVICE_H
#include "qft_moving_fields.h"

static __attribute__((device)) inline Ink moving_field_pixel(const QftMovingField *field,double x,double y,
                                                              unsigned depth,unsigned view,float gain) {
    const Ink shadows[]={{.016f,.020f,.066f},{.048f,.025f,.032f},{.017f,.037f,.047f},
                         {.040f,.023f,.057f},{.018f,.031f,.052f}};
    const Ink lights[]={{.36f,.51f,1.f},{1.f,.55f,.29f},{.28f,1.f,.76f},
                        {.87f,.49f,1.f},{.42f,.77f,1.f}};
    const Ink contrasts[]={{1.f,.58f,.29f},{.43f,.65f,1.f},{1.f,.43f,.29f},
                           {.44f,1.f,.78f},{1.f,.72f,.42f}};
    QftFieldReading reading=qft_moving_field(field,x,y);
    Ink shadow=shadows[field->kind],light=lights[field->kind],contrast=contrasts[field->kind];
    float intensity=(float)reading.primary;
    float signed_value=(float)reading.probe;
    float n=__builtin_fabsf(signed_value);
    float detail=.72f+.068f*depth,control=.72f+.56f*gain/(1.f+gain);
    float relief=detail*intensity/(1.f+detail*intensity);
    float map=control*n/(1.f+control*n);
    float level=(float)reading.contour*detail;
    if (field->kind==2) level=4.f*detail*signed_value/(1.f+n);
    float distance=level-__builtin_floorf(level+.5f);
    float line=1.f/(1.f+360.f*distance*distance);
    if (!view) {
        Ink color=mix_ink(shadow,light,relief*control);
        return mix_ink(color,(Ink){1.f,.96f,.85f},.67f*relief*relief*relief+.10f*relief*line);
    }
    if (view==1) {
        Ink color=mix_ink(shadow,signed_value>=0.f?light:contrast,.93f*__builtin_sqrtf(map));
        return mix_ink(color,(Ink){1.f,.93f,.83f},.54f*relief*relief);
    }
    Ink color=mix_ink(shadow,signed_value>=0.f?light:contrast,.64f*relief+.14f*map);
    return mix_ink(color,(Ink){.94f,1.f,.89f},line*(.25f+.57f*relief)*control);
}
static __attribute__((device)) inline Ink layered_field_pixel(const QftLayeredField *map,double x,double y,
                                                               unsigned depth,unsigned view,float gain) {
    qft_field_layer(map,&x,&y);
    return moving_field_pixel(&map->field,x,y,depth,view,gain);
}

static __attribute__((device)) inline Ink orbit_field_pixel(const QftOrbitField *map,double x,double y,
                                                             unsigned iterations,unsigned view,float gain) {
    if (map->layer.strength!=0.) {
        x+=qft_field_horizontal(&map->layer,y);
        y+=qft_orbit_vertical(&map->layer,x,iterations);
        qft_field_orbit(map,iterations,&x,&y);
    }
    return moving_field_pixel(&map->layer.field,x,y,16,view,gain);
}

#endif
