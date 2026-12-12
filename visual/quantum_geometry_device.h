#ifndef QFT_QUANTUM_GEOMETRY_DEVICE_H
#define QFT_QUANTUM_GEOMETRY_DEVICE_H
#include "qg_render_map.h"

static __attribute__((device)) inline unsigned long long qg_radius_squared(unsigned x,unsigned y,unsigned w,unsigned h) {
    long long dx=2ll*x+1-w,dy=2ll*y+1-h;
    return (unsigned long long)(dx*dx+dy*dy);
}

static __attribute__((device)) inline QftQgReading qg_radial_reading(const QftQgMap *map,unsigned long long r2,
                                                           unsigned side,unsigned depth,unsigned view) {
    double radius=(2.6*__builtin_sqrt((double)r2))/side;
    return qft_qg_evaluate(map,(Pair){radius,0.},depth,view);
}

static __attribute__((device)) inline QftQgReading qg_bent_reading(const QftQgMap *map,Pair z,
                                                                     unsigned depth,unsigned view) {
    double radius=(13./15.)*__builtin_sqrt(dot(z,z));
    return qft_qg_evaluate(map,(Pair){radius,0.},depth,view);
}

static __attribute__((device)) inline QftQgReading qg_finish_pulse(const QftQgRenderMap *map,
                                      const QftQgSqueezePrefix *prefix,Pair z,unsigned depth,unsigned view) {
    if (map->pulse_strength!=0.)
        return qft_qg_pulse_finish(&map->kick,prefix,map->pulse_kind,map->pulse_strength,z,depth,view);
    return qft_qg_squeeze_finish(&map->kick,prefix,map->squeeze,z,depth,view);
}

static __attribute__((device)) inline QftQgReading qg_squeezed_reading(const QftQgRenderMap *map,
                                                        double radius,Pair z,unsigned depth,unsigned view) {
    QftQgSqueezePrefix prefix=qft_qg_squeeze_begin(&map->kick,(Pair){radius,0.},depth,view);
    return qg_finish_pulse(map,&prefix,z,depth,view);
}

static __attribute__((device)) inline int qg_has_squeeze(const QftQgRenderMap *map) {
    return map->pulse_strength!=0. || map->squeeze.b.re!=0. || map->squeeze.b.im!=0.;
}

static __attribute__((device)) inline int qg_rotates(unsigned kind,unsigned view) {
    return (kind==QFT_QG_JACOBIAN && view!=1) || (kind==QFT_QG_ECHO && view==2);
}

