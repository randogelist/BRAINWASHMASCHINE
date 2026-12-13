// AMD HIP code object for one offscreen band. Host and device share the FP64 orbit.
#include "qft_orbit_internal.h"
#include "qft_halley.h"
#include "qft_sextic.h"
#include "qft_escape.h"
#include "qft_fold.h"
#include "qft_cayley.h"
#include "qft_twist.h"
#include "qft_carry.h"
#include "qft_logistic.h"
#include "qft_talbot.h"
#include "qft_ggh.h"
#include "qft_qqrh.h"
#include "qft_wedge_batch.h"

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

typedef struct { float r,g,b; } Ink;

// Six units across the short side. A centred crop has the same cell centres
// in portrait, landscape and square live frames.
static __attribute__((device)) inline Pair live_seed(unsigned x,unsigned y,unsigned width,unsigned height) {
    unsigned side=width<height?width:height;
    return (Pair){(6.*(x+.5-.5*width))/side,(6.*(y+.5-.5*height))/side};
}

static __attribute__((device)) inline Ink mix_ink(Ink a,Ink b,float t) {
    return (Ink){a.r+t*(b.r-a.r),a.g+t*(b.g-a.g),a.b+t*(b.b-a.b)};
}

static __attribute__((device)) inline unsigned display_rgb(Ink color,float hue_cos,float hue_sin,float exposure) {
    float mean=(color.r+color.g+color.b)/3.f;
    unsigned red=channel(exposure*(mean+hue_cos*(color.r-mean)+hue_sin*(color.b-color.g)));
    unsigned green=channel(exposure*(mean+hue_cos*(color.g-mean)+hue_sin*(color.r-color.b)));
    unsigned blue=channel(exposure*(mean+hue_cos*(color.b-mean)+hue_sin*(color.g-color.r)));
    return (red<<16)|(green<<8)|blue;
}

static __attribute__((device)) inline unsigned live_palette(QftCriticalResponse p,float gain,
                                   float hue_cos,float hue_sin,float exposure,unsigned view) {
    float drift=(float)p.drift;
    double absolute_dual=__builtin_fabs(p.dual);
    // At this magnitude the display response already rounds to one in FP32.
    float response=(float)(absolute_dual>1.e20 ? 1.e20 : absolute_dual)*gain;
    float magnitude=__builtin_fabsf(drift);
    float relief=magnitude/(.22f+magnitude),strength=response/(.65f+response);
    float z=48.f*drift,zero=1.f/(1.f+z*z);
    Ink paper={.027f,.043f,.07f}, light={.96f,.97f,.88f}, color;
    if (view==0) {
        // Separate drift signs with cold sea green and warm amber. The dual
        // modulates illumination without moving the radial zero contour.
        Ink slope=drift<0.f ? (Ink){.08f,.64f,.64f} : (Ink){.98f,.48f,.19f};
        color=mix_ink(paper,slope,relief*(.67f+.33f*strength));
        color=mix_ink(color,light,zero*(.60f+.30f*strength));
    } else if (view==1) {
        // Opposed colors encode the sign of the fixed-seed phase derivative.
        Ink sign=p.dual<0. ? (Ink){.40f,.54f,1.f} : (Ink){.99f,.32f,.48f};
        color=mix_ink(paper,sign,strength);
        color=mix_ink(color,light,.53f*strength*strength*strength);
    } else {
        // Constant intervals of signed radial drift. A separate, stronger
        // zero isoline remains visible even where the phase derivative vanishes.
        float level=8.f*magnitude;
        float distance=level-(float)(int)(level+.5f);
        float narrow=20.f*distance;
        float line=1.f/(1.f+narrow*narrow);
        Ink ground=drift<0.f ? (Ink){.045f,.19f,.20f} : (Ink){.20f,.115f,.17f};
        Ink contour=p.dual<0. ? (Ink){.28f,.84f,.81f} : (Ink){.97f,.65f,.35f};
        color=mix_ink(paper,ground,.25f+.75f*relief);
        color=mix_ink(color,contour,line*(.36f+.57f*strength));
        color=mix_ink(color,light,zero*(.80f+.16f*strength));
    }
    // Rotate RGB around its neutral axis. Exact neutrals survive every hue.
    return display_rgb(color,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_live(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                     double linear,double quadratic,float dual_gain,float hue_cos,float hue_sin,
                     float exposure,unsigned view,unsigned *packed_rgb) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair seed=live_seed(x,y,width,height);
    Orbit o=initial_orbit(seed.re,seed.im);
    Pair rotation={cos_phase,sin_phase};
    unsigned color=0;
    for (unsigned step=0;step<=depth;++step) {
        Lift h=orbit_lift(o,linear,quadratic);
        if (!valid_lift(h)) break;
        if (step==depth) {
            QftCriticalResponse p=orbit_response(o,h);
            if (p.valid) color=live_palette(p,dual_gain,hue_cos,hue_sin,exposure,view);
            break;
        }
        o=advance_orbit(h,rotation);
    }
    packed_rgb[y*width+x]=color;
}

extern "C" __attribute__((global))
void qft_render_time(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                     double linear,double quadratic,float dual_gain,float hue_cos,float hue_sin,
                     float exposure,unsigned view,unsigned *packed_rgb,double tau_re,double tau_im) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair seed=live_seed(x,y,width,height);
    Orbit o=initial_orbit(seed.re,seed.im);
    QftCriticalResponse p=orbit_time_evaluate(o,(int)depth,(Pair){cos_phase,sin_phase},
                                              linear,quadratic,(Pair){tau_re,tau_im});
    packed_rgb[y*width+x]=p.valid ? live_palette(p,dual_gain,hue_cos,hue_sin,exposure,view) : 0u;
}

extern "C" __attribute__((global))
void qft_render_forced(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                       double linear,double quadratic,float dual_gain,float hue_cos,float hue_sin,
                       float exposure,unsigned view,unsigned *packed_rgb,double tau_re,double tau_im) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair seed=live_seed(x,y,width,height);
    Orbit o=initial_orbit(seed.re,seed.im);
    QftCriticalResponse p=orbit_forced_evaluate(o,(int)depth,(Pair){cos_phase,sin_phase},
                                                linear,quadratic,(Pair){tau_re,tau_im});
    packed_rgb[y*width+x]=p.valid ? live_palette(p,dual_gain,hue_cos,hue_sin,exposure,view) : 0u;
}

static __attribute__((device)) inline Ink halley_palette(QftHalleySample s,float gain,unsigned view) {
    Ink dark={.032f,.045f,.070f}, ivory={.97f,.92f,.77f};
    if (!s.valid) return (Ink){0.f,0.f,0.f};
    float steps=(float)s.steps;
    if (view==1) {
        // A bounded display of the last applied |delta|^2, including very large steps near a pole.
        float amount=1.f-1.f/(1.f+(1.f+gain)*(float)s.correction2);
        Ink blue={.20f,.38f,.76f}, amber={.99f,.63f,.24f};
        return amount<.5f ? mix_ink(dark,blue,2.f*amount) : mix_ink(blue,amber,2.f*amount-1.f);
    }
    if (!s.admitted) {
        float proximity=1.f/(1.f+(4.f+gain)*(float)s.distance2);
        return mix_ink(dark,(Ink){.16f,.18f,.21f},proximity);
    }
    if (view==2) {
        // Absolute first capture step, comparable when the depth limit changes.
        float late=steps/(steps+2.f+gain*.25f);
        return mix_ink(ivory,(Ink){.12f,.18f,.58f},late);
    }
    Ink root=s.root==0 ? (Ink){.98f,.39f,.21f} :
             s.root==1 ? (Ink){.10f,.77f,.70f} : (Ink){.64f,.48f,.94f};
    float shade=.48f+.52f/(1.f+steps*(.20f+.06f*gain));
    return mix_ink(dark,root,shade);
}

