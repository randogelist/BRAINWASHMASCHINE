#ifndef QFT_DYNAMIC_SUBSTITUTION_DEVICE_H
#define QFT_DYNAMIC_SUBSTITUTION_DEVICE_H

#include "qft_dynamic_substitution.h"

static __attribute__((device)) inline Ink qft_dynamic_substitution_pixel(const QftDynamicSubstitutionMap *m,
                                      double x,double y,unsigned depth,unsigned view,float gain) {
    QftEchoSample sample=qft_dynamic_substitution_sample(m,x,y,depth,view);
    const Ink night={.037f,.068f,.105f},cream={.995f,.928f,.72f};
    Ink a={.15f,.84f,.72f},b={.98f,.39f,.21f},c=cream;
    if(view==QFT_ECHO_COLLISION) {
        a=(Ink){1.f,.72f,.24f}; b=(Ink){.56f,.44f,.98f}; c=(Ink){.11f,.30f,.39f};
    } else if(view==QFT_ECHO_MEMORY) {
        a=(Ink){.31f,.79f,.97f}; b=(Ink){.81f,.28f,.47f}; c=cream;
    }
    float u=(float)sample.a,v=(float)sample.b,w=(float)sample.c;
    float occupied=u+v+w;
    float contrast=.6f+.4f*gain;
    float scale=contrast/(1.f+(contrast-1.f)*occupied);
    return (Ink){night.r+scale*(u*(a.r-night.r)+v*(b.r-night.r)+w*(c.r-night.r)),
                 night.g+scale*(u*(a.g-night.g)+v*(b.g-night.g)+w*(c.g-night.g)),
                 night.b+scale*(u*(a.b-night.b)+v*(b.b-night.b)+w*(c.b-night.b))};
}
#endif
