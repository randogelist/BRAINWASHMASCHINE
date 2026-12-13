#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bench_hip.h"
#include "model_catalogue.h"
#include "review_batch.h"
#include "../logic/qft_critical_dual.h"
#include "../logic/qft_time_loop.h"
#include "../logic/qft_seed.h"
#include "../sliders/inspector_geometry.h"
#include "../sliders/inspector_model.h"

enum { SIDE=512, VIEWS=3, RAW=48, PROFILE=24, ROUNDS=RAW+PROFILE,
       MAX_CASES=5*2*5*VIEWS }; /* five candidates, two depths, five time samples */
_Static_assert(QFT_REVIEW_BENCH_ITEMS*2*3*VIEWS<=MAX_CASES,"five-candidate case storage");
enum { TOTAL, SUBMIT, WAIT, HOST_COPY, DISPATCH, READBACK, PREPARE, METRICS };
typedef struct { double ms[METRICS]; } Frame;
typedef struct {
    int knob,tick,batch_slot;
    double target,unit,physical;
    double loop_radius,loop_turn;
    size_t neutral_reversal_changed;
    uint64_t rgb_signature;
    size_t moving_changed,reseed_changed,twist_changed,bend_changed,squeeze_changed,pulse_changed,layer_changed;
    size_t rail_changed[3];
    QftTimeLoop clock;
    QftVisualSettings settings,baseline;
    Frame test[ROUNDS],base[ROUNDS];
} Case;
static Case cases[MAX_CASES];
static unsigned width=SIDE,height=SIDE;
static uint32_t *pixels;
static const char *names[FIELD_KNOBS]={"depth","phase","dual_gain","linear_gain","quadratic_gain","hue","exposure"};
static double ms_per_tick;
static uint32_t rng=0x5ca1ab1eu;

static void fail(const char *msg) {
    fprintf(stderr,"control-bench: %s\n",msg);
    exit(EXIT_FAILURE);
}

static void set_control(QftVisualSettings *s,int knob,double x) {
    switch(knob) {
    case DEPTH: s->depth=(unsigned)x; break;
    case PHASE: s->phase=x; break;
    case DUAL_GAIN: s->dual_gain=x; break;
    case LINEAR_GAIN: s->linear_gain=x; break;
    case QUADRATIC_GAIN: s->quadratic_gain=x; break;
    case HUE: s->hue=x; break;
    case EXPOSURE: s->exposure=x; break;
    }
}

static int make_cases(QftVisualSettings base) {
    const double pi=knobs[PHASE].hi;
    const double targets[FIELD_KNOBS][5]={
        {0,3,8,16}, {-pi,-pi*.5,0,pi*.5,pi}, {knobs[DUAL_GAIN].lo,1,2.5,knobs[DUAL_GAIN].hi},
        {0,.5,1,2}, {0,.5,1,2}, {-pi,-pi*.5,0,pi*.5,pi}, {knobs[EXPOSURE].lo,.5,1,2}
    };
    const int count[FIELD_KNOBS]={4,5,4,4,4,5,4};
    int n=0;
    for (unsigned view=0;view<VIEWS;++view) for (int k=0;k<FIELD_KNOBS;++k) {
        for (int i=0;i<count[k];++i) {
            Case *c=&cases[n++];
            InspectorRail rail;
            QftRegime point;
            c->knob=k;
            c->target=targets[k][i];
            if (!qft_regime_init(&point,c->target) || !inspector_restore(&rail,k,&point,0))
                fail("invalid sweep target");
            c->tick=(int)(inspector_position(&rail)*INSPECTOR_TICKS+.5);
            inspector_init(&rail,k);
            inspector_drag(&rail,(double)c->tick/INSPECTOR_TICKS);
            c->unit=inspector_parameter_unit(&rail);
            c->physical=inspector_physical_value(&rail);
            c->settings=base;
            c->settings.view=view;
            c->baseline=c->settings;
            set_control(&c->settings,k,c->physical);
        }
    }
    return n;
}

static int make_loop_cases(Case *out,QftVisualSettings base,unsigned comparison_model) {
    /* Identity and the four cardinal samples of a radius-1/2 circle about 1+0i. */
    const double offsets[][2]={{0,0},{.5,0},{0,.5},{-.5,0},{0,-.5}};
    int n=0;
    for(unsigned view=0;view<VIEWS;++view) for(int i=0;i<5;++i) {
        Case *c=&out[n++];
        c->settings=base;
        c->settings.view=view;
        c->baseline=c->settings;
        c->settings.time_re_offset=offsets[i][0];
        c->settings.time_im_offset=offsets[i][1];
        if (comparison_model) {
            c->baseline=c->settings;
            c->settings.base_fractal=comparison_model;
            if (comparison_model==QFT_BASE_SEXTIC) {
                c->baseline.base_fractal=QFT_BASE_HALLEY;
                /* The final quarter-turn follows the other principal square root. */
                c->settings.root_sheet_swap=i==4;
            }
        }
        c->loop_radius=i?.5:0;
        c->loop_turn=i?(i-1)*.25:0;
    }
    return n;
}

typedef struct { int width,height; UINT dpi; } PrimaryDisplay;