extern "C" __attribute__((global))
void qft_render_halley(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                       QftHalleyMap map,float gain,float hue_cos,float hue_sin,float exposure,
                       unsigned view,unsigned *packed_rgb) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair seed=live_seed(x,y,width,height);
    QftHalleySample s=qft_halley_evaluate(&map,seed.re,seed.im,
                                          (int)depth,cos_phase,sin_phase);
    packed_rgb[y*width+x]=display_rgb(halley_palette(s,gain,view),hue_cos,hue_sin,exposure);
}

static __attribute__((device)) inline Ink sextic_palette(QftHalleySample s,float gain,unsigned view,
                                                         unsigned sheet_swap,int merged) {
    if (!s.valid || !s.admitted || view==2) return halley_palette(s,gain,2);
    if (view==1 || (merged && s.root<2)) {
        s.root/=2;
        return halley_palette(s,gain,0);
    }
    // The moving pair keeps its colors as the two roots exchange positions.
    unsigned label=(unsigned)s.root;
    if (label<2) label^=sheet_swap;
    const Ink colors[6]={{.99f,.38f,.24f},{1.f,.78f,.21f},
                         {.12f,.80f,.63f},{.21f,.54f,.98f},
                         {.67f,.46f,.98f},{.98f,.39f,.66f}};
    float shade=.48f+.52f/(1.f+(float)s.steps*(.20f+.06f*gain));
    return mix_ink((Ink){.032f,.045f,.070f},colors[label],shade);
}

extern "C" __attribute__((global))
void qft_render_sextic(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                       QftSexticMap map,float gain,float hue_cos,float hue_sin,float exposure,
                       unsigned view,unsigned *packed_rgb,unsigned sheet_swap) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair seed=live_seed(x,y,width,height);
    QftHalleySample s=qft_sextic_evaluate(&map,seed.re,seed.im,
                                          (int)depth,cos_phase,sin_phase);
    int merged=map.roots[0].re==0. && map.roots[0].im==0.;
    Ink color=sextic_palette(s,gain,view,sheet_swap,merged);
    packed_rgb[y*width+x]=display_rgb(color,hue_cos,hue_sin,exposure);
}

static __attribute__((device)) inline Ink field_ramp(float x) {
    Ink night={.065f,.070f,.19f}, lagoon={.09f,.64f,.65f}, sand={1.f,.82f,.47f};
    return x<.5f ? mix_ink(night,lagoon,2.f*x) : mix_ink(lagoon,sand,2.f*x-1.f);
}

static __attribute__((device)) inline Ink cayley_ink(QftFieldSample s,unsigned view,float gain) {
    const Ink ground={.035f,.055f,.085f},ivory={1.f,.94f,.78f};
    const Ink generators[3]={{.98f,.38f,.20f},{.16f,.80f,.76f},{.62f,.48f,.99f}};
    unsigned suffix_count=1,word=0;
    Ink family=ivory;
    if (s.steps>0) {
        suffix_count=1u<<(s.steps-1);
        word=(unsigned)s.label-(3u*suffix_count-2u);
        family=generators[word/suffix_count];
    }
    float edge=(float)s.strength,mirror=(float)s.detail;
    float contrast=.7f+.3f*gain;
    if (view==0) {
        float ink=(contrast*edge)/(1.f-edge+contrast*edge);
        return mix_ink(ground,mix_ink(family,ivory,.40f),ink);
    }
    if (view==1) {
        if (!s.steps) return mix_ink(ground,ivory,.065f*mirror);
        unsigned suffix=word%suffix_count;
        // Smaller tiles with a common first letter share its hue.
        float rank=((float)suffix+.5f)/(float)suffix_count;
        float value=.30f+.40f*rank+.18f/(1.f+.25f*(float)s.steps);
        return mix_ink(ground,family,value+.09f*mirror*contrast/(1.f+contrast));
    }
    float rim=(contrast*mirror)/(1.f-mirror+contrast*mirror);
    return mix_ink(ground,mix_ink(family,ivory,.18f),rim);
}

static __attribute__((device)) inline Ink field_ink(QftFieldSample s,unsigned id,unsigned view,float gain) {
    const Ink dark={.026f,.035f,.055f},light={.97f,.92f,.77f};
    const Ink sectors[4]={{.95f,.37f,.21f},{.16f,.74f,.60f},{.55f,.42f,.89f},{.96f,.71f,.24f}};
    if (!s.valid) return (Ink){0.f,0.f,0.f};
    if (id==QFT_BASE_CAYLEY) return cayley_ink(s,view,gain);
    float steps=(float)s.steps,detail=(float)s.detail,strength=(float)s.strength;
    float scale=.8f+.3f*gain;
    if (id<=QFT_BASE_PHOENIX) {
        if (view==2) return field_ramp(1.f/(1.f+scale*6.f*(1.f-detail)));
        if (!s.resolved) return mix_ink(dark,(Ink){.18f,.21f,.31f},.65f*detail);
        if (s.label==4) return light;
        if (view==1) return mix_ink(dark,sectors[s.label],.45f+.55f/(1.f+.10f*scale*steps));
        float dwell=steps+1.f-strength;
        return field_ramp(dwell/(dwell+3.f/scale));
    }
    if (id==QFT_BASE_GASKET) {
        if (s.label==4) return dark;
        if (view==1) return field_ramp(strength);
        if (view==2) return field_ramp(1.f/(1.f+4.f*scale*detail));
        if (!s.resolved) return light;
        float layer=steps/(steps+2.f/scale);
        return mix_ink(field_ramp(layer),light,.22f*(1.f-detail));
    }
    // Chordal distances on the Riemann sphere are bounded by one.
    float proximity=1.f/(1.f+(8.f+6.f*gain)*(1.f-strength));
    if (view==1) return field_ramp(proximity);
    if (view==2) return field_ramp(1.f/(1.f+(12.f+8.f*gain)*(1.f-detail)));
    return mix_ink(dark,sectors[s.label],.32f+.68f*proximity);
}


#include "qft_structure_map.h"
#include "archive_device.h"
#include "zeta_device.h"
#include "zg_device.h"
#include "packing_device.h"
#include "golay_device.h"
#include "baker_device.h"
#include "sponge_device.h"
#include "admission_orbit_device.h"
#include "admission_shell_device.h"
#include "dynamic_shear_device.h"
#include "dynamic_wave_device.h"
#include "dynamic_substitution_device.h"
#include "seeded_orbits_device.h"
#include "seeded_witness_device.h"
#include "rho_portrait.h"
#include "quantum_geometry_device.h"
#include "five_body_device.h"
#include "n_body_device.h"
#include "herglotz_device.h"
#include "moving_fields_device.h"
#include "runner_maps_device.h"
#include "advanced_maps_device.h"
#include "geometric_maps_device.h"
#include "structure_maps_device.h"
#include "rho_equivalence.h"

/* Each family passes only its own operator arguments. The second tile shape
   checks a full independent grid traversal, including both ragged edges. */
