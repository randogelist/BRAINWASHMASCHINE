#ifndef QFT_ADMISSION_ORBIT_DEVICE_H
#define QFT_ADMISSION_ORBIT_DEVICE_H

#include "qft_admission_orbit.h"

static __attribute__((device)) inline Ink qft_admission_orbit_pixel(const QftAdmissionOrbitMap *map,
                                      double sx,double sy,unsigned depth,unsigned view,float gain) {
    const Ink night={.032f,.054f,.106f},blue={.105f,.292f,.505f},jade={.095f,.69f,.59f};
    const Ink amber={.93f,.44f,.18f},cream={.98f,.90f,.71f};
    if(!depth) return night;
    QftAdmissionOrbit r=qft_admission_orbit(map,sx,sy,depth);
    if(!r.valid) return (Ink){.32f,.11f,.30f};
    float margin=(float)r.margin,absolute=__builtin_fabsf(margin);
    float contrast=.58f+.42f*gain;
    float rim=1.f/(1.f+32.f*absolute*contrast);
    if(view==QFT_ADMISSION_FIRST_EXIT) {
        /* Distinct bands give successive preimages of the strict boundary. */
        Ink band;
        switch(r.admitted%4u) {
        case 0: band=blue; break;
        case 1: band=jade; break;
        case 2: band=amber; break;
        default: band=cream; break;
        }
        float age=(float)r.admitted;
        Ink body=r.admitted==depth ? mix_ink(jade,cream,.30f+.31f*(float)r.z)
                                   : mix_ink(night,band,.38f+.52f*age/(age+2.f));
        return mix_ink(body,cream,.78f*rim);
    }
    if(view==QFT_ADMISSION_MARGIN) {
        float magnitude=absolute*contrast;
        float level=magnitude/(.22f+magnitude);
        Ink flank=margin>0.f ? jade : amber;
        return mix_ink(mix_ink(night,flank,level),cream,.94f*rim);
    }
    /* Hue follows the azimuth, light follows latitude of the proposal. */
    Ink direction={.50f+.36f*(float)r.x-.12f*(float)r.y,
                   .50f+.10f*(float)r.x+.39f*(float)r.y,
                   .53f-.35f*(float)r.x-.18f*(float)r.y};
    float latitude=.5f+.5f*(float)r.z;
    float level=contrast*latitude/(.50f+contrast*latitude);
    return mix_ink(mix_ink(night,direction,.28f+.70f*level),cream,.34f*rim);
}
#endif
