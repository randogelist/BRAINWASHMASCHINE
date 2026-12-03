#ifndef QFT_SEEDED_WITNESS_DEVICE_H
#define QFT_SEEDED_WITNESS_DEVICE_H
#include "qft_seeded_witness.h"

static __attribute__((device)) inline Ink qft_sw_lens_color(unsigned g) {
    if (g==1u) return (Ink){.17f,.71f,.72f};
    if (g==2u || g==3u) return g==2u ? (Ink){.98f,.54f,.24f} : (Ink){.80f,.76f,.41f};
    if (g==4u || g==5u) return g==4u ? (Ink){.75f,.36f,.81f} : (Ink){.56f,.58f,.87f};
    return (Ink){.16f,.19f,.32f};
}
static __attribute__((device)) inline Ink qft_seeded_witness_pixel(const QftSeededWitnessMap *m,
                       double x,double y,unsigned depth,unsigned view,float gain) {
    const Ink night={.030f,.039f,.082f},light={.99f,.92f,.73f};
    float contrast=.52f+.48f*gain;
    if (m->variant==QFT_SW_ATLAS) {
        QftSwReading r=qft_sw_atlas(m,x,y,depth,view);
        Ink family=qft_sw_lens_color(r.group);
        float margin=(float)__builtin_fabs(r.margin),rim=.014f/(.014f+margin);
        if (view==QFT_SW_TERMINAL)
            return mix_ink(mix_ink(night,family,.70f+.26f/(1.f+margin)),light,.77f*rim);
        if (r.step>depth) return mix_ink(night,(Ink){.18f,.17f,.30f},.12f+.45f*rim);
        float late=(float)r.step/(float)(depth+1u);
        float bands=(float)(r.step&3u)/3.f;
        Ink band=mix_ink(family,light,.12f+.44f*bands);
        return mix_ink(mix_ink(night,band,(.68f+.26f*late)*contrast/(.32f+.68f*contrast)),
                       light,(view==QFT_SW_RESCUE?.65f:.40f)*rim);
    }
    QftSwReading r=qft_sw_sylvester(m,x,y,depth,view);
    Ink family=r.group==QFT_SW_POSITIVE ? (Ink){.23f,.72f,.68f} :
               r.group==QFT_SW_NEGATIVE ? (Ink){.63f,.38f,.79f} :
               r.group==QFT_SW_INDEFINITE ? (Ink){.93f,.48f,.23f} : light;
    float det=(float)__builtin_fabs(r.margin),rim=.030f/(.030f+det);
    if (view==QFT_SW_INERTIA) {
        float body=det/(.20f+det);
        return mix_ink(mix_ink(night,family,.40f+.53f*body),light,.87f*rim);
    }
    if (view==QFT_SW_SWITCHES) {
        const Ink swatches[4]={{.14f,.46f,.68f},{.79f,.38f,.67f},{.92f,.64f,.28f},{.33f,.78f,.63f}};
        float changes=(float)r.switches/(float)(depth+1u);
        return mix_ink(night,swatches[r.switches&3u],(.34f+.64f*changes)*contrast/(.30f+.70f*contrast));
    }
    if (r.step>depth) return mix_ink(night,(Ink){.34f,.78f,.68f},.73f+.22f*rim);
    float late=(float)r.step/(float)(depth+1u);
    const Ink losses[4]={{.38f,.36f,.62f},{.82f,.40f,.35f},{.83f,.62f,.35f},{.33f,.58f,.75f}};
    return mix_ink(mix_ink(night,losses[(r.step-1u)&3u],.48f+.46f*late),light,.65f*rim);
}
#endif