static PrimaryDisplay fullscreen_grid(int wide) {
    DPI_AWARENESS_CONTEXT original=SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    if (!original) fail("cannot enable per-monitor DPI awareness");
    HMONITOR primary=MonitorFromPoint((POINT){0,0},MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info={.cbSize=sizeof info};
    if (!GetMonitorInfoW(primary,&info)) fail("cannot read the primary monitor's physical bounds");
    const RECT bounds=info.rcMonitor;
    /* Query the same effective DPI as an explorer window on this monitor. */
    HWND probe=CreateWindowExW(0,L"STATIC",L"",WS_POPUP,bounds.left,bounds.top,1,1,
                               NULL,NULL,GetModuleHandleW(NULL),NULL);
    if (!probe) fail("cannot query the primary monitor's window DPI");
    PrimaryDisplay display={(int)(bounds.right-bounds.left),(int)(bounds.bottom-bounds.top),GetDpiForWindow(probe)};
    DestroyWindow(probe);
    SetThreadDpiAwarenessContext(original);
    if (display.width<1 || display.height<1 || !display.dpi) fail("invalid primary monitor geometry");
    if (wide) {
        width=(unsigned)display.width;height=(unsigned)display.height;
    } else {
        width=height=(unsigned)inspector_docked_side(display.width,display.height,display.dpi);
    }
    return display;
}

static int make_fullscreen_cases(QftVisualSettings defaults) {
    const unsigned depths[]={defaults.depth,QFT_CRITICAL_MAX_DEPTH};
    int n=0;
    for (unsigned id=QFT_BASE_CRITICAL_DUAL;id<=QFT_BASE_RHO_DYADIC;++id) {
        for (size_t d=0;d<sizeof depths/sizeof depths[0];++d) {
            Case *c=&cases[n++];
            c->baseline=defaults;
            c->baseline.base_fractal=id;
            c->baseline.depth=depths[d];
            c->settings=c->baseline;
            c->loop_radius=.5;
            c->settings.time_re_offset=c->loop_radius;
        }
    }
    return n;
}

static int qqrh_candidate(unsigned model) {
    return model==QFT_BASE_QQRH_WEDGE || (model>=QFT_BASE_WEDGE_CLOVER && model<=QFT_BASE_WEDGE_GATE);
}

static int moving_candidate(unsigned model) {
    return model==QFT_BASE_TALBOT || model==QFT_BASE_GGH_TORUS || qqrh_candidate(model) ||
           (model>=QFT_BASE_CIRCLE_PACKING && model<=QFT_BASE_MAP_LEE_YANG) || model==QFT_BASE_N_BODY;
}

static int make_candidate_cases(Case *out,QftVisualSettings defaults,unsigned model,int batch_slot,int perturbed,int asymmetric,int squeezed,int runner,int gravity_view) {
    const int orbit=qft_base_has_runner_controls(model);
    const unsigned depths[]={orbit?QFT_ORBIT_FIELD_DEFAULT_ITERATIONS:model>=QFT_BASE_PASCAL_CARRY?8:3,
                             orbit?QFT_ORBIT_FIELD_MAX_ITERATIONS:16};
    const double reversal[]={0.,.5,0x1.fffffffffffffp-1};
    int n=0;
    unsigned first=gravity_view>=0?(unsigned)gravity_view:0,end=gravity_view>=0?first+1:VIEWS;
    for (unsigned view=first;view<end;++view)
        for (unsigned d=0;d<2u+(model==QFT_BASE_N_BODY);++d)
        for (int preset=0;preset<(d==2?1:3);++preset) {
        if (gravity_view>=0 && !(d==2 || (d==0 && preset>0))) continue;
        Case *c=&out[n++];
        c->batch_slot=batch_slot;
        c->settings=defaults;
        c->settings.base_fractal=model;
        c->settings.depth=depths[d%2];c->settings.view=view;
        if (perturbed) {
            const double twists[]={QFT_QG_PHASE_TWIST_DEFAULT,-QFT_QG_PHASE_TWIST_LIMIT,QFT_QG_PHASE_TWIST_LIMIT};
            c->settings.phase_twist=twists[preset];
        }
        if (asymmetric) {
            const double bends[]={QFT_QG_SEED_BEND_DEFAULT,-QFT_QG_SEED_BEND_LIMIT,QFT_QG_SEED_BEND_LIMIT};
            c->settings.seed_bend=bends[preset];
        }
        if (squeezed) {
            const double strengths[]={QFT_QG_SQUEEZE_DEFAULT,-QFT_QG_SQUEEZE_LIMIT,QFT_QG_SQUEEZE_LIMIT};
            c->settings.squeeze=strengths[preset];
        }
        if (qft_base_is_quantum_pulse(model)) {
            const double strengths[]={QFT_QG_PULSE_DEFAULT,-QFT_QG_PULSE_LIMIT,QFT_QG_PULSE_LIMIT};
            c->settings.pulse_strength=strengths[preset];
        }
        if (qft_base_is_seeded(model)) {
            const uint64_t seeds[]={0,UINT64_MAX,UINT64_C(0x87ce35a91dd46f20)};
            c->settings.seed=seeds[preset];
        }
        if (qft_base_has_linear_time(model)) {
            int map=qft_base_is_runner_map(model) || qft_base_is_advanced_map(model) || qft_base_is_geometric_map(model) ||
                    qft_base_is_structure_map(model);
            const double times[]={map?0.:2.,17.,model==QFT_BASE_N_BODY?24.:64.};
            if (model==QFT_BASE_N_BODY) {
                const unsigned counts[2][3]={{5,QFT_N_BODY_DEFAULT_COUNT,64},{32,128,QFT_N_BODY_MAX_COUNT}};
                c->settings.body_count=d==2?QFT_N_BODY_MAX_COUNT:counts[d][preset];
            }
            if (qft_base_is_layered_field(model) || orbit) {
                const double coupling[]={1.,.55,2.};
                c->settings.quadratic_gain=coupling[preset];
            }
            c->loop_turn=times[preset];
            c->settings.simulation_time=c->loop_turn;
            if (runner && preset) {
                double sign=preset==1?-1.:1.;
                c->settings.driver_lag=sign*QFT_ORBIT_DRIVER_LAG_LIMIT;
                c->settings.kick_separation=sign*QFT_ORBIT_KICK_SEPARATION_LIMIT;
                c->settings.kick_balance=sign*QFT_ORBIT_KICK_BALANCE_LIMIT;
            }
            qft_time_loop_init_linear(&c->clock,400,0);
            qft_time_loop_set(&c->clock,1.,0.,0.,0);
            c->clock.anchor_turn=c->loop_turn;
            c->baseline=c->settings;
            continue;
        }
        if (moving_candidate(model)) {
            c->loop_radius=.5;
            if (model==QFT_BASE_TALBOT) {
                const double times[]={0.,.125,.173};
                c->loop_turn=asin(times[preset]/c->loop_radius)/0x1.921fb54442d18p+2;
                c->settings.time_im_offset=times[preset];
                c->settings.time_re_offset=sqrt(.25-times[preset]*times[preset]);
            } else {
                const double turns[]={0.,.125,.375};
                c->loop_turn=model==QFT_BASE_FIVE_BODY && !preset ? .03125 : turns[preset];
                if (preset==2) {
                    c->settings.phase=.3125;
                    c->settings.linear_gain=.25;
                    c->settings.quadratic_gain=1.75;
                }
            }
            qft_time_loop_init(&c->clock,400,0);
            qft_time_loop_set(&c->clock,.0625,c->loop_radius,0.,0);
            c->clock.anchor_turn=c->loop_turn;
            if (model!=QFT_BASE_TALBOT) {
                QftTimePoint initial=qft_time_loop_sample(&c->clock,0);
                c->settings.time_im_offset=initial.im_offset;
                c->settings.time_re_offset=initial.re_offset;
            }
            c->baseline=c->settings;
            continue;
        }
        if (model==QFT_BASE_LINKED_TWIST) c->settings.shear_reversal=reversal[preset];
        c->loop_radius=preset?.5:0.;
        if (preset==1) c->settings.time_re_offset=.5;
        if (preset==2) {
            c->loop_turn=.25;c->settings.time_im_offset=.5;
            c->settings.linear_gain=.25;c->settings.quadratic_gain=1.75;
            c->settings.phase=.3125;c->settings.dual_gain=3.;
            c->settings.hue=-.375;c->settings.exposure=1.125;
        }
        c->baseline=c->settings;
    }
    return n;
}

/* For each view/depth triplet, compare adjacent reversal settings while all
   other controls and complex time stay at the neutral preset. */
static void check_reversal_effect(RenderGpu *gpu,int n,uint32_t *reference) {
    size_t count=(size_t)width*height;
    for (int i=0;i<n;++i) {
        QftVisualSettings s=cases[i-i%3].settings;
        s.shear_reversal=cases[i].settings.shear_reversal;
        if (!render_gpu_live(gpu,width,height,&s,pixels)) fail("reversal-only dispatch failed");
        if (i%3) {
            size_t changed=0;
            for (size_t k=0;k<count;++k) changed+=pixels[k]!=reference[k];
            if (!changed) fail("adjacent reversal values produced identical neutral-control images");
            cases[i].neutral_reversal_changed=changed;
        }
        memcpy(reference,pixels,count*sizeof *reference);
    }
}

static QftVisualSettings moving_settings(QftVisualSettings s,const QftTimeLoop *clock,int tick) {
    QftTimePoint point=qft_time_loop_sample(clock,tick);
    s.time_re_offset=point.re_offset;s.time_im_offset=point.im_offset;
    s.simulation_time=clock->linear?point.turn:0.;
    return s;
}

static int real_wave_current(const QftVisualSettings *s) {
    /* At time zero every mode is real and Im(conj(psi)*grad(psi)) vanishes. */
    return s->base_fractal==QFT_BASE_TALBOT && s->view==2 && s->time_im_offset==0.;
}

static void fail_frame(const QftVisualSettings *s,int i,const char *reason) {
    fprintf(stderr,"control-bench: %s case %d, depth %u, view %u: %s\n",
            qft_model_info(s->base_fractal)->operator_tag,i,s->depth,s->view,reason);
    exit(EXIT_FAILURE);
}

static void check_candidate_frames(RenderGpu *gpu,int n,size_t capacity,PrimaryDisplay display,int runner) {
    const unsigned grids[][2]={{width,height},{129,129},{127,64},{64,127},{1,15},{15,1},
        {(unsigned)display.width,(unsigned)display.height}};
    size_t display_grid=sizeof grids/sizeof *grids-1;
    size_t grid_count=display_grid+(cases[0].settings.base_fractal>=QFT_BASE_FORCED_LOGISTIC);
    uint32_t *reference=malloc(capacity*sizeof *reference);
    if (!reference) fail("cannot allocate a comparison frame");
    for (int i=0;i<n;++i) {
        unsigned model=cases[i].settings.base_fractal;
        if (!qqrh_candidate(model) || (i && model==cases[i-1].settings.base_fractal)) continue;
        QftVisualSettings boundary=cases[i].settings;
        boundary.time_re_offset=.6;boundary.time_im_offset=.8;
        if (!render_gpu_live(gpu,1,1,&boundary,pixels)) fail("QQRH rejected time on the unit circle");
        boundary.time_im_offset=.9;
        if (render_gpu_live(gpu,1,1,&boundary,pixels)) fail("QQRH accepted time outside the disk");
        boundary.time_re_offset=DBL_MAX;
        if (render_gpu_live(gpu,1,1,&boundary,pixels)) fail("QQRH accepted an oversized time component");
    }
    for (size_t grid=0;grid<grid_count;grid++) {
        unsigned w=grids[grid][0],h=grids[grid][1];
        size_t count=(size_t)w*h;
        for (int i=0;i<n;i++) {
            QftVisualSettings s=cases[i].settings;
            if (grid>0 && grid<display_grid && i%3==1) {
                /* Include exact pole/axis samples, depth zero, and slider endpoints. */
                s.depth=s.base_fractal==QFT_BASE_RHO_DYADIC || grid%2==0?1:0;
                s.phase=0.;s.time_re_offset=-1.;
                if (qqrh_candidate(s.base_fractal) || s.base_fractal>=QFT_BASE_CIRCLE_PACKING) s.time_im_offset=0.;
                s.linear_gain=0.;s.quadratic_gain=1.;
            }
            if (grid>0 && grid<display_grid && i==0 && s.base_fractal==QFT_BASE_N_BODY) {
                s.body_count=1;
                s.simulation_time=0.;
            }
            if (grid==1 && i==0 && s.base_fractal==QFT_BASE_LINKED_TWIST) {
                /* An accepted API time outside the slider range. At the exact
                   center these shears stretch beyond FP32 palette range. */
                s.view=1;s.depth=16;s.time_re_offset=11.;s.time_im_offset=-16.4;
            }
            if (!render_gpu_live(gpu,w,h,&s,pixels) || !render_gpu_candidate_reference(gpu,w,h,&s,reference,NULL))
                fail_frame(&s,i,"pixel equivalence dispatch failed");
            if (memcmp(pixels,reference,count*sizeof *reference)) {
                size_t k=0;
                while (pixels[k]==reference[k]) ++k;
                fprintf(stderr,"%s mismatch %ux%u pixel (%u,%u), case %d, depth %u, view %u: %06x != %06x\n",
                        qft_model_info(s.base_fractal)->operator_tag,w,h,(unsigned)(k%w),(unsigned)(k/w),
                        i,s.depth,s.view,pixels[k],reference[k]);
                fail("candidate pixels differ from the full-grid reference");
            }
            if (!grid && !real_wave_current(&s) && (s.base_fractal>=QFT_BASE_FORCED_LOGISTIC ||
                          (s.depth==QFT_CRITICAL_MAX_DEPTH && cases[i].loop_radius==0.))) {
                size_t k=1;
                while (k<count && pixels[k]==pixels[0]) ++k;
                if (k==count) fail_frame(&s,i,"uniform native frame");
            }
            if (!grid && s.base_fractal>=QFT_BASE_PASCAL_CARRY) {
                uint64_t hash=UINT64_C(14695981039346656037);
                for (size_t k=0;k<count;++k) hash=(hash^pixels[k])*UINT64_C(1099511628211);
                for (int j=0;j<i;++j)
                    if (cases[j].settings.base_fractal==s.base_fractal && cases[j].rgb_signature==hash &&
                        !(real_wave_current(&s) && real_wave_current(&cases[j].settings)))
                        fail_frame(&s,i,"two view, depth or control presets had the same image signature");
                cases[i].rgb_signature=hash;
                if (!render_gpu_live(gpu,w,h,&s,pixels) || memcmp(reference,pixels,count*sizeof *reference))
                    fail_frame(&s,i,"repeated frame differed at fixed controls");
                if (qft_base_is_seeded(s.base_fractal)) {
                    QftVisualSettings other=s;
                    other.seed^=UINT64_C(1)<<63;
                    if (!render_gpu_live(gpu,w,h,&other,pixels)) fail("render after reseed");
                    size_t changes=0;
                    for (size_t k=0;k<count;++k) changes+=pixels[k]!=reference[k];
                    if (!changes) fail_frame(&s,i,"changing only the seed left the native image unchanged");
                    cases[i].reseed_changed=changes;
                    if (!render_gpu_live(gpu,w,h,&s,pixels) || memcmp(reference,pixels,count*sizeof *reference))
                        fail_frame(&s,i,"restoring the seed failed to restore the image");
                }
                if (s.phase_twist!=0.) {
                    QftVisualSettings neutral=s;
                    neutral.phase_twist=0.;
                    if (!render_gpu_live(gpu,w,h,&neutral,pixels)) fail_frame(&s,i,"zero-twist render failed");
                    for (size_t k=0;k<count;++k) cases[i].twist_changed+=pixels[k]!=reference[k];
                    if (!cases[i].twist_changed) fail_frame(&s,i,"phase twist left the native image unchanged");
                }
                if (s.seed_bend!=0.) {
                    QftVisualSettings neutral=s;
                    neutral.seed_bend=0.;
                    if (!render_gpu_live(gpu,w,h,&neutral,pixels)) fail_frame(&s,i,"zero seed-bend render failed");
                    for (size_t k=0;k<count;++k) cases[i].bend_changed+=pixels[k]!=reference[k];
                    if (cases[i].bend_changed==count) fail_frame(&s,i,"seed bend changed the whole frame");
                    if (s.base_fractal==QFT_BASE_QG_FUBINI_STUDY && s.view==0) {
                        size_t broken=0;
                        for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w/2;++x)
                            broken+=reference[y*w+x]!=reference[y*w+w-1-x];
                        if (!broken) fail_frame(&s,i,"the squared-distance image stayed mirror symmetric");
                    }
                }
                if (s.squeeze!=0.) {
                    QftVisualSettings neutral=s;
                    neutral.squeeze=0.;
                    if (!render_gpu_live(gpu,w,h,&neutral,pixels)) fail_frame(&s,i,"zero squeeze render failed");
                    for (size_t k=0;k<count;++k) cases[i].squeeze_changed+=pixels[k]!=reference[k];
                    if (s.base_fractal==QFT_BASE_QG_FUBINI_STUDY && s.view==0 && w==h) {
                        size_t different=0;
                        for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x)
                            different+=reference[y*w+x]!=reference[x*w+w-1-y];
                        if (!different) fail_frame(&s,i,"the squeezed field stayed quarter-turn symmetric");
                    }
                }
                if (s.pulse_strength!=0.) {
                    QftVisualSettings neutral=s;
                    neutral.pulse_strength=0.;
                    if (!render_gpu_live(gpu,w,h,&neutral,pixels)) fail_frame(&s,i,"zero pulse render failed");
                    for (size_t k=0;k<count;++k) cases[i].pulse_changed+=pixels[k]!=reference[k];
                    if (s.base_fractal==QFT_BASE_QG_PULSE_OCTUPOLE && s.view==0 && w==h) {
                        size_t different=0;
                        for (unsigned y=0;y<h;++y) for (unsigned x=0;x<w;++x)
                            different+=reference[y*w+x]!=reference[x*w+w-1-y];
                        if (!different) fail_frame(&s,i,"the pulsed field stayed quarter-turn symmetric");
                    }
                }
                if (runner && i%3==0) {
                    const double limits[]={QFT_ORBIT_DRIVER_LAG_LIMIT,QFT_ORBIT_KICK_SEPARATION_LIMIT,QFT_ORBIT_KICK_BALANCE_LIMIT};
                    for (unsigned knob=0;knob<3;++knob) {
                        for (int sign=-1;sign<=1;sign+=2) {
                            QftVisualSettings changed=s;
                            double *rail[]={&changed.driver_lag,&changed.kick_separation,&changed.kick_balance};
                            *rail[knob]=sign*limits[knob];
                            if (!render_gpu_live(gpu,w,h,&changed,pixels))
                                fail_frame(&s,i,"orbit runner rail failed to render");
                            size_t changed_pixels=0;
                            for (size_t k=0;k<count;++k) changed_pixels+=pixels[k]!=reference[k];
                            if (!changed_pixels) fail_frame(&s,i,"an orbit runner rail endpoint left the image unchanged");
                            cases[i].rail_changed[knob]+=changed_pixels;
                        }
                    }
                }
                if (qft_base_is_layered_field(s.base_fractal) || qft_base_is_orbit_field(s.base_fractal)) {
                    int orbit=qft_base_is_orbit_field(s.base_fractal);
                    QftVisualSettings parent=s;
                    parent.base_fractal=orbit?QFT_BASE_LAYERED_SOURCES+(s.base_fractal-QFT_BASE_ORBIT_SOURCES):
                                              QFT_BASE_COHERENT_SOURCES+(s.base_fractal-QFT_BASE_LAYERED_SOURCES);
                    if (orbit) parent.depth=16;
                    if (!render_gpu_live(gpu,w,h,&parent,pixels)) fail_frame(&s,i,"parent field dispatch failed");
                    for (size_t k=0;k<count;++k) cases[i].layer_changed+=pixels[k]!=reference[k];
                    if (!cases[i].layer_changed) fail_frame(&s,i,"additional map left the native image unchanged");
                    QftVisualSettings neutral=s;
                    if (orbit) neutral.depth=0;
                    else neutral.quadratic_gain=parent.quadratic_gain=0.;
                    if (!render_gpu_live(gpu,w,h,&neutral,pixels) ||
                        !render_gpu_live(gpu,w,h,&parent,reference) ||
                        memcmp(pixels,reference,count*sizeof *reference))
                        fail_frame(&s,i,"neutral map did not recover the parent field");
                    if (!render_gpu_candidate_reference(gpu,w,h,&s,reference,NULL))
                        fail_frame(&s,i,"cannot restore coupled reference frame");
                }
                if (moving_candidate(s.base_fractal)) {
                    s=moving_settings(s,&cases[i].clock,1);
                    if (!render_gpu_live(gpu,w,h,&s,pixels)) fail("moving candidate frame failed");
                    size_t changed=0;
                    for (size_t k=0;k<count;++k) changed+=pixels[k]!=reference[k];
                    if (!changed) fail_frame(&s,i,"full clock tick produced no visible evolution");
                    cases[i].moving_changed=changed;
                    if (!render_gpu_candidate_reference(gpu,w,h,&s,reference,NULL) ||
                        memcmp(reference,pixels,count*sizeof *reference)) fail("moving candidate frame differed from reference");
                }
            }
        }
    }
    if (cases[0].settings.seed_bend!=0.) {
        size_t changed[QFT_REVIEW_BENCH_ITEMS]={0};
        for (int i=0;i<n;++i) changed[cases[i].batch_slot-1]+=cases[i].bend_changed;
        for (int i=0;i<QFT_REVIEW_BENCH_ITEMS;++i)
            if (!changed[i]) fail("seed bend left every tested frame of a candidate unchanged");
    }
    if (cases[0].settings.squeeze!=0.) {
        size_t changed[QFT_REVIEW_BENCH_ITEMS]={0};
        for (int i=0;i<n;++i) changed[cases[i].batch_slot-1]+=cases[i].squeeze_changed;
        for (int i=0;i<QFT_REVIEW_BENCH_ITEMS;++i)
            if (!changed[i]) fail("squeeze left every tested frame of a candidate unchanged");
    }
    if (cases[0].settings.pulse_strength!=0.) {
        size_t changed[QFT_REVIEW_BENCH_ITEMS]={0};
        for (int i=0;i<n;++i) changed[cases[i].batch_slot-1]+=cases[i].pulse_changed;
        for (int i=0;i<QFT_REVIEW_BENCH_ITEMS;++i)
            if (!changed[i]) fail("a pulse left every tested frame of its candidate unchanged");
    }
    if (cases[0].settings.base_fractal==QFT_BASE_LINKED_TWIST) check_reversal_effect(gpu,n,reference);
    free(reference);
}