#define QFT_DYNAMIC_RENDER(NAME,MAP,PIXEL,BX) \
extern "C" __attribute__((global)) \
void NAME(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase, \
          MAP map,float gain,float hue_cos,float hue_sin,float exposure, \
          unsigned view,unsigned *packed_rgb) { \
    (void)cos_phase;(void)sin_phase; \
    unsigned x=(BX)*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x(); \
    unsigned y=(64/(BX))*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y(); \
    if (x>=w || y>=h) return; \
    Pair z=live_seed(x,y,w,h); \
    Ink ink=PIXEL(&map,z.re,z.im,depth,view,gain); \
    packed_rgb[y*w+x]=display_rgb(ink,hue_cos,hue_sin,exposure); \
}
QFT_DYNAMIC_RENDER(qft_render_dynamic_shear,QftDynamicShearMap,qft_dynamic_shear_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_dynamic_shear_reference,QftDynamicShearMap,qft_dynamic_shear_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_dynamic_wave,QftDynamicWaveMap,qft_dynamic_wave_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_dynamic_wave_reference,QftDynamicWaveMap,qft_dynamic_wave_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_dynamic_substitution,QftDynamicSubstitutionMap,qft_dynamic_substitution_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_dynamic_substitution_reference,QftDynamicSubstitutionMap,qft_dynamic_substitution_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_seeded_orbits,QftSeededOrbitsMap,qft_seeded_orbits_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_seeded_orbits_reference,QftSeededOrbitsMap,qft_seeded_orbits_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_seeded_witness,QftSeededWitnessMap,qft_seeded_witness_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_seeded_witness_reference,QftSeededWitnessMap,qft_seeded_witness_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_five_body,QftFiveBodyFrame,five_body_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_five_body_reference,QftFiveBodyFrame,five_body_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_density_cloud,QftFiveBodyFrame,density_cloud_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_density_cloud_reference,QftFiveBodyFrame,density_cloud_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_moving_field,QftMovingField,moving_field_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_moving_field_reference,QftMovingField,moving_field_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_layered_field_reference,QftLayeredField,layered_field_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_orbit_field_reference,QftOrbitField,orbit_field_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_runner_map,QftRunnerMap,runner_map_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_runner_map_reference,QftRunnerMap,runner_map_pixel,8)
QFT_DYNAMIC_RENDER(qft_render_extended_map,QftRunnerMap,extended_map_pixel,16)
QFT_DYNAMIC_RENDER(qft_render_extended_map_reference,QftRunnerMap,extended_map_pixel,8)
#define QFT_ADVANCED_RENDER(NAME,KIND) QFT_DYNAMIC_RENDER(qft_render_advanced_##NAME,QftAdvancedMap,advanced_pixel_##NAME,16)
QFT_ADVANCED_RENDER(complex_henon,QFT_ADV_HENON)
QFT_ADVANCED_RENDER(spectral_trace,QFT_ADV_TRACE)
QFT_ADVANCED_RENDER(two_plane_lens,QFT_ADV_LENS)
QFT_ADVANCED_RENDER(shear_resonance,QFT_ADV_RESONANCE)
#undef QFT_ADVANCED_RENDER
QFT_DYNAMIC_RENDER(qft_render_advanced_reference,QftAdvancedMap,advanced_reference_pixel,8)
#define QFT_GEOMETRIC_RENDER(NAME,KIND) QFT_DYNAMIC_RENDER(qft_render_geometric_##NAME,QftGeometricMap,geometric_pixel_##NAME,16)
QFT_GEOMETRIC_RENDER(lyness,QFT_GEOM_LYNESS)
QFT_GEOMETRIC_RENDER(harper,QFT_GEOM_HARPER)
QFT_GEOMETRIC_RENDER(mobius,QFT_GEOM_MOBIUS)
QFT_GEOMETRIC_RENDER(grassmann,QFT_GEOM_GRASSMANN)
#undef QFT_GEOMETRIC_RENDER
QFT_DYNAMIC_RENDER(qft_render_geometric_reference,QftGeometricMap,geometric_reference_pixel,8)
#define QFT_STRUCTURE_RENDER(NAME,KIND) QFT_DYNAMIC_RENDER(qft_render_structure_field_##NAME,QftStructureField,structure_pixel_##NAME,16)
QFT_STRUCTURE_RENDER(elliptic_chords,QFT_STRUCT_ELLIPTIC)
QFT_STRUCTURE_RENDER(umbilic_cascade,QFT_STRUCT_UMBILIC)
QFT_STRUCTURE_RENDER(hyperbolic_mirrors,QFT_STRUCT_HYPERBOLIC)
QFT_STRUCTURE_RENDER(lee_yang,QFT_STRUCT_YANG)
#undef QFT_STRUCTURE_RENDER
QFT_DYNAMIC_RENDER(qft_render_structure_map_reference,QftStructureField,structure_map_reference,8)
#undef QFT_DYNAMIC_RENDER

extern "C" __attribute__((global))
void qft_prepare_herglotz(const QftNBodyFrame *frame,QftHerglotzNode *nodes) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i>=QFT_HERGLOTZ_SIDE*QFT_HERGLOTZ_SIDE) return;
    double step=herglotz_spacing();
    double x=(i%QFT_HERGLOTZ_SIDE)*step-QFT_HERGLOTZ_EXTENT;
    double y=(i/QFT_HERGLOTZ_SIDE)*step-QFT_HERGLOTZ_EXTENT;
    double base=n_body_potential_depth(frame,x,y,frame->potential_softening2),height=0.;
    if (base>frame->herglotz_level) {
        double lower=0.,upper=frame->total_mass*frame->potential_scale/frame->herglotz_level-frame->potential_softening;
        for (unsigned s=0;s<11;++s) {
            double mid=.5*(lower+upper),offset=mid+frame->potential_softening;
            double depth=n_body_potential_depth(frame,x,y,offset*offset);
            if (depth>frame->herglotz_level) lower=mid;
            else upper=mid;
        }
        height=.5*(lower+upper);
    }
    nodes[i]=(QftHerglotzNode){height,base};
}

extern "C" __attribute__((global))
void qft_prepare_herglotz_spans(unsigned w,unsigned h,const QftHerglotzNode *nodes,QftHerglotzSpan *spans) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i>=w*QFT_HERGLOTZ_STRIPS) return;
    unsigned x=i%w,strip=i/w;
    double u;
    unsigned col=herglotz_cell(live_seed(x,0,w,h).re,&u);
    unsigned row=QFT_HERGLOTZ_SIDE-1-strip*QFT_HERGLOTZ_STRIP,end=row-QFT_HERGLOTZ_STRIP;
    double lo=__builtin_inf(),hi=-__builtin_inf();
    for (;;) {
        double y=herglotz_project(herglotz_row_y(row),herglotz_row(nodes,row,col,u).height);
        lo=__builtin_fmin(lo,y);
        hi=__builtin_fmax(hi,y);
        if (row==end) break;
        --row;
    }
    spans[i]=(QftHerglotzSpan){lo,hi};
}

extern "C" __attribute__((global))
void qft_project_herglotz_markers(QftNBodyFrame *frame,const QftHerglotzNode *nodes) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i>=frame->count) return;
    QftFiveBodyPoint *p=&frame->marker[i].position[QFT_FIVE_BODY_TRAIL_SEGMENTS];
    double height=herglotz_marker_height(nodes,p->x,p->y);
    p->y=herglotz_project(p->y,height+.028);
}

extern "C" __attribute__((global))
void qft_prepare_n_body_tiles(unsigned w,unsigned h,const QftNBodyFrame *frame,QftNBodyTile *tiles) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned columns=(w+QFT_N_BODY_TILE-1)/QFT_N_BODY_TILE,rows=(h+QFT_N_BODY_TILE-1)/QFT_N_BODY_TILE;
    if (i>=columns*rows) return;
    unsigned x=(i%columns)*QFT_N_BODY_TILE,y=(i/columns)*QFT_N_BODY_TILE;
    unsigned last_x=x+QFT_N_BODY_TILE-1,last_y=y+QFT_N_BODY_TILE-1;
    Pair a=live_seed(x,y,w,h),b=live_seed(last_x<w?last_x:w-1,last_y<h?last_y:h-1,w,h);
    QftFiveBodyPoint lo={a.re,a.im},hi={b.re,b.im};
    QftNBodyTile *tile=&tiles[i];
    double pitch=frame->pixel_pitch,trail=1.6*pitch;
    for (unsigned word=0;word*64<frame->count;++word) {
        unsigned end=(word+1)*64;
        if (end>frame->count) end=frame->count;
        unsigned long long dots=0,trails=0;
        for (unsigned j=word*64;j<end;++j) {
            const QftFiveBodyMarker *marker=&frame->marker[j];
            unsigned long long bit=1ull<<(j%64);
            QftFiveBodyPoint p=marker->position[QFT_FIVE_BODY_TRAIL_SEGMENTS];
            if (n_body_overlaps(p,p,lo,hi,2.75*(marker->radius_pixels*pitch))) dots|=bit;
            if (!frame->draw_trails || !n_body_overlaps(marker->lo,marker->hi,lo,hi,trail)) continue;
            unsigned segments=0;
            for (unsigned k=0;k<QFT_FIVE_BODY_TRAIL_SEGMENTS;++k) {
                QftFiveBodyPoint s=marker->position[k],t=marker->position[k+1];
                if ((s.x!=t.x || s.y!=t.y) && n_body_overlaps(s,t,lo,hi,trail)) segments|=1u<<k;
            }
            if (segments) {
                trails|=bit;
                tile->segments[j]=(unsigned short)segments;
            }
        }
        tile->dots[word]=dots;
        tile->trails[word]=trails;
    }
}

