// AMD HIP code object for one offscreen band. Host and device share the FP64 orbit.
#include "qft_orbit_internal.h"

static __attribute__((device)) inline float decay(float x) {
    // exp(-x) from the GPU's native base-2 instruction; only the palette uses FP32.
    return __builtin_amdgcn_exp2f(-1.4426950408889634f*x);
}

static __attribute__((device)) inline unsigned channel(float v) {
    return (unsigned)(255.f*(v<0.f ? 0.f : v>1.f ? 1.f : v));
}

static __attribute__((device)) inline unsigned colour(double value,float field,float line) {
    float brightness=.13f+.50f*field+line*(.86f-.50f*field);
    float chroma=brightness*.86f*(1.f-line),base=brightness-chroma;
    // qft_palette with unit exposure and zero hue rotation, amber or blue.
    unsigned r=channel(base+(value<0 ? 0.f : chroma));
    unsigned g=channel(base+(value<0 ? .70f : .39f)*chroma);
    unsigned b=channel(base+(value<0 ? chroma : 0.f));
    return (r<<16)|(g<<8)|b;
}

extern "C" __attribute__((global))
void qft_render_band(unsigned width,unsigned height,unsigned first_row,unsigned row_count,
                     unsigned depth,double cos_phase,double sin_phase,unsigned *packed_rgb) {
    // The host launches 8 x 8 workgroups.
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=row_count) return;
    unsigned index=2*(y*width+x);
    Orbit o=initial_orbit(6.*((x+.5)/width-.5),6.*((y+first_row+.5)/height-.5));
    Pair rotation={cos_phase,sin_phase};
    unsigned drift_rgb=0xffffffffu,dual_rgb=0xffffffffu;
    for (unsigned step=0; step<=depth; ++step) {
        Lift h=orbit_lift(o,1.,1.);
        if (!valid_lift(h)) break;
        if (step==depth) {
            QftCriticalResponse p=orbit_response(o,h);
            if (!p.valid) break;
            float drift=__builtin_fabsf((float)p.drift),dual=__builtin_fabsf((float)p.dual);
            float strength=1.f-decay(dual),line=decay(45.f*drift)*(.70f+.30f*strength);
            drift_rgb=colour(p.drift,1.f-decay(2.2f*drift),line);
            dual_rgb=colour(p.dual,strength,line);
            break;
        }
        o=advance_orbit(h,rotation);
    }
    packed_rgb[index]=drift_rgb;
    packed_rgb[index+1]=dual_rgb;
}