static void shuffle(unsigned *order,int n) {
    for (int i=n-1;i>0;--i) {
        rng^=rng<<13; rng^=rng>>17; rng^=rng<<5;
        unsigned j=rng%(unsigned)(i+1),t=order[i];
        order[i]=order[j];order[j]=t;
    }
}

static Frame measure(RenderGpu *gpu,const QftVisualSettings *s,int profile,int reference,
                     const QftTimeLoop *clock,int tick) {
    LARGE_INTEGER a,b;
    QftGpuTiming stages;
    QueryPerformanceCounter(&a);
    QftVisualSettings moving;
    if (clock && (tick || s->base_fractal!=QFT_BASE_TALBOT)) {
        moving=moving_settings(*s,clock,tick);
        if (qft_base_is_seeded(s->base_fractal) && !qft_base_is_five_body(s->base_fractal) &&
            s->base_fractal!=QFT_BASE_N_BODY && tick>=9) {
            uint64_t stream=s->seed+(uint64_t)(tick/9-1)*UINT64_C(0x9e3779b97f4a7c15);
            moving.seed=qft_seed_next(&stream);
        }
        s=&moving;
    }
    int ok=reference?render_gpu_candidate_reference(gpu,width,height,s,pixels,profile?&stages:NULL):
                     render_gpu_live_timed(gpu,width,height,s,pixels,profile?&stages:NULL);
    QueryPerformanceCounter(&b);
    if (!ok) fail("HIP frame did not complete");
    Frame result={{(b.QuadPart-a.QuadPart)*ms_per_tick}};
    if (profile) {
        result.ms[SUBMIT]=stages.submit_ms;
        result.ms[WAIT]=stages.wait_ms;
        result.ms[HOST_COPY]=stages.host_copy_ms;
        result.ms[DISPATCH]=stages.dispatch_ms;
        result.ms[READBACK]=stages.readback_span_ms;
        result.ms[PREPARE]=stages.prepare_ms;
    }
    return result;
}