#define QFT_N_BODY_RENDER(NAME,BX,USE_TILES) \
extern "C" __attribute__((global)) \
void NAME(unsigned w,unsigned h,const QftNBodyFrame *frame,const QftNBodyTile *tiles, \
          float gain,float hue_cos,float hue_sin,float exposure,unsigned view,unsigned *packed_rgb,const QftHerglotzNode *nodes,const QftHerglotzSpan *spans) { \
    unsigned x=(BX)*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x(); \
    unsigned y=(64/(BX))*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y(); \
    if (x>=w || y>=h) return; \
    unsigned columns=(w+QFT_N_BODY_TILE-1)/QFT_N_BODY_TILE; \
    const QftNBodyTile *tile=USE_TILES?&tiles[(y/QFT_N_BODY_TILE)*columns+x/QFT_N_BODY_TILE]:0; \
    Pair z=live_seed(x,y,w,h); \
    Ink color=view==QFT_N_BODY_HERGLOTZ?herglotz_scene(nodes,USE_TILES?spans+x:0,w,z.re,z.im,gain/(1.f+gain)):five_body_background(z.re,z.im); \
    packed_rgb[y*w+x]=display_rgb(n_body_pixel(frame,z.re,z.im,view,gain,tile,color),hue_cos,hue_sin,exposure); \
}
QFT_N_BODY_RENDER(qft_render_n_body,16,1)
QFT_N_BODY_RENDER(qft_render_n_body_reference,8,0)
#undef QFT_N_BODY_RENDER

extern "C" __attribute__((global))
void qft_prepare_jacobi_axes(unsigned w,unsigned h,double *axes) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i<w) axes[i]=live_seed(i,0,w,h).re;
    else if (i-w<h) axes[i]=live_seed(0,i-w,w,h).im;
}

extern "C" __attribute__((global))
void qft_render_structure_field_jacobi_sweep(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                                              QftStructureField map,float gain,float hue_cos,float hue_sin,float exposure,
                                              unsigned view,unsigned *packed_rgb,const double *axes) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    Ink ink=structure_pixel_jacobi_sweep(&map,axes[x],axes[w+y],depth,view,gain);
    packed_rgb[y*w+x]=display_rgb(ink,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_prepare_refraction_axes(unsigned w,unsigned h,QftRefractionMap map,QftMapPoint *axes) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i<w) axes[i]=qft_refraction_entry(&map,live_seed(i,0,w,h).re);
    else if (i-w<h) axes[i]=qft_refraction_boundary(live_seed(0,i-w,w,h).im);
}

extern "C" __attribute__((global))
void qft_render_geometric_refraction(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                                     QftGeometricMap map,float gain,float hue_cos,float hue_sin,float exposure,
                                     unsigned view,unsigned *packed_rgb,const QftMapPoint *axes) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    QftMapReading r=qft_refraction_trace(&map.rule.refraction,axes[w+y],axes[x],depth);
    Ink color=geometric_map_ink(QFT_GEOM_REFRACTION,r,view,gain);
    packed_rgb[y*w+x]=display_rgb(color,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_prepare_holonomy_axes(unsigned w,unsigned h,QftLoopDrive drive,QftLoopAxis *axes) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i<w) axes[i]=qft_loop_column(&drive,live_seed(i,0,w,h).re);
    else if (i-w<h) axes[i]=qft_loop_row(&drive,live_seed(0,i-w,w,h).im);
}

extern "C" __attribute__((global))
void qft_render_advanced_holonomy(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                                  QftAdvancedMap map,float gain,float hue_cos,float hue_sin,float exposure,
                                  unsigned view,unsigned *packed_rgb,const QftLoopAxis *axes) {
    (void)cos_phase;(void)sin_phase;(void)map;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    QftMapReading r=qft_loop_read(axes[x],axes[w+y],depth);
    Ink color=advanced_map_ink(QFT_ADV_HOLONOMY,r,view,gain);
    packed_rgb[y*w+x]=display_rgb(color,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_prepare_layered_rows(unsigned w,unsigned h,QftLayeredField map,double *horizontal) {
    unsigned y=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (y<h) horizontal[y]=map.strength==0.?0.:qft_field_horizontal(&map,live_seed(0,y,w,h).im);
}

extern "C" __attribute__((global))
void qft_render_layered_field(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                              QftLayeredField map,float gain,float hue_cos,float hue_sin,float exposure,
                              unsigned view,unsigned *packed_rgb,const double *horizontal) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    Pair z=live_seed(x,y,w,h);
    if (map.strength!=0.) {
        z.re+=horizontal[y];
        z.im+=qft_field_vertical(&map,z.re);
    }
    Ink ink=moving_field_pixel(&map.field,z.re,z.im,depth,view,gain);
    packed_rgb[y*w+x]=display_rgb(ink,hue_cos,hue_sin,exposure);
}

#define QFT_ORBIT_RENDER(NAME,FIELD,DRIVER) \
extern "C" __attribute__((global)) \
void qft_render_orbit_##NAME(unsigned w,unsigned h,unsigned iterations,double cos_phase,double sin_phase, \
                             QftOrbitField map,float gain,float hue_cos,float hue_sin,float exposure, \
                             unsigned view,unsigned *packed_rgb,const double *horizontal) { \
    (void)cos_phase;(void)sin_phase; \
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x(); \
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y(); \
    if (x>=w || y>=h) return; \
    map.layer.field.kind=(FIELD); \
    map.layer.driver.kind=(DRIVER); \
    Pair z=live_seed(x,y,w,h); \
    if (map.layer.strength!=0.) { \
        z.re+=horizontal[y]; \
        z.im+=qft_orbit_vertical(&map.layer,z.re,iterations); \
        qft_field_orbit(&map,iterations,&z.re,&z.im); \
    } \
    Ink ink=moving_field_pixel(&map.layer.field,z.re,z.im,16,view,gain); \
    packed_rgb[y*w+x]=display_rgb(ink,hue_cos,hue_sin,exposure); \
}
QFT_FIELD_PAIRS(QFT_ORBIT_RENDER)
#undef QFT_ORBIT_RENDER

static __attribute__((device)) inline Ink rho_ink(QftRhoPortrait map,double x,unsigned degree,
                                                unsigned band,unsigned view,float gain) {
    QftRhoDyadicResult sample=qft_rho_portrait_sample(map,x,degree,band);
    float strength;
    if (view==1) {
        strength=(float)sample.relative_depletion;
    } else {
        /* Curvature divided by Z_k*Z_(k+2), without multiplying two
           potentially tiny detector representatives. */
        double defect=sample.effective_defect;
        double value=view==0?defect:sample.relative_depletion*(defect/(1.+defect));
        strength=value>0.?.72f+.065f*__builtin_amdgcn_logf((float)value):0.f;
    }
    strength*=.75f+.25f*gain;
    strength=strength<0.f?0.f:strength>1.f?1.f:strength;
    const Ink night={.033f,.047f,.084f},light={.99f,.94f,.78f};
    const Ink cool={.14f,.74f,.79f},warm={.94f,.40f,.25f};
    Ink tone=band<QFT_RHO_STEPS?cool:warm;
    return mix_ink(mix_ink(night,tone,strength),light,.30f*strength*strength);
}

/* The sample is constant within each vertical step band. Render it once
   per column and band, then write every row belonging to that sample. */
static __attribute__((device)) inline unsigned rho_band_start(unsigned band,unsigned side,unsigned h) {
    if (band==0) return 0;
    if (band==QFT_RHO_BANDS) return h;
    long long n=2ll*side*band+QFT_RHO_BANDS*((long long)h-side-1);
    return (unsigned)((n+2*QFT_RHO_BANDS-1)/(2*QFT_RHO_BANDS));
}