static __attribute__((device)) inline unsigned qg_pixel(QftQgReading sample,Pair z,unsigned kind,
                           unsigned view,float gain,float hue_cos,float hue_sin,float exposure) {
    const Ink background={.025f,.034f,.069f};
    if (!sample.samples) return display_rgb(background,hue_cos,hue_sin,exposure);
    Pair value=sample.value;
    double radius2=dot(z,z);
    if (qg_rotates(kind,view) && radius2>0.) {
        Pair rotation=kind==QFT_QG_JACOBIAN?qft_qg_scale(product(z,z),1./radius2):
                                          qft_qg_scale(z,1./__builtin_sqrt(radius2));
        value=product(value,rotation);
    }
    const Ink tones[5]={{.15f,.78f,.86f},{.70f,.45f,.97f},{.92f,.27f,.46f},
                        {.98f,.58f,.21f},{.38f,.87f,.62f}};
    const Ink companion={.99f,.76f,.48f},light={.98f,.94f,.86f};
    float magnitude=__builtin_sqrtf((float)dot(value,value));
    float strength=__builtin_sqrtf(magnitude)*(1.2f+.8f*gain);
    strength=strength/(1.f+strength);
    float phase=.5f;
    if (magnitude>0.f && (qg_rotates(kind,view) || value.im!=0. || value.re<0.))
        phase=.5f+.5f*(float)(value.re/magnitude);
    Ink color=mix_ink(tones[kind],companion,.64f*phase);
    color=mix_ink(color,light,.38f*strength);
    return display_rgb(mix_ink(background,color,strength),hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_quantum_geometry(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                                 QftQgRenderMap map,float gain,float hue_cos,float hue_sin,float exposure,
                                 unsigned view,unsigned *pixels) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=(w+1)/2 || y>=(h+1)/2) return;
    unsigned mx=w-1-x,my=h-1-y;
    Pair z=live_seed(x,y,w,h);
    QftQgReading sample=qg_radial_reading(&map.kick,qg_radius_squared(x,y,w,h),w<h?w:h,depth,view);
    unsigned rgb=qg_pixel(sample,z,map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
    pixels[y*w+x]=rgb;
    if (!qg_rotates(map.kick.kind,view)) {
        pixels[y*w+mx]=pixels[my*w+x]=pixels[my*w+mx]=rgb;
        return;
    }
    pixels[y*w+mx]=qg_pixel(sample,(Pair){-z.re,z.im},map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
    pixels[my*w+x]=qg_pixel(sample,(Pair){z.re,-z.im},map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
    pixels[my*w+mx]=qg_pixel(sample,(Pair){-z.re,-z.im},map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_quantum_geometry_reference(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                                           QftQgRenderMap map,float gain,float hue_cos,float hue_sin,float exposure,
                                           unsigned view,unsigned *pixels) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    Pair z=live_seed(x,y,w,h);
    Pair delta=qg_bend_displacement(z,map.seed_bend);
    QftQgReading sample;
    if (delta.re!=0. || delta.im!=0.) {
        z=qft_qg_add(z,delta);
        sample=qg_has_squeeze(&map)?qg_squeezed_reading(&map,(13./15.)*__builtin_sqrt(dot(z,z)),z,depth,view):
                                    qg_bent_reading(&map.kick,z,depth,view);
    } else {
        unsigned side=w<h?w:h;
        unsigned long long r2=qg_radius_squared(x,y,w,h);
        sample=qg_has_squeeze(&map)?qg_squeezed_reading(&map,2.6*__builtin_sqrt((double)r2)/side,z,depth,view):
                                    qg_radial_reading(&map.kick,r2,side,depth,view);
    }
    pixels[y*w+x]=qg_pixel(sample,z,map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
}

/* The first pass does the finite map once per exact integer radius. The
   second pass preserves both the physical pixel grid and angular colour. */
extern "C" __attribute__((global))
void qft_prepare_quantum_geometry(unsigned side,unsigned depth,unsigned view,QftQgMap map,
                                 unsigned count,const unsigned *radii,QftQgReading *readings) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i<count) readings[i]=qg_radial_reading(&map,radii[i],side,depth,view);
}

extern "C" __attribute__((global))
void qft_expand_quantum_geometry(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                                 QftQgRenderMap map,float gain,float hue_cos,float hue_sin,float exposure,
                                 unsigned view,unsigned *pixels,const unsigned *indices,
                                 const QftQgReading *readings) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    unsigned qx=x<w/2?x:w-1-x,qy=y<h/2?y:h-1-y;
    (void)depth;
    QftQgReading sample=readings[indices[qy*((w+1)/2)+qx]];
    pixels[y*w+x]=qg_pixel(sample,live_seed(x,y,w,h),map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
}

/* Paint only the fixed bend support after the base image is ready. This
   keeps the orbit's register usage out of the full-raster expansion. */
extern "C" __attribute__((global))
void qft_apply_quantum_bend(unsigned w,unsigned h,unsigned depth,unsigned view,QftQgRenderMap map,
                           float gain,float hue_cos,float hue_sin,float exposure,unsigned *pixels,
                           unsigned count,const unsigned *cells) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i>=count) return;
    unsigned cell=cells[i];
    Pair z=live_seed(cell%w,cell/w,w,h);
    Pair delta=qg_bend_displacement(z,map.seed_bend);
    if (delta.re==0. && delta.im==0.) return;
    z=qft_qg_add(z,delta);
    QftQgReading sample=qg_has_squeeze(&map)?qg_squeezed_reading(&map,(13./15.)*__builtin_sqrt(dot(z,z)),z,depth,view):
                                          qg_bent_reading(&map.kick,z,depth,view);
    pixels[cell]=qg_pixel(sample,z,map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_prepare_quantum_squeeze(unsigned side,unsigned depth,unsigned view,QftQgMap map,
                                 unsigned count,const unsigned *radii,QftQgSqueezePrefix *prefixes) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i<count) {
        double radius=2.6*__builtin_sqrt((double)radii[i])/side;
        prefixes[i]=qft_qg_squeeze_begin(&map,(Pair){radius,0.},depth,view);
    }
}

/* A lab-axis squeeze preserves the half-turn. The second pixel reuses
   the actual trajectory diagnostics, with only the spin-one colour reversed. */
extern "C" __attribute__((global))
void qft_expand_quantum_squeeze(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                                 QftQgRenderMap map,float gain,float hue_cos,float hue_sin,float exposure,
                                 unsigned view,unsigned *pixels,const unsigned *indices,
                                 const QftQgSqueezePrefix *prefixes) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=(h+1)/2) return;
    unsigned mx=w-1-x,my=h-1-y;
    if (y==my && x>mx) return;
    unsigned qx=x<w/2?x:mx;
    Pair z=live_seed(x,y,w,h);
    const QftQgSqueezePrefix *prefix=&prefixes[indices[y*((w+1)/2)+qx]];
    QftQgReading sample=qg_finish_pulse(&map,prefix,z,depth,view);
    unsigned rgb=qg_pixel(sample,z,map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
    pixels[y*w+x]=rgb;
    if (y==my && x==mx) return;
    if (map.kick.kind==QFT_QG_ECHO && view==2)
        rgb=qg_pixel(sample,(Pair){-z.re,-z.im},map.kick.kind,view,gain,hue_cos,hue_sin,exposure);
    pixels[my*w+mx]=rgb;
}

#endif