static int compare(const void *p,const void *q) {
    double a=*(const double*)p,b=*(const double*)q;
    return (a>b)-(a<b);
}
typedef struct { double median,p95,lo,hi,maximum; int misses,valid; } Stats;
enum { TEST, BASE, PAIRED };

static Stats describe(const Case *c,int metric,int group,int first,int n) {
    double x[RAW];
    Stats s={0};
    for (int i=0;i<n;++i) {
        double t=c->test[first+i].ms[metric], b=c->base[first+i].ms[metric];
        if (group!=BASE && (!isfinite(t) || t<0.)) continue;
        if (group!=TEST && (!isfinite(b) || b<0.)) continue;
        double value=group==TEST?t:group==BASE?b:t-b;
        x[s.valid++]=value;
        s.misses+=value>2.5;
    }
    n=s.valid;
    if (!n) {
        s.median=s.p95=s.lo=s.hi=NAN;
        return s;
    }
    qsort(x,(size_t)n,sizeof *x,compare);
    s.median=.5*(x[(n-1)/2]+x[n/2]);
    s.p95=x[(95*n+99)/100-1];
    s.maximum=x[n-1];
    /* Two-sided distribution-free interval for the median from binomial tails. */
    double probability=1.0;
    for (int i=0;i<n;++i) probability*=.5;
    double tail=probability;
    int k=0;
    while (k<n/2-1) {
        probability*=((double)n-k)/(k+1);
        if (tail+probability>.025) break;
        tail+=probability;
        ++k;
    }
    s.lo=x[k];s.hi=x[n-1-k];
    return s;
}

