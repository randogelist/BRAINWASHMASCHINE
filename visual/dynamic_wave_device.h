#ifndef QFT_DYNAMIC_WAVE_DEVICE_H
#define QFT_DYNAMIC_WAVE_DEVICE_H

#include "qft_dynamic_wave.h"

static __attribute__((device)) inline Ink qft_dynamic_wave_pixel(const QftDynamicWaveMap *map,
                                     double x,double y,unsigned depth,unsigned view,float gain) {
    const Ink night={.034f,.041f,.090f},blue={.105f,.292f,.588f},aqua={.225f,.838f,.745f};
    const Ink gold={.994f,.676f,.266f},paper={.984f,.947f,.804f};
    float contrast=.64f+.36f*gain;
    if (!map->variant) {
        QftWalkReadout r=qft_dynamic_walk_read(map,x,y);
        float power=(float)r.intensity*contrast;
        if (!view) {
            float v=power/(.18f+power);
            if (v<.35f) return mix_ink(night,blue,v/.35f);
            if (v<.66f) return mix_ink(blue,aqua,(v-.35f)/.31f);
            if (v<.86f) return mix_ink(aqua,gold,(v-.66f)/.20f);
            return mix_ink(gold,paper,(v-.86f)/.14f);
        }
        float signed_field=(float)(view==1?r.current:r.coherence);
        float magnitude=__builtin_fabsf(signed_field)*contrast;
        float shade=magnitude/(.075f+magnitude);
        Ink negative=view==1?blue:(Ink){.644f,.275f,.726f};
        Ink positive=view==1?gold:aqua;
        Ink band=signed_field<0.f?negative:positive;
        return mix_ink(mix_ink(night,band,shade),paper,.32f*shade*power/(1.f+power));
    }

    QftSpinReadout r=view==2?qft_dynamic_spin_project(map,x,y,depth,1):
                              qft_dynamic_spin_project(map,x,y,depth,0);
    if (!view) {
        float z=(float)r.end.z;
        float meridian=.5f+.5f*(float)r.end.x;
        Ink hemisphere=z<0.f?mix_ink(blue,aqua,meridian):mix_ink(gold,paper,meridian);
        float dist=__builtin_fabsf(z)*contrast;
        return mix_ink(night,hemisphere,dist/(.16f+dist));
    }
    if (view==1) {
        float d=1.f-(float)r.overlap;
        d=d<0.f?0.f:d;
        float proximity=.10f/(.10f+contrast*d);
        if (proximity<.25f) return mix_ink(night,blue,4.f*proximity);
        if (proximity<.65f) return mix_ink(blue,gold,(proximity-.25f)/.4f);
        return mix_ink(gold,paper,(proximity-.65f)/.35f);
    }
    float shear=(float)r.shear2*contrast;
    float strain=shear/(3.f+shear);
    if (strain<.40f) return mix_ink(night,blue,strain/.40f);
    if (strain<.65f) return mix_ink(blue,aqua,(strain-.40f)/.25f);
    return mix_ink(aqua,paper,(strain-.65f)/.35f);
}
#endif