extern "C" __attribute__((global))
void qft_render_rho(unsigned w,unsigned h,unsigned degree,double cos_phase,double sin_phase,
                    QftRhoPortrait map,float gain,float hue_cos,float hue_sin,float exposure,
                    unsigned view,unsigned *pixels) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned band=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || band>=QFT_RHO_BANDS) return;
    unsigned side=w<h?w:h;
    unsigned first=rho_band_start(band,side,h),end=rho_band_start(band+1,side,h);
    if (first==end) return;
    Ink ink=rho_ink(map,live_seed(x,0,w,h).re,degree,band,view,gain);
    unsigned rgb=display_rgb(ink,hue_cos,hue_sin,exposure);
    for (unsigned y=first;y<end;++y) pixels[y*w+x]=rgb;
}

extern "C" __attribute__((global))
void qft_render_rho_reference(unsigned w,unsigned h,unsigned degree,double cos_phase,double sin_phase,
                              QftRhoPortrait map,float gain,float hue_cos,float hue_sin,float exposure,
                              unsigned view,unsigned *pixels) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    unsigned side=w<h?w:h;
    long long row=2ll*y+1+side-h;
    unsigned band=row<=0?0:row>=2ll*side?QFT_RHO_BANDS-1:(unsigned)(QFT_RHO_BANDS*row/(2ll*side));
    Ink ink=rho_ink(map,live_seed(x,y,w,h).re,degree,band,view,gain);
    pixels[y*w+x]=display_rgb(ink,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_check_rho(QftRhoDyadicResult *results) {
    unsigned i=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if (i<QFT_RHO_CHECK_COUNT && __builtin_amdgcn_workitem_id_y()==0)
        results[i]=qft_rho_check_sample(i);
}

/* Every seeded Schur stage squares the input first. Opposite seeds thus
   have the same first proposal, all later proposals and all three views. */
extern "C" __attribute__((global))
void qft_render_schur_pairs(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                            QftSeededOrbitsMap map,float gain,float hue_cos,float hue_sin,float exposure,
                            unsigned view,unsigned *packed_rgb) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=(h+1)/2) return;
    unsigned mx=w-1-x,my=h-1-y;
    if (y==my && x>mx) return;
    Pair z=live_seed(x,y,w,h);
    Ink color=qft_seeded_orbits_pixel(&map,z.re,z.im,depth,view,gain);
    unsigned rgb=display_rgb(color,hue_cos,hue_sin,exposure);
    packed_rgb[y*w+x]=rgb;
    if (x!=mx || y!=my) packed_rgb[my*w+mx]=rgb;
}

/* The rotor commutes with (q,p) -> (-q,-p). Its initial-momentum tangent
   and closest-return distance agree, while accumulated impulse changes sign. */
extern "C" __attribute__((global))
void qft_render_rotor_pairs(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                            QftDynamicShearMap map,float gain,float hue_cos,float hue_sin,float exposure,
                            unsigned view,unsigned *packed_rgb) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=(h+1)/2) return;
    unsigned mx=w-1-x,my=h-1-y;
    if (y==my && x>mx) return;
    Pair z=live_seed(x,y,w,h);
    QftDynamicShearSample sample=qft_ds_rotor(&map,z.re*map.scale,z.im*map.scale,depth,view);
    float contrast=.55f+.48f*gain;
    unsigned rgb=display_rgb(qft_ds_rotor_color(sample,view,contrast),hue_cos,hue_sin,exposure);
    packed_rgb[y*w+x]=rgb;
    if (x==mx && y==my) return;
    if (view==QFT_DS_ROTOR_TRANSPORT) {
        sample.impulse=-sample.impulse;
        rgb=display_rgb(qft_ds_rotor_color(sample,view,contrast),hue_cos,hue_sin,exposure);
    }
    packed_rgb[my*w+mx]=rgb;
}

static __attribute__((device)) inline Ink structure_ink(const QftStructureMap *map,Pair z,
                                                        unsigned depth,unsigned view,float gain) {
    switch (map->candidate) {
    case QFT_BASE_CIRCLE_PACKING: return qft_packing_pixel(&map->model.packing,z.re,z.im,depth,view,gain);
    case QFT_BASE_GOLAY_PAIR: return qft_golay_pixel(&map->model.golay,z.re,z.im,depth,view,gain);
    case QFT_BASE_OPEN_BAKER: return qft_baker_pixel(&map->model.baker,z.re,z.im,depth,view,gain);
    case QFT_BASE_ADMISSION_ORBIT: return qft_admission_orbit_pixel(&map->model.admission_orbit,z.re,z.im,depth,view,gain);
    case QFT_BASE_ADMISSION_SHELL: return qft_admission_shell_pixel(&map->model.admission_shell,z.re,z.im,depth,view,gain);
    default: return qft_sponge_pixel(&map->model.sponge,z.re,z.im,depth,view,gain);
    }
}

/* A second launch layout checks both tail dimensions against one directly
   evaluated sample per pixel, including Golay without its line cache. */
extern "C" __attribute__((global))
void qft_render_structure_reference(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                                    QftStructureMap map,float gain,float hue_cos,float hue_sin,float exposure,
                                    unsigned view,unsigned *packed_rgb) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    Ink color=structure_ink(&map,live_seed(x,y,w,h),depth,view,gain);
    packed_rgb[y*w+x]=display_rgb(color,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_structure(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                          QftStructureMap map,float gain,float hue_cos,float hue_sin,float exposure,
                          unsigned view,unsigned *packed_rgb) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    Ink color=structure_ink(&map,live_seed(x,y,w,h),depth,view,gain);
    packed_rgb[y*w+x]=display_rgb(color,hue_cos,hue_sin,exposure);
}

/* Keep the long homogeneous orbit in its own kernel so its register use
   and occupancy are independent of the other structures. */