static void stage_time(double ms) {
    putchar('\t');
    if (isfinite(ms)) printf("%.6f",ms);
}

static void report(const Case *c,int loop,int candidate,int runner) {
    Stats test=describe(c,TOTAL,TEST,0,RAW),base=describe(c,TOTAL,BASE,0,RAW);
    Stats diff=describe(c,TOTAL,PAIRED,0,RAW);
    const char *view=qft_model_info(c->settings.base_fractal)->views[c->settings.view].tag;
    if(moving_candidate(candidate)) printf("%s\t%.17g\t%.17g\t%.17g\t%.17g",view,c->loop_radius,c->loop_turn,
                                          1+c->settings.time_re_offset,c->settings.time_im_offset);
    else if(loop) printf("%s\t%.2f\t%.2f\t%.2f\t%.2f",view,c->loop_radius,c->loop_turn,
                    1+c->settings.time_re_offset,c->settings.time_im_offset);
    else printf("%s\t%s\t%.17g\t%d\t%.17g\t%.17g",view,names[c->knob],
                c->target,c->tick,c->unit,c->physical);
    if (candidate) printf("\t%.17g\t%.17g\t%.17g\t%.17g\t%.17g\t%.17g",c->settings.phase,
                          c->settings.linear_gain,c->settings.quadratic_gain,c->settings.dual_gain,
                          c->settings.hue,c->settings.exposure);
    if (candidate==QFT_BASE_LINKED_TWIST)
        printf("\t%.17g\t%zu",c->settings.shear_reversal,c->neutral_reversal_changed);
    if (qft_base_is_quantum_geometry(candidate))
        printf("\t%.17g\t%zu\t%.17g\t%zu\t%.17g\t%zu\t%.17g\t%zu",c->settings.phase_twist,c->twist_changed,
               c->settings.seed_bend,c->bend_changed,c->settings.squeeze,c->squeeze_changed,
               c->settings.pulse_strength,c->pulse_changed);
    if (candidate>=QFT_BASE_PASCAL_CARRY) printf("\t%016llx",(unsigned long long)c->rgb_signature);
    if (moving_candidate(candidate)) printf("\t%zu",c->moving_changed);
    if (qft_base_is_layered_field(candidate) || qft_base_is_orbit_field(candidate)) printf("\t%zu",c->layer_changed);
    if (runner) printf("\t%.17g\t%.17g\t%.17g\t%zu\t%zu\t%zu",c->settings.driver_lag,
                       c->settings.kick_separation,c->settings.kick_balance,
                       c->rail_changed[0],c->rail_changed[1],c->rail_changed[2]);
    if (candidate==QFT_BASE_N_BODY) printf("\t%u",c->settings.body_count);
    if (qft_base_is_seeded(candidate)) printf("\t%016llx\t%zu",(unsigned long long)c->settings.seed,c->reseed_changed);
    printf("\t%u\t%d\t%.6f\t%.6f\t%d\t%.6f\t%.6f\t%d\t%.6f\t%.6f\t%.6f\t%d",
           c->settings.depth,RAW,test.median,test.p95,test.misses,base.median,base.p95,base.misses,
           diff.median,diff.lo,diff.hi,PROFILE);
    int metrics_end=candidate>=QFT_BASE_GGH_TORUS?METRICS:PREPARE;
    for (int metric=TOTAL;metric<metrics_end;++metric) {
        Stats prof=describe(c,metric,TEST,RAW,PROFILE);
        Stats paired=describe(c,metric,PAIRED,RAW,PROFILE);
        stage_time(prof.median);
        stage_time(prof.p95);
        stage_time(paired.median);
        if (metric==DISPATCH || metric==READBACK) {
            Stats prof_base=describe(c,metric,BASE,RAW,PROFILE);
            printf("\t%d\t%d\t%d",prof.valid,prof_base.valid,paired.valid);
        }
    }
    if (candidate) printf("\t%.6f",test.maximum);
    putchar('\n');
}

