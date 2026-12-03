#ifndef QFT_SEEDED_ORBITS_DEVICE_H
#define QFT_SEEDED_ORBITS_DEVICE_H

#include "qft_seeded_orbits.h"

static __attribute__((device)) inline Ink qft_seeded_orbits_pixel(const QftSeededOrbitsMap *m,
                                        double x,double y,unsigned depth,unsigned view,float gain) {
    const Ink night={.030f,.052f,.094f},chalk={.985f,.918f,.74f},sea={.11f,.68f,.65f};
    const Ink amber={.96f,.46f,.19f},iris={.52f,.39f,.88f},blue={.115f,.31f,.55f};
    if(!depth) return night;
    float contrast=.55f+.45f*gain;
    if(m->variant==QFT_SEEDED_RELAY) {
        QftSeededOrbitSample r=qft_seeded_relay(m,x*m->scale,y*m->scale,depth);
        float slack=(float)r.slack,rim=1.f/(1.f+35.f*contrast*__builtin_fabsf(slack));
        float n=(float)r.admitted,mix=n/(3.f+n);
        Ink body;
        if(view==QFT_RELAY_MARGIN) {
            float mag=contrast*__builtin_fabsf(slack);
            Ink flank=slack>0.f?sea:amber;
            body=mix_ink(mix_ink(night,flank,.24f+.54f*mag/(mag+.4f)),blue,.44f*mix);
        } else if(view==QFT_RELAY_ITINERARY) {
            float u=(float)r.address;
            Ink code=u<.5f?mix_ink(iris,sea,2.f*u):mix_ink(sea,amber,2.f*u-1.f);
            body=mix_ink(night,code,.15f+.82f*mix);
        } else {
            float changed=(float)r.switches;
            float density=changed/(1.f+n);
            Ink handoff=mix_ink(iris,amber,density);
            body=mix_ink(night,handoff,.12f+.78f*changed/(1.f+changed));
        }
        return mix_ink(body,chalk,(.46f+.29f*mix)*rim);
    }
    if(m->variant==QFT_SEEDED_SCHUR) {
        QftSeededOrbitSample r=qft_seeded_schur(m,x*m->scale,y*m->scale,depth);
        float v=(float)r.slack,rim=1.f/(1.f+42.f*contrast*__builtin_fabsf(v));
        float age=(float)r.admitted;
        if(view==QFT_SCHUR_LIFETIME) {
            const Ink bands[4]={{.15f,.31f,.53f},{.16f,.72f,.66f},{.96f,.63f,.28f},{.67f,.42f,.79f}};
            Ink body=r.admitted==depth ? mix_ink(sea,chalk,.48f+.18f*(float)r.x)
                                       : mix_ink(night,bands[r.admitted&3u],.48f+.46f*age/(age+3.f));
            return mix_ink(body,chalk,.68f*rim);
        }
        if(view==QFT_SCHUR_SLACK) {
            float mag=contrast*__builtin_fabsf(v);
            return mix_ink(mix_ink(night,v>0.f?sea:iris,mag/(.13f+mag)),chalk,.90f*rim);
        }
        float a=(float)r.x,b=(float)r.y;
        Ink pole={.51f+.38f*a-.15f*b,.51f+.32f*b+.08f*a,.48f-.32f*a-.23f*b};
        return mix_ink(mix_ink(night,pole,.39f+.55f*age/(2.f+age)),chalk,.32f*rim);
    }
    QftSeededOrbitSample r=qft_seeded_cone(m,m->scale*x,.58*y,depth);
    float v=(float)r.slack,side=(float)r.x,age=(float)r.admitted;
    float rim=1.f/(1.f+35.f*contrast*__builtin_fabsf(v));
    if(view==QFT_CONE_SLACK) {
        float mag=contrast*__builtin_fabsf(v);
        Ink flank=v>0.f?mix_ink(blue,sea,.5f+.5f*side):iris;
        return mix_ink(mix_ink(night,flank,mag/(.10f+mag)),chalk,.84f*rim);
    }
    if(view==QFT_CONE_FIRST_LOSS) {
        Ink side_color=r.admitted==depth?sea:amber;
        float reliability=age/(age+2.6f);
        return mix_ink(mix_ink(night,side_color,.18f+.75f*reliability),chalk,.38f*rim);
    }
    float sheets=(float)r.switches/(float)depth;
    Ink score=sheets<.5f?mix_ink(sea,iris,2.f*sheets):mix_ink(iris,amber,2.f*sheets-1.f);
    return mix_ink(mix_ink(night,score,.43f+.41f*(.5f+.5f*side)),chalk,.39f*rim);
}
#endif