extern "C" __attribute__((global))
void qft_render_admission_orbit(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                          QftAdmissionOrbitMap map,float gain,float hue_cos,float hue_sin,float exposure,
                          unsigned view,unsigned *packed_rgb) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    Pair z=live_seed(x,y,w,h);
    Ink color=qft_admission_orbit_pixel(&map,z.re,z.im,depth,view,gain);
    packed_rgb[y*w+x]=display_rgb(color,hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_golay(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                      QftStructureMap map,float gain,float hue_cos,float hue_sin,float exposure,
                      unsigned view,unsigned *packed_rgb,const QftGolayAxis *axes) {
    (void)depth;(void)cos_phase;(void)sin_phase;
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    Ink color=qft_golay_cached_pixel(&map.model.golay,axes[x],axes[w+y],view,gain);
    packed_rgb[y*w+x]=display_rgb(color,hue_cos,hue_sin,exposure);
}

/* All three observables are even under (x,y) -> (-x,-y): winding changes
   sign but the direction axis and its length do not. Use a display-space
   logarithm only for the many decades of tangent length. */
static __attribute__((device)) inline Ink twist_ink(QftTwistSample p,unsigned view,float gain) {
    const Ink night={.034f,.055f,.102f},aqua={.14f,.81f,.78f};
    const Ink coral={.98f,.39f,.32f},gold={1.f,.84f,.47f},violet={.46f,.40f,.84f};
    if (!p.valid) return night;
    float contrast=.7f+.3f*gain;
    if (view==QFT_T_WINDING) {
        float u=__builtin_fabsf((float)p.wind_x),v=__builtin_fabsf((float)p.wind_y);
        float span=u+v,axis=u/(span+.0001f);
        Ink family=p.wind_x*p.wind_y<0. ? mix_ink(coral,gold,axis) : mix_ink(violet,aqua,axis);
        float level=6.f*span,edge=level-(float)(int)(level+.5f);
        float ridge=1.f/(1.f+260.f*edge*edge);
        return mix_ink(night,family,span/(span+.065f/contrast)*(.44f+.52f*ridge));
    }
    if (view==QFT_T_STRETCH) {
        /* .5*log2(stretch2) is the doubling count of the tangent length. */
        /* Bound the norm of either shear and its inverse by 1+|gain| <= 9.
           Sixteen pairs keep the squared length within 9^(+/-64). Scaling
           by 2^120 once covers both tails before the display conversion. */
        double stretch=p.stretch2;
        float exponent=0.f;
        if (stretch>=0x1p120) {stretch*=0x1p-120;exponent=120.f;}
        else if (stretch<0x1p-120) {stretch*=0x1p120;exponent=-120.f;}
        float oct=.5f*(__builtin_amdgcn_logf((float)stretch)+exponent);
        float m=__builtin_fabsf(oct);
        float band=m-(float)(int)(m+.5f);
        float ridge=1.f/(1.f+140.f*band*band);
        Ink family=oct<0.f ? aqua : mix_ink(coral,gold,m/(m+3.f));
        return mix_ink(night,family,.12f+.55f*m/(m+1.f/contrast)+.30f*ridge);
    }
    if (!p.return_step) return night;
    float near=1.f/(1.f+(18.f+22.f*contrast)*(float)p.return2);
    const Ink steps[]={aqua,coral,gold,violet};
    return mix_ink(night,steps[(p.return_step-1u)&3u],.045f+.93f*near);
}

static __attribute__((device)) inline Ink carry_ink(QftCarries p,unsigned depth,unsigned view,float gain) {
    const Ink night={.018f,.024f,.046f},paper={1.f,.92f,.72f};
    float contrast=(.70f+.30f*gain);
    if (view==QFT_C_LACE) {
        /* Odd binomial coefficients trace the unbroken parchment lace.
           The next two valuation levels reveal its first cut edges. */
        if (!p.count) return paper;
        const Ink vermilion={1.f,.32f,.11f},mulberry={.57f,.11f,.29f};
        if (p.count==1) return mix_ink(night,vermilion,contrast/(contrast+.24f));
        if (p.count==2) return mix_ink(night,mulberry,contrast/(contrast+.55f));
        return mix_ink(night,mulberry,contrast/(contrast+2.f*(float)p.count));
    }
    if (view==QFT_C_CHAINS) {
        if (!p.longest) return night;
        const Ink azure={.10f,.49f,.95f},mint={.32f,1.f,.77f};
        float run=(float)p.longest;
        float value=(run-.65f)*contrast;
        return mix_ink(night,mix_ink(azure,mint,(run-1.f)/(run+1.5f)),
                       value*value/(value*value+2.f));
    }
    if (!p.top) return night;
    const Ink scale_inks[]={{.97f,.28f,.47f},{1.f,.74f,.25f},{.16f,.86f,.86f},{.54f,.43f,.98f}};
    float edges=contrast*(float)p.transitions;
    return mix_ink(night,scale_inks[(depth-p.top)&3u],.20f+.77f*edges/(edges+1.5f));
}

static __attribute__((device)) inline Ink logistic_ink(QftLogisticSample p,unsigned depth,unsigned view,float gain) {
    const Ink night={.024f,.026f,.066f},plum={.48f,.16f,.43f},honey={1.f,.72f,.28f};
    const Ink teal={.13f,.87f,.82f},pearl={1.f,.93f,.74f};
    if (!depth) return night;
    float contrast=.7f+.3f*gain;
    if (view==QFT_L_MULTIPLIER) {
        if (p.multiplier==0.) return pearl;
        double m=p.multiplier;
        int exponent=p.exponent;
        if (m>=0x1p112) {m*=0x1p-160;exponent+=160;}
        else if (m<0x1p-112) {m*=0x1p160;exponent-=160;}
        /* Signed doublings per measured step; the log is display-only. */
        float bits=(__builtin_amdgcn_logf((float)m)+(float)exponent)/(3.f*(float)depth);
        float magnitude=__builtin_fabsf(bits),amount=contrast*magnitude/(.22f+contrast*magnitude);
        if (bits>=0.f) return mix_ink(night,teal,amount);
        float band=4.f*magnitude;
        band-=(float)(int)(band+.5f);
        float glint=1.f/(1.f+64.f*band*band);
        return mix_ink(night,mix_ink(plum,honey,amount),amount*(.68f+.30f*glint));
    }
    if (view==QFT_L_RETURN) {
        float one=1.f/(1.f+(40.f+65.f*contrast)*(float)p.one_word);
        float two=depth<2?0.f:1.f/(1.f+(40.f+65.f*contrast)*(float)p.two_words);
        Ink ground=mix_ink(night,(Ink){.69f,.32f,.92f},.84f*two);
        return mix_ink(ground,teal,.90f*one);
    }
    const Ink words[]={{.18f,.28f,.51f},{.88f,.30f,.39f},{.14f,.72f,.69f},{.98f,.65f,.25f},
                       {.49f,.31f,.83f},{.99f,.41f,.59f},{.30f,.67f,1.f},{.90f,.83f,.63f}};
    float visits=(float)p.right_visits/(3.f*(float)depth);
    return mix_ink(night,words[p.word],.24f+.73f*contrast*visits/(.23f+contrast*visits));
}

extern "C" __attribute__((global))
void qft_render_field(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                      QftFieldMap map,float gain,float hue_cos,float hue_sin,float exposure,
                      unsigned view,unsigned *packed_rgb,unsigned model) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair seed=live_seed(x,y,width,height);
    if (model==QFT_BASE_FORCED_LOGISTIC) {
        QftLogisticRates r=qft_logistic_rates(&map,seed.re,seed.im,cos_phase,sin_phase);
        Ink color=logistic_ink(qft_logistic_reference(r,depth),depth,view,gain);
        packed_rgb[y*width+x]=r.valid?display_rgb(color,hue_cos,hue_sin,exposure):0u;
        return;
    }
    if (model==QFT_BASE_PASCAL_CARRY) {
        QftCarryCell cell=qft_carry_cell(&map,seed.re,seed.im,depth,cos_phase,sin_phase);
        Ink color=carry_ink(qft_carry_reference(cell),depth,view,gain);
        packed_rgb[y*width+x]=cell.valid?display_rgb(color,hue_cos,hue_sin,exposure):0u;
        return;
    }
    if (model==QFT_BASE_LINKED_TWIST) {
        /* Full-raster reference evaluates both antipodes independently,
           tracking every observable regardless of the selected projection. */
        QftTwistSample p=qft_twist_observe(&map,seed.re,seed.im,(int)depth,cos_phase,sin_phase,QFT_T_ALL);
        packed_rgb[y*width+x]=display_rgb(twist_ink(p,view,gain),hue_cos,hue_sin,exposure);
        return;
    }
    QftFieldSample s;
    if (model<=QFT_BASE_PHOENIX)
        s=qft_escape_evaluate(&map,model,seed.re,seed.im,(int)depth,cos_phase,sin_phase);
    else if (model==QFT_BASE_CAYLEY)
        s=qft_cayley_evaluate(&map,seed.re,seed.im,(int)depth,cos_phase,sin_phase);
    else
        s=qft_fold_evaluate(&map,model,seed.re,seed.im,(int)depth,cos_phase,sin_phase);
    packed_rgb[y*width+x]=display_rgb(field_ink(s,model,view,gain),hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_logistic(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                         QftFieldMap map,float gain,float hue_cos,float hue_sin,float exposure,
                         unsigned view,unsigned *packed_rgb) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair z=live_seed(x,y,width,height);
    QftLogisticRates r=qft_logistic_rates(&map,z.re,z.im,cos_phase,sin_phase);
    QftLogisticSample p;
    if (view==QFT_L_MULTIPLIER) p=qft_logistic_observe(r,depth,QFT_L_MULTIPLIER);
    else if (view==QFT_L_RETURN) p=qft_logistic_observe(r,depth,QFT_L_RETURN);
    else p=qft_logistic_observe(r,depth,QFT_L_ITINERARY);
    packed_rgb[y*width+x]=r.valid?display_rgb(logistic_ink(p,depth,view,gain),hue_cos,hue_sin,exposure):0u;
}


/* Equal-index diagonals sample the same z=x+y+z0 on the unit torus.
   Form the centered numerator before division to keep rectangular crops
   and direct and cached samples on exactly the same FP64 lattice. */
static __attribute__((device)) inline double ggh_turn(unsigned axis,unsigned i,unsigned w,unsigned h,
                                                       const QftGghMap *map) {
    unsigned side=w<h?w:h;
    double centered=axis==2 ? (double)i+1.-.5*((double)w+h)
                            : (double)i+.5-.5*(axis==0?w:h);
    double turn=(6.*centered/side)*map->zoom;
    return axis==2 ? turn+map->z_offset : turn;
}

extern "C" __attribute__((global))
void qft_prepare_ggh(unsigned w,unsigned h,unsigned depth,QftGghMap map,QftGghAxis *lines) {
    unsigned i=64*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    (void)depth;
    if (i<w) lines[i]=qft_ggh_axis(&map,0,ggh_turn(0,i,w,h,&map));
    if (i<h) lines[w+i]=qft_ggh_axis(&map,1,ggh_turn(1,i,w,h,&map));
    if (i<w+h-1) lines[w+h+i]=qft_ggh_axis(&map,2,ggh_turn(2,i,w,h,&map));
}

static __attribute__((device)) inline Ink ggh_ink(double observed,const QftGghMap *map,unsigned view,float gain) {
    const Ink deep={.021f,.046f,.084f},jade={.035f,.43f,.42f},ice={.56f,.95f,.84f};
    const Ink red={.80f,.17f,.20f},copper={.99f,.56f,.24f},bone={.98f,.95f,.75f};
    float contrast=.45f+.55f*gain;
    if (view==QFT_GGH_HELICITY) {
        float value=(float)(observed/map->helicity_scale);
        float strength=contrast*__builtin_fabsf(value);
        float t=strength/(.37f+strength);
        Ink flank=value<0.f ? jade : red;
        Ink end=value<0.f ? ice : copper;
        return t<.58f ? mix_ink(deep,flank,t/.58f) : mix_ink(flank,end,(t-.58f)/.42f);
    }
    if (view==QFT_GGH_ENSTROPHY) {
        float power=(float)(observed/map->enstrophy_scale)*contrast;
        float t=power/(1.f+power);
        const Ink violet={.28f,.17f,.51f};
        if (t<.42f) return mix_ink(deep,violet,t/.42f);
        if (t<.72f) return mix_ink(violet,copper,(t-.42f)/.30f);
        return mix_ink(copper,bone,(t-.72f)/.28f);
    }
    float density=(float)observed;
    float t=density/(1.f+density);
    Ink background=t<.5f ? mix_ink(deep,jade,2.f*t) : mix_ink(jade,copper,2.f*t-1.f);
    /* The contour stays at the spatial mean even while gain changes. */
    float distance=contrast*__builtin_fabsf(density-1.f);
    float contour=1.f/(1.f+620.f*distance*distance);
    return mix_ink(background,bone,.86f*contour);
}

extern "C" __attribute__((global))
void qft_render_ggh_reference(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                              QftGghMap map,float gain,float hue_cos,float hue_sin,float exposure,
                              unsigned view,unsigned *packed_rgb) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    (void)depth;(void)cos_phase;(void)sin_phase;
    QftGghAxis ax=qft_ggh_axis(&map,0,ggh_turn(0,x,w,h,&map));
    QftGghAxis ay=qft_ggh_axis(&map,1,ggh_turn(1,y,w,h,&map));
    QftGghAxis az=qft_ggh_axis(&map,2,ggh_turn(2,x+y,w,h,&map));
    double observed=qft_ggh_observe(view,ax,ay,az);
    packed_rgb[y*w+x]=display_rgb(ggh_ink(observed,&map,view,gain),hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_ggh(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                    QftGghMap map,float gain,float hue_cos,float hue_sin,float exposure,
                    unsigned view,unsigned *packed_rgb,const QftGghAxis *lines) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    (void)depth;(void)cos_phase;(void)sin_phase;
    double observed=qft_ggh_observe(view,lines[x],lines[w+y],lines[w+h+x+y]);
    packed_rgb[y*w+x]=display_rgb(ggh_ink(observed,&map,view,gain),hue_cos,hue_sin,exposure);
}


static __attribute__((device)) inline Ink qqrh_ink(QftQqrhSample p,unsigned view,float gain) {
    const Ink night={.032f,.037f,.085f},indigo={.20f,.22f,.53f},blue={.18f,.59f,.83f};
    const Ink plum={.48f,.17f,.40f},flame={.95f,.39f,.21f},ivory={1.f,.88f,.63f};
    if (!p.steps) return night;
    float contrast=.45f+.55f*gain;
    float last=(float)p.last2;
    if (view==QFT_QQRH_ESCAPE) {
        if (!p.escaped) {
            float t=contrast*last/(1.f+contrast*last);
            return mix_ink(night,plum,t);
        }
        float overshoot=(last-16.f)/(last+16.f);
        float dwell=(float)p.steps-.78f*overshoot;
        float brightness=dwell*contrast/(3.5f+dwell*contrast);
        float band=dwell*.36f;
        band-=__builtin_floorf(band);
        float crest=1.f-__builtin_fabsf(2.f*band-1.f);
        Ink coast=mix_ink(indigo,blue,brightness);
        return mix_ink(coast,ivory,brightness*(.19f+.79f*crest*crest));
    }
    if (view==QFT_QQRH_WEDGE) {
        float share=(float)p.visits/(float)p.steps;
        float duration=(float)p.steps*contrast/(2.4f+(float)p.steps*contrast);
        Ink region=share<.5f ? mix_ink(indigo,flame,2.f*share) :
                               mix_ink(flame,ivory,2.f*share-1.f);
        return mix_ink(night,region,duration);
    }
    float d=(float)p.closest2;
    float near=1.f/(1.f+4.f*contrast*d);
    if (near<.34f) return mix_ink(night,indigo,near/.34f);
    if (near<.72f) return mix_ink(indigo,flame,(near-.34f)/.38f);
    return mix_ink(flame,ivory,(near-.72f)/.28f);
}

static __attribute__((device)) inline unsigned qqrh_pixel(const QftQqrhMap *map,Pair z,unsigned depth,
                        unsigned view,float gain,float hue_cos,float hue_sin,float exposure) {
    double x=z.re*map->zoom,y=z.im*map->zoom;
    if (map->candidate>=QFT_BASE_WEDGE_CLOVER) {
        unsigned observer=qft_wedge_observer(map->candidate,view);
        QftQqrhSample sample=qft_wedge_evaluate(map,map->candidate,x,y,depth,observer);
        if (observer==QFT_WEDGE_RETURN) {
            if (sample.steps<2) return display_rgb((Ink){.032f,.037f,.085f},hue_cos,hue_sin,exposure);
            observer=QFT_QQRH_ROOT;
        } else if (observer==QFT_WEDGE_SWITCHES) {
            if (sample.steps>1) --sample.steps;
            observer=QFT_QQRH_WEDGE;
        }
        return display_rgb(qqrh_ink(sample,observer,gain),hue_cos,hue_sin,exposure);
    }
    QftQqrhSample p;
    if (view==QFT_QQRH_ESCAPE) p=qft_qqrh_evaluate(map,x,y,depth,QFT_QQRH_ESCAPE);
    else if (view==QFT_QQRH_WEDGE) p=qft_qqrh_evaluate(map,x,y,depth,QFT_QQRH_WEDGE);
    else p=qft_qqrh_evaluate(map,x,y,depth,QFT_QQRH_ROOT);
    return display_rgb(qqrh_ink(p,view,gain),hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_qqrh_reference(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                               QftQqrhMap map,float gain,float hue_cos,float hue_sin,float exposure,
                               unsigned view,unsigned *packed_rgb) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=h) return;
    (void)cos_phase;(void)sin_phase;
    packed_rgb[y*w+x]=qqrh_pixel(&map,live_seed(x,y,w,h),depth,view,gain,hue_cos,hue_sin,exposure);
}

/* W and -W coincide after the first square. The three observables start
   at that first image, so both signed seeds have exactly the same color. */
extern "C" __attribute__((global))
void qft_render_qqrh(unsigned w,unsigned h,unsigned depth,double cos_phase,double sin_phase,
                     QftQqrhMap map,float gain,float hue_cos,float hue_sin,float exposure,
                     unsigned view,unsigned *packed_rgb) {
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=w || y>=(h+1)/2) return;
    unsigned i=y*w+x,opposite=w*h-1-i;
    if (i>opposite) return;
    (void)cos_phase;(void)sin_phase;
    unsigned rgb=qqrh_pixel(&map,live_seed(x,y,w,h),depth,view,gain,hue_cos,hue_sin,exposure);
    packed_rgb[i]=rgb;
    if (i!=opposite) packed_rgb[opposite]=rgb;
}

