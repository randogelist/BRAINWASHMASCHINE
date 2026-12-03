#ifndef QFT_BAKER_DEVICE_H
#define QFT_BAKER_DEVICE_H

/* Ink and mix_ink are supplied by the renderer. The fractional coordinate
   left by an escaping leg localizes its exact exit inside the middle gap. */
static __attribute__((device)) inline float qft_baker_edge(QftBakerLeg leg,unsigned depth) {
    if(leg.survived==depth) return 1.f;
    float t=(float)leg.position;
    float d=t<.5f ? t : 1.f-t;
    return 1.f/(1.f+3200.f*d*d);
}

static __attribute__((device)) inline Ink qft_baker_pixel(const QftBakerMap *m,double sx,double sy,
                                                           unsigned depth,unsigned view,float gain) {
    const Ink night={.024f,.062f,.100f},slate={.17f,.31f,.42f},verdigris={.105f,.67f,.60f};
    const Ink ember={.89f,.40f,.16f},ochre={.85f,.67f,.35f},ivory={.98f,.94f,.75f};
    if(!depth) return night;
    QftBakerPoint p=qft_baker_chart(m,sx,sy);
    QftBakerLeg future=qft_baker_leg(m,p.x,depth),past=qft_baker_leg(m,p.y,depth);
    float f=(float)future.survived,b=(float)past.survived,contrast=.55f+.45f*gain;
    float ef=qft_baker_edge(future,depth),eb=qft_baker_edge(past,depth);
    if(view==QFT_BAKER_SURVIVAL) {
        float common=f<b?f:b,total=f+b;
        float level=common*contrast/(common*contrast+3.f);
        float fine=total*contrast/(total*contrast+6.f);
        Ink body=mix_ink(mix_ink(night,slate,fine),verdigris,level);
        float strand=ef>eb?ef:eb;
        if(future.survived==depth && past.survived==depth) return ivory;
        return mix_ink(body,ivory,(.15f+.62f*fine)*strand);
    }
    if(view==QFT_BAKER_BALANCE) {
        float swing=f-b,magnitude=__builtin_fabsf(swing)*contrast;
        Ink side=swing<0.f ? ember : verdigris;
        float brightness=(f+b)/(f+b+6.f);
        return mix_ink(mix_ink(night,slate,brightness),side,magnitude/(1.8f+magnitude));
    }
    /* Branch words are binary addresses. The midpoint within each prefix
       interval treats its unspecified trailing digits symmetrically. */
    float uf=((float)future.word+.5f)/(float)(1u<<future.survived);
    float ub=((float)past.word+.5f)/(float)(1u<<past.survived);
    Ink lower=mix_ink(slate,ember,uf),upper=mix_ink(verdigris,ochre,uf);
    Ink address=mix_ink(lower,upper,ub);
    float reach=(f+b)*contrast;
    float edge=ef>eb?ef:eb;
    return mix_ink(mix_ink(night,address,.20f+.78f*reach/(2.f+reach)),ivory,.23f*edge);
}
#endif