int main(int argc,char **argv) {
    int loop=argc==2 && !strcmp(argv[1],"--loop");
    int candidates=argc==2 && !strcmp(argv[1],"--candidates");
    const QftReviewBatch *batch=NULL;
    int perturbed=argc==2 && !strcmp(argv[1],"--quantum-perturbed");
    int asymmetric=argc==2 && !strcmp(argv[1],"--quantum-asymmetric");
    int squeezed=argc==2 && !strcmp(argv[1],"--quantum-squeeze");
    int pulsed=argc==2 && !strcmp(argv[1],"--quantum-pulses");
    if (pulsed) batch=&qft_review_quantum_pulses;
    if (argc==2 && !strcmp(argv[1],"--five-body")) batch=&qft_review_five_body;
    int gravity_view=-1;
    if (argc==2 && !strcmp(argv[1],"--n-body-potential")) gravity_view=QFT_N_BODY_POTENTIAL;
    if (argc==2 && !strcmp(argv[1],"--n-body-herglotz")) gravity_view=QFT_N_BODY_HERGLOTZ;
    if (gravity_view>=0 || (argc==2 && !strcmp(argv[1],"--n-body"))) batch=&qft_review_n_body;
    int map_runner=argc==2 && !strcmp(argv[1],"--map-runner");
    int map_runner_02=argc==2 && !strcmp(argv[1],"--map-runner-02");
    int map_runner_03=argc==2 && !strcmp(argv[1],"--map-runner-03");
    int map_runner_04=argc==2 && !strcmp(argv[1],"--map-runner-04");
    int map_runner_05=argc==2 && !strcmp(argv[1],"--map-runner-05");
    int runner=map_runner || map_runner_02 || map_runner_03 || map_runner_04 || map_runner_05 ||
               (argc==2 && !strcmp(argv[1],"--orbit-runner"));
    if (map_runner_05) batch=&qft_review_runner_maps_05;
    else if (map_runner_04) batch=&qft_review_runner_maps_04;
    else if (map_runner_03) batch=&qft_review_runner_maps_03;
    else if (map_runner_02) batch=&qft_review_runner_maps_02;
    else if (map_runner) batch=&qft_review_runner_maps;
    else if (runner || (argc==2 && !strcmp(argv[1],"--field-orbits"))) batch=&qft_review_orbit_fields;
    if (argc==2 && !strcmp(argv[1],"--layered-fields")) batch=&qft_review_layered_fields;
    if (argc==2 && !strcmp(argv[1],"--moving-fields")) batch=&qft_review_moving_fields;
    if (argc==2 && !strcmp(argv[1],"--density-cloud")) batch=&qft_review_density_cloud;
    if (argc==2 && !strcmp(argv[1],"--density-cloud-loop")) batch=&qft_review_density_cloud_loop;
    if (perturbed || asymmetric || squeezed || (argc==2 && !strcmp(argv[1],"--quantum"))) batch=&qft_review_quantum;
    if (argc==2 && !strcmp(argv[1],"--batch")) batch=&qft_review_seeded;
    if (argc==2 && !strcmp(argv[1],"--batch-04")) batch=&qft_review_dynamics;
    if (argc==2 && !strcmp(argv[1],"--batch-03")) batch=&qft_review_admission;
    if (argc==2 && !strcmp(argv[1],"--batch-02")) batch=&qft_review_structures;
    if (argc==2 && !strcmp(argv[1],"--batch-01")) batch=&qft_review_wedges;
    if(batch && batch->size>QFT_REVIEW_BENCH_ITEMS) return 2;
    unsigned candidate=batch?batch->ids[0]:0;
    if (argc==2 && !strcmp(argv[1],"--rho")) candidate=QFT_BASE_RHO_DYADIC;
    if (argc==2 && !strcmp(argv[1],"--candidate")) candidate=QFT_BASE_QQRH_WEDGE;
    if (argc==2 && !strcmp(argv[1],"--ggh")) candidate=QFT_BASE_GGH_TORUS;
    if (argc==2 && !strcmp(argv[1],"--talbot")) candidate=QFT_BASE_TALBOT;
    if (argc==2 && !strcmp(argv[1],"--logistic")) candidate=QFT_BASE_FORCED_LOGISTIC;
    if (argc==2 && !strcmp(argv[1],"--pascal")) candidate=QFT_BASE_PASCAL_CARRY;
    if (argc==2 && !strcmp(argv[1],"--linked-twist")) candidate=QFT_BASE_LINKED_TWIST;
    if (argc==2 && !strcmp(argv[1],"--mcmullen")) candidate=QFT_BASE_MCMULLEN;
    int cayley=argc==2 && !strcmp(argv[1],"--cayley");
    int wide=argc==2 && !strcmp(argv[1],"--fullscreen-wide");
    int fullscreen=wide || (argc==2 && !strcmp(argv[1],"--fullscreen"));
    unsigned comparison_model=0;
    if (argc==2 && !strcmp(argv[1],"--forced")) comparison_model=QFT_BASE_FORCED_ADMISSION;
    if (argc==2 && !strcmp(argv[1],"--halley")) comparison_model=QFT_BASE_HALLEY;
    if (argc==2 && !strcmp(argv[1],"--sextic")) comparison_model=QFT_BASE_SEXTIC;
    if(argc!=1 && !loop && !comparison_model && !candidates && !candidate && !cayley && !fullscreen) {
        fputs("Usage: qft_control_bench [--loop | --halley | --sextic | --forced | --candidates | --candidate | --quantum | --quantum-perturbed | --quantum-asymmetric | --quantum-squeeze | --quantum-pulses | --five-body | --n-body | --n-body-potential | --n-body-herglotz | --moving-fields | --layered-fields | --field-orbits | --orbit-runner | --map-runner | --map-runner-02 | --map-runner-03 | --map-runner-04 | --map-runner-05 | --density-cloud | --density-cloud-loop | --rho | --batch | --batch-04 | --batch-03 | --batch-02 | --batch-01 | --ggh | --talbot | --logistic | --pascal | --linked-twist | --mcmullen | --cayley | --fullscreen | --fullscreen-wide]\n",stderr);return 2;
    }
    QftVisualSettings base={.base_fractal=QFT_BASE_CRITICAL_DUAL};
    for (int k=0;k<FIELD_KNOBS;++k) set_control(&base,k,knobs[k].value);
    int sweep_time=loop || comparison_model || candidates || candidate || cayley || fullscreen;
    int n=0;
    PrimaryDisplay display={0};
    if (candidate || fullscreen) {
        display=fullscreen_grid(wide);
        if (batch) {
            for (int i=0;i<(int)batch->size;++i)
                n+=make_candidate_cases(cases+n,base,batch->ids[i],i+1,perturbed,asymmetric,squeezed,runner,gravity_view);
        } else n=candidate?make_candidate_cases(cases,base,candidate,0,0,0,0,0,-1):make_fullscreen_cases(base);
    } else if (candidates || cayley) {
        unsigned depths[]={base.depth,QFT_CRITICAL_MAX_DEPTH};
        unsigned first=cayley?QFT_BASE_CAYLEY:QFT_BASE_JULIA;
        unsigned last=cayley?QFT_BASE_CAYLEY:QFT_BASE_LATTES;
        for (unsigned id=first;id<=last;++id) {
            base.base_fractal=id;
            for (int d=0;d<2;++d) {
                base.depth=depths[d];
                n+=make_loop_cases(cases+n,base,0);
            }
        }
    } else {
        n=sweep_time?make_loop_cases(cases,base,comparison_model):make_cases(base);
        if (comparison_model) {
            base.depth=QFT_CRITICAL_MAX_DEPTH;
            n+=make_loop_cases(cases+n,base,comparison_model);
        }
    }
    if (asymmetric) for (int i=0;i<n;++i) cases[i].baseline.seed_bend=0.;
    if (squeezed) for (int i=0;i<n;++i) cases[i].baseline.squeeze=0.;
    if (pulsed) for (int i=0;i<n;++i) cases[i].baseline.pulse_strength=0.;
    int reference_baseline=candidate && !asymmetric && !squeezed && !pulsed;
    unsigned order[MAX_CASES];
    for (int i=0;i<n;++i) order[i]=(unsigned)i;
    LARGE_INTEGER hz;
    if (!QueryPerformanceFrequency(&hz)) fail("no performance counter");
    ms_per_tick=1000./hz.QuadPart;
    RenderGpu *gpu=render_gpu_open();
    if (!gpu || !render_gpu_resize(gpu,width,height)) fail("GPU initialization failed");
    size_t pixel_count=(size_t)width*height;
    if (candidate && pixel_count<129u*129u) pixel_count=129u*129u;
    if (candidate>=QFT_BASE_FORCED_LOGISTIC) {
        size_t display_count=(size_t)display.width*display.height;
        if (pixel_count<display_count) pixel_count=display_count;
    }
    pixels=malloc(pixel_count*sizeof *pixels);
    if (!pixels) fail("cannot allocate host frame");
    if (candidate==QFT_BASE_RHO_DYADIC && !render_gpu_check_rho(gpu)) fail("oscillator CPU/HIP detector mismatch");
    if (candidate) check_candidate_frames(gpu,n,pixel_count,display,runner);
    /* Exercise every setting before collecting samples, including event creation. */
    for (int i=0;i<n;++i) {
        if (comparison_model || fullscreen || candidate) (void)measure(gpu,&cases[i].baseline,i%2,reference_baseline,NULL,0);
        (void)measure(gpu,&cases[i].settings,i%2,0,NULL,0);
    }
    for (int r=0;r<ROUNDS;++r) {
        shuffle(order,n);
        int profile=r%3==2;
        int slot=profile ? RAW+r/3 : 2*(r/3)+r%3;
        for (int i=0;i<n;++i) {
            unsigned id=order[i];
            Case *c=&cases[id];
            const QftTimeLoop *clock=candidate && moving_candidate(c->settings.base_fractal)?&c->clock:NULL;
            if ((slot+(int)id)%2) {
                c->test[slot]=measure(gpu,&c->settings,profile,0,clock,r);
                c->base[slot]=measure(gpu,&c->baseline,profile,reference_baseline,clock,r);
            } else {
                c->base[slot]=measure(gpu,&c->baseline,profile,reference_baseline,clock,r);
                c->test[slot]=measure(gpu,&c->settings,profile,0,clock,r);
            }
        }
    }
    const char *cpu=getenv("PROCESSOR_IDENTIFIER");
    printf("#gpu\t%s\n#cpu\t%s\n#logical_processors\t%lu\n#compiler\t%s\n#qpc_hz\t%lld\n",
           render_gpu_name(gpu),cpu?cpu:"unknown",(unsigned long)GetActiveProcessorCount(ALL_PROCESSOR_GROUPS),
           __VERSION__,(long long)hz.QuadPart);
    printf("#grid\t%ux%u\n#deadline_ms\t2.5\n#encoder_ticks\t%d\n#shuffle_seed\t0x5ca1ab1e\n",width,height,INSPECTOR_TICKS);
    int gate_misses=0;
    if(fullscreen || candidate) {
        printf("#display\t%dx%d\n#display_dpi\t%u\n#viewport\t%s\n",display.width,display.height,display.dpi,
               wide?"fullscreen-wide":"fullscreen-docked");
        if (candidate) {
            int misses[QFT_REVIEW_BENCH_ITEMS]={0},frames[QFT_REVIEW_BENCH_ITEMS]={0};
            double peak[QFT_REVIEW_BENCH_ITEMS]={0};
            for (int i=0;i<n;i++) {
                Stats measured=describe(&cases[i],TOTAL,TEST,0,RAW);
                int missed=measured.misses+RAW-measured.valid;
                gate_misses+=missed;
                if (batch) {
                    int slot=cases[i].batch_slot-1;
                    misses[slot]+=missed;
                    frames[slot]+=RAW;
                    if (measured.maximum>peak[slot]) peak[slot]=measured.maximum;
                }
            }
            if (batch) {
                puts("#batch_gate_columns\tslot\tcandidate\toperator_revision\tframes\tmisses\tmax_ms\tgate");
                for (int i=0;i<(int)batch->size;++i) {
                    unsigned id=batch->ids[i];
                    printf("#batch_gate\t%d\t%s\t%s\t%d\t%d\t%.6f\t%s\n",i+1,
                           qft_model_info(id)->operator_tag,qft_candidate_revision(id),
                           frames[i],misses[i],peak[i],misses[i]?"FAIL":"PASS");
                }
                if (pulsed) puts("#baseline\tzero pulse strength at the identical slot, view, controls and clock tick");
                else if (squeezed) puts("#baseline\tzero squeeze at the identical slot, view, controls and clock tick");
                else if (asymmetric) puts("#baseline\tzero seed bend at the identical slot, view, controls and clock tick");
                else puts("#baseline\tfull-grid GPU evaluation at the identical slot, view, controls and clock tick");
            } else printf("#baseline\tindependent full-grid %s GPU evaluation at identical graphics and controls\n",
                          qft_model_info(candidate)->operator_tag);
            puts("#pixel_equivalence\tall candidate cases matched packed RGB at native size, plus odd, rectangular and one-dimensional axis grids");
            if (candidate==QFT_BASE_LINKED_TWIST)
                puts("#reversal_only\tchanged native RGB pixels versus the preceding reversal value at the same depth and view; this separate check holds every other control and time neutral; zero is the comparison origin");
            if (candidate==QFT_BASE_PASCAL_CARRY)
                puts("#pascal_frames\tserial full-adder reference matched the word-parallel evaluator; all 18 native view/depth/preset images were distinct and pixel-identical on repeat");
            if (candidate==QFT_BASE_FORCED_LOGISTIC)
                puts("#logistic_frames\tall 18 native view/depth/preset images were distinct and pixel-identical on repeat; full physical display frames also matched the independent reference");
            if (candidate==QFT_BASE_TALBOT)
                puts("#talbot_frames\tstationary grid; changing only the loop time by one 2.5 ms clock tick changed the reported number of native RGB pixels; both frames matched the full-grid reference");
            if (candidate==QFT_BASE_GGH_TORUS)
                puts("#ggh_frames\tall 18 native frames were nonuniform, distinct and pixel-identical on repeat. Each changed after one 2.5 ms loop tick. Both ticks matched the full-grid reference. Full-display parity also passed.");
            if (batch)
                puts("#batch_frames\tall candidate cases were nonuniform, distinct within their slot, and pixel-identical on repeat. Each changed after one 2.5 ms clock tick. Packed RGB matched the full-grid evaluator at both native ticks and at full display size.");
            if (candidate==QFT_BASE_QQRH_WEDGE)
                puts("#qqrh_frames\tall 18 native frames were nonuniform, distinct and pixel-identical on repeat. Each changed after one 2.5 ms clock tick. Antipodal evaluation matched the full-grid evaluator at both native ticks and on the full physical display.");
            puts("#criterion\tall 48 uninstrumented synchronized candidate frames in each case at or below 2.50 ms; every overrun counts");
            printf("#gate\t%s\n#gate_misses\t%d\n#gate_frames\t%d\n",gate_misses?"FAIL":"PASS",gate_misses,n*RAW);
        } else puts("#baseline\tfirst view of each operator at the same depth and field defaults, paired against neutral time 1+0i");
    }
    else if(cayley) puts("#baseline\tslot 9 Cayley at each frozen time sample versus Cayley at neutral time 1+0i; depth, field controls and view match within each pair");
    else if(candidates) puts("#baseline\tslots 4 through 8 at each time sample versus the same operator, depth and view at time 1");
    else if(comparison_model==QFT_BASE_SEXTIC) puts("#baseline\tlifted sextic versus cubic Halley at the same depth, time, controls and view index");
    else if(comparison_model) printf("#baseline\t%s versus critical dual at the same depth, time, controls and view index\n",
                                comparison_model==QFT_BASE_HALLEY?"cubic Halley":"archived forced admission");
    else if(loop) puts("#baseline\tfrozen time 1+0i, seven field defaults, paired within the same view");
    else puts("#baseline\tseven field defaults at time 1+0i, paired within the same view");
    if(candidate==QFT_BASE_RHO_DYADIC)
        puts("#rho_cpu_hip\traw detector outputs and validity agreed across all degrees, steps and sectors for 12 projective weight pairs");
    if(candidate==QFT_BASE_TALBOT)
        puts("#time_samples\tthree starting imaginary offsets: 0, 0.125 and 0.173; each case advances one 400 Hz tick per paired round on the GUI's radius 0.5, 0.0625 Hz loop. Remaining controls stay neutral. Clock sampling and temporal coefficient preparation are inside the frame interval.");
    else if(qft_base_is_runner_map(candidate) || qft_base_is_advanced_map(candidate) || qft_base_is_geometric_map(candidate) ||
            qft_base_is_structure_map(candidate))
        puts("#time_samples\tModel times 0, 17 and 64 use coupling 1, 0.55 and 2. Playback is at 1x speed. The default 4 and maximum 6 steps were tested.");
    else if(qft_base_is_orbit_field(candidate))
        puts("#time_samples\tModel times 2, 17 and 64 use coupling 1, 0.55 and 2. Playback is at 1x speed. The default 4 and maximum 6 iterations were tested. Zero iterations matched the layered parent RGB.");
    else if(qft_base_is_layered_field(candidate))
        puts("#time_samples\tModel times 2, 17 and 64 use coupling 1, 0.55 and 2. Each pair advances one 400 Hz tick at 1x speed. Zero coupling matched the parent RGB in every native case.");
    else if(qft_base_is_moving_field(candidate))
        puts("#time_samples\tModel time starts at 2, 17 or 64. Each pair advances one 400 Hz tick at 1x speed.");
    else if(candidate==QFT_BASE_DENSITY_CLOUD_LIVE)
        puts("#time_samples\tModel time starts at 2, 17 or 64. Each pair advances one 400 Hz tick at 1x speed. Incremental integration is inside the frame interval.");
    else if(candidate==QFT_BASE_FIVE_BODY)
        puts("#time_samples\t1/32, 1/8 and 3/8 starting turns on the opening radius-0.5, 0.0625 Hz loop. Each pair advances one 400 Hz tick. The first turn gives both trail lengths a visible history.");
    else if(candidate>=QFT_BASE_GGH_TORUS)
        puts("#time_samples\t0, 1/8 and 3/8 starting turns on a radius-0.5 loop at 0.0625 Hz; the third preset also varies three field controls. Each paired round advances one 400 Hz tick. Clock sampling and operator preparation are inside the frame interval.");
    else if(candidate) puts("#time_samples\tneutral time and controls, rightmost radius-0.5 sample, upper radius-0.5 sample with mixed controls");
    else if(fullscreen) puts("#time_samples\tstatic unit duration and the rightmost sample of a radius-0.5 circle");
    else if(sweep_time) puts("#time_samples\tstatic unit duration and radius 0.5 at quarter turns; timings measure one frozen sample. Frequency controls traversal, in cycles per second.");
    puts("#samples\t48 plain and 24 instrumented paired rounds per case, interleaved 2:1, balanced AB/BA");
    if (gravity_view==QFT_N_BODY_HERGLOTZ)
        puts("#n_body_herglotz\tThe fixed 97 by 97 equipotential mesh uses all masses at counts 12, 64 and 256, at model times 17, 24 and 2, respectively.");
    else if (gravity_view==QFT_N_BODY_POTENTIAL)
        puts("#n_body_potential\tPotential at counts 12, 64 and 256 and model times 17, 24 and 2, respectively. All bodies contribute at every pixel.");
    else if (candidate==QFT_BASE_N_BODY)
        puts("#n_body\tCounts 5, 12 and 64 at trail depth 8, and counts 32, 128 and 256 at depth 16. The times are 2, 17 and 24. Count 256 also ran at time 2 and depth 8. One-body parity was checked on ragged grids.");
    if (qft_base_is_five_body(candidate) || candidate==QFT_BASE_N_BODY)
        puts("#seeds\tThree fixed seeded trajectories. Flipping only the high seed bit changes the image; restoring it must reproduce every pixel. Seed integration is warmed up before steady-state timings.");
    else if (qft_base_is_seeded(candidate))
        puts("#seeds\tThree starting seeds, eight deterministic seed groups per preset. Every ninth round selects the next SplitMix64 seed. Each reference pair shares seed and clock. Flipping only the high seed bit changes the image; restoring it must reproduce every pixel.");
    if (runner) puts("#runner_rails\tOpening preset holds all three runner rails at zero. Other presets apply matched negative and positive limits. Endpoint pixel counts on the opening preset sum independent negative and positive comparisons.");
    puts("#times\tms; end-to-end includes synchronous GPU readback and host copy, excludes paint and UI input");
    puts("#profile\tseparate rounds; host submit, wait and memcpy are disjoint, HIP dispatch and stream readback spans overlap host time");
    if (candidate==QFT_BASE_GGH_TORUS)
        puts("#ggh_profile\tCPU preparation covers validation, buffer checks and construction of kernel arguments; the optimized HIP dispatch span runs from the first line-prepass command start to the pixel kernel finish; loop sampling is included in the frame total");
    puts("#device_validity\tnegative, nonfinite or unavailable event spans are omitted per metric; paired stage differences require both spans; empty numeric cells mean no valid samples");
    puts("#paired\ttest minus adjacent baseline; plain CI is the pointwise binomial 95% interval for the median paired difference; no multiple-comparison adjustment");
    if (batch) fputs("slot\tcandidate\t",stdout);
    if (qft_base_has_linear_time(candidate)) fputs("view\tradius\tmodel_time\ttau_re\ttau_im",stdout);
    else fputs(sweep_time?"view\tradius\tturn\ttau_re\ttau_im":"view\tcontrol\ttarget\tencoder_tick\tparameter_u\tphysical",stdout);
    if (candidate) fputs("\tphase\tlinear_gain\tquadratic_gain\tdual_gain\thue\texposure",stdout);
    if (candidate==QFT_BASE_LINKED_TWIST) fputs("\tshear_reversal\tneutral_reversal_changed_pixels",stdout);
    if (qft_base_is_quantum_geometry(candidate)) fputs("\tphase_twist\ttwist_changed_pixels\tseed_bend\tbend_changed_pixels\tsqueeze\tsqueeze_changed_pixels\tpulse_strength\tpulse_changed_pixels",stdout);
    if (candidate>=QFT_BASE_PASCAL_CARRY) fputs("\tnative_rgb_signature",stdout);
    if (moving_candidate(candidate)) fputs("\tfirst_tick_changed_pixels",stdout);
    if (qft_base_is_orbit_field(candidate)) fputs("\torbit_changed_pixels",stdout);
    else if (qft_base_is_layered_field(candidate)) fputs("\tlayer_changed_pixels",stdout);
    if (runner) fputs("\tdriver_lag\tkick_separation\tkick_balance\tlag_endpoint_changed_pixels\tseparation_endpoint_changed_pixels\tbalance_endpoint_changed_pixels",stdout);
    if (candidate==QFT_BASE_N_BODY) fputs("\tbody_count",stdout);
    if (qft_base_is_seeded(candidate)) fputs("\tstarting_seed_hex\treseed_changed_pixels",stdout);
    printf("\tdepth\tplain_pairs\tmedian_ms\tp95_ms\tmisses\tbase_median_ms\tbase_p95_ms\tbase_misses\tpaired_median_ms\tpaired_ci95_lo_ms\tpaired_ci95_hi_ms\tprofile_pairs");
    const char *stage[METRICS]={"profile_frame","host_submit","host_wait","host_memcpy","hip_dispatch","hip_readback_span","host_prepare"};
    int metrics_end=candidate>=QFT_BASE_GGH_TORUS?METRICS:PREPARE;
    for (int i=0;i<metrics_end;++i) {
        printf("\t%s_median_ms\t%s_p95_ms\t%s_paired_median_ms",stage[i],stage[i],stage[i]);
        if (i==DISPATCH || i==READBACK)
            printf("\t%s_valid\t%s_base_valid\t%s_paired_valid",stage[i],stage[i],stage[i]);
    }
    if (candidate) fputs("\tmax_ms",stdout);
    putchar('\n');
    for (int i=0;i<n;++i) {
        if (batch) printf("%d\t%s\t",cases[i].batch_slot,qft_model_info(cases[i].settings.base_fractal)->operator_tag);
        report(&cases[i],sweep_time,candidate?cases[i].settings.base_fractal:0,runner);
    }
    render_gpu_close(gpu);
    free(pixels);
    return gate_misses?EXIT_FAILURE:EXIT_SUCCESS;
}