static __attribute__((device)) inline Ink talbot_ink(QftTalbotSample p,unsigned view,float gain,
                                                     float reflect_x,float reflect_y) {
    const Ink night={.018f,.027f,.090f},blue={.115f,.37f,.78f};
    const Ink lagoon={.09f,.84f,.77f},pearl={1.f,.88f,.58f};
    float re=(float)p.wave.re,im=(float)p.wave.im;
    float power=(float)(p.wave.re*p.wave.re+p.wave.im*p.wave.im);
    float contrast=.7f+.3f*gain;
    if (view==QFT_D_INTENSITY) {
        float light=power*contrast/(power*contrast+.74f);
        if (light<.32f) return mix_ink(night,blue,light/.32f);
        if (light<.70f) return mix_ink(blue,lagoon,(light-.32f)/.38f);
        return mix_ink(lagoon,pearl,(light-.70f)/.30f);
    }
    float u,v,light;
    if (view==QFT_D_PHASE) {
        float size=__builtin_fabsf(re)+__builtin_fabsf(im);
        if (size==0.f) return night;
        u=re/size;v=im/size;
        light=contrast*size/(contrast*size+.18f);
    } else {
        /* Physical current j=2 Im(conj(psi) grad psi), in grating coordinates. */
        float jx=reflect_x*(float)(2.*(p.wave.re*p.dx.im-p.wave.im*p.dx.re));
        float jy=reflect_y*(float)(2.*(p.wave.re*p.dy.im-p.wave.im*p.dy.re));
        float size=__builtin_fabsf(jx)+__builtin_fabsf(jy);
        if (size==0.f) return night;
        u=jx/size;v=jy/size;
        light=contrast*size/(contrast*size+1.5f);
    }
    Ink direction={.55f+.43f*u,.51f+.45f*v,.53f-.42f*u-.39f*v};
    return mix_ink(night,direction,light);
}

extern "C" __attribute__((global))
void qft_render_talbot_reference(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                                QftTalbotMap map,float gain,float hue_cos,float hue_sin,float exposure,
                                unsigned view,unsigned *packed_rgb) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair z=live_seed(x,y,width,height);
    QftTalbotSample p=qft_talbot_evaluate(&map,z.re*map.zoom,z.im*map.zoom,depth,1);
    packed_rgb[y*width+x]=display_rgb(talbot_ink(p,view,gain,1.f,1.f),hue_cos,hue_sin,exposure);
}

extern "C" __attribute__((global))
void qft_render_talbot(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                      QftTalbotMap map,float gain,float hue_cos,float hue_sin,float exposure,
                      unsigned view,unsigned *packed_rgb) {
    (void)cos_phase;(void)sin_phase;
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=(width+1)/2 || y>=(height+1)/2) return;
    Pair z=live_seed(x,y,width,height);
    QftTalbotSample p;
    if (view==QFT_D_CURRENT) p=qft_talbot_evaluate(&map,z.re*map.zoom,z.im*map.zoom,depth,1);
    else p=qft_talbot_evaluate(&map,z.re*map.zoom,z.im*map.zoom,depth,0);
    unsigned mx=width-1-x,my=height-1-y;
    unsigned a=display_rgb(talbot_ink(p,view,gain,1.f,1.f),hue_cos,hue_sin,exposure);
    packed_rgb[y*width+x]=a;
    if (x!=mx) packed_rgb[y*width+mx]=view==QFT_D_CURRENT?
        display_rgb(talbot_ink(p,view,gain,-1.f,1.f),hue_cos,hue_sin,exposure):a;
    if (y!=my) {
        packed_rgb[my*width+x]=view==QFT_D_CURRENT?
            display_rgb(talbot_ink(p,view,gain,1.f,-1.f),hue_cos,hue_sin,exposure):a;
        if (x!=mx) packed_rgb[my*width+mx]=view==QFT_D_CURRENT?
            display_rgb(talbot_ink(p,view,gain,-1.f,-1.f),hue_cos,hue_sin,exposure):a;
    }
}

extern "C" __attribute__((global))
void qft_render_carry(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                      QftFieldMap map,float gain,float hue_cos,float hue_sin,float exposure,
                      unsigned view,unsigned *packed_rgb) {
    unsigned x=8*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=8*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=height) return;
    Pair z=live_seed(x,y,width,height);
    QftCarryCell cell=qft_carry_cell(&map,z.re,z.im,depth,cos_phase,sin_phase);
    Ink color=carry_ink(qft_carry_observe(cell,view),depth,view,gain);
    packed_rgb[y*width+x]=cell.valid?display_rgb(color,hue_cos,hue_sin,exposure):0u;
}

extern "C" __attribute__((global))
void qft_render_twist(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                      QftFieldMap map,float gain,float hue_cos,float hue_sin,float exposure,
                      unsigned view,unsigned *packed_rgb) {
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=(height+1)/2) return;
    unsigned index=y*width+x,opposite=width*height-1-index;
    if (index>opposite) return;
    Pair z=live_seed(x,y,width,height);
    QftTwistSample p;
    if (view==QFT_T_WINDING) p=qft_twist_observe(&map,z.re,z.im,(int)depth,cos_phase,sin_phase,QFT_T_WINDING);
    else if (view==QFT_T_STRETCH) p=qft_twist_observe(&map,z.re,z.im,(int)depth,cos_phase,sin_phase,QFT_T_STRETCH);
    else p=qft_twist_observe(&map,z.re,z.im,(int)depth,cos_phase,sin_phase,QFT_T_RETURN);
    unsigned color=display_rgb(twist_ink(p,view,gain),hue_cos,hue_sin,exposure);
    packed_rgb[index]=color;
    if (index!=opposite) packed_rgb[opposite]=color;
}

/* McMullen is odd. Each work item evaluates one antipodal pair and writes
   both endpoints into the complete native raster. An odd grid has one
   unpaired center pixel; it is the exact pole. */
extern "C" __attribute__((global))
void qft_render_mcmullen(unsigned width,unsigned height,unsigned depth,double cos_phase,double sin_phase,
                         QftFieldMap map,float gain,float hue_cos,float hue_sin,float exposure,
                         unsigned view,unsigned *packed_rgb) {
    unsigned x=16*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    unsigned y=4*__builtin_amdgcn_workgroup_id_y()+__builtin_amdgcn_workitem_id_y();
    if (x>=width || y>=(height+1)/2) return;
    unsigned index=y*width+x,opposite=width*height-1-index;
    if (index>opposite) return;
    Pair seed=live_seed(x,y,width,height);
    int opposite_label;
    QftFieldSample s=qft_escape_evaluate_pair(&map,QFT_BASE_MCMULLEN,seed.re,seed.im,(int)depth,
                                               cos_phase,sin_phase,&opposite_label);
    unsigned color=display_rgb(field_ink(s,QFT_BASE_MCMULLEN,view,gain),hue_cos,hue_sin,exposure);
    packed_rgb[index]=color;
    if (index!=opposite) {
        if (view==1 && s.resolved && s.label!=opposite_label) {
            s.label=opposite_label;
            color=display_rgb(field_ink(s,QFT_BASE_MCMULLEN,view,gain),hue_cos,hue_sin,exposure);
        }
        packed_rgb[opposite]=color;
    }
}
