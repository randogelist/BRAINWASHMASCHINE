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
_Static_assert(QFT_REVIEW_MAX_ITEMS*2*3*VIEWS<=MAX_CASES,"five-candidate case storage");
enum { TOTAL, SUBMIT, WAIT, HOST_COPY, DISPATCH, READBACK, PREPARE, METRICS };
typedef struct { double ms[METRICS]; } Frame;
typedef struct {
    int knob,tick,batch_slot;
    double target,unit,physical;
    double loop_radius,loop_turn;
    size_t neutral_reversal_changed;
    uint64_t rgb_signature;
    size_t moving_changed,reseed_changed;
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
    for (unsigned id=QFT_BASE_CRITICAL_DUAL;id<=QFT_BASE_SYLVESTER_GATE;++id) {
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
           (model>=QFT_BASE_CIRCLE_PACKING && model<=QFT_BASE_SYLVESTER_GATE);
}

static int make_candidate_cases(Case *out,QftVisualSettings defaults,unsigned model,int batch_slot) {
    const unsigned depths[]={model>=QFT_BASE_PASCAL_CARRY?8:3,16};
    const double reversal[]={0.,.5,0x1.fffffffffffffp-1};
    int n=0;
    for (unsigned view=0;view<VIEWS;view++) for (unsigned d=0;d<2;d++) for (int preset=0;preset<3;preset++) {
        Case *c=&out[n++];
        c->batch_slot=batch_slot;
        c->settings=defaults;
        c->settings.base_fractal=model;
        c->settings.depth=depths[d];c->settings.view=view;
        if (qft_base_is_seeded(model)) {
            const uint64_t seeds[]={0,UINT64_MAX,UINT64_C(0x87ce35a91dd46f20)};
            c->settings.seed=seeds[preset];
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
                c->loop_turn=turns[preset];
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

static void check_candidate_frames(RenderGpu *gpu,int n,size_t capacity,PrimaryDisplay display) {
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
                s.depth=grid%2?0:1;s.phase=0.;s.time_re_offset=-1.;
                if (qqrh_candidate(s.base_fractal) || s.base_fractal>=QFT_BASE_CIRCLE_PACKING) s.time_im_offset=0.;
                s.linear_gain=0.;s.quadratic_gain=1.;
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
        if (qft_base_is_seeded(s->base_fractal) && tick>=9) {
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

static void report(const Case *c,int loop,int candidate) {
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
    if (candidate>=QFT_BASE_PASCAL_CARRY) printf("\t%016llx",(unsigned long long)c->rgb_signature);
    if (moving_candidate(candidate)) printf("\t%zu",c->moving_changed);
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
    if (argc==2 && !strcmp(argv[1],"--batch")) batch=&qft_review_seeded;
    if (argc==2 && !strcmp(argv[1],"--batch-04")) batch=&qft_review_dynamics;
    if (argc==2 && !strcmp(argv[1],"--batch-03")) batch=&qft_review_admission;
    if (argc==2 && !strcmp(argv[1],"--batch-02")) batch=&qft_review_structures;
    if (argc==2 && !strcmp(argv[1],"--batch-01")) batch=&qft_review_wedges;
    unsigned candidate=batch?batch->ids[0]:0;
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
        fputs("Usage: qft_control_bench [--loop | --halley | --sextic | --forced | --candidates | --candidate | --batch | --batch-04 | --batch-03 | --batch-02 | --batch-01 | --ggh | --talbot | --logistic | --pascal | --linked-twist | --mcmullen | --cayley | --fullscreen | --fullscreen-wide]\n",stderr);return 2;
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
                n+=make_candidate_cases(cases+n,base,batch->ids[i],i+1);
        } else n=candidate?make_candidate_cases(cases,base,candidate,0):make_fullscreen_cases(base);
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
    if (candidate) check_candidate_frames(gpu,n,pixel_count,display);
    /* Exercise every setting before collecting samples, including event creation. */
    for (int i=0;i<n;++i) {
        if (comparison_model || fullscreen || candidate) (void)measure(gpu,&cases[i].baseline,i%2,candidate,NULL,0);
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
                c->base[slot]=measure(gpu,&c->baseline,profile,candidate,clock,r);
            } else {
                c->base[slot]=measure(gpu,&c->baseline,profile,candidate,clock,r);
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
            int misses[QFT_REVIEW_MAX_ITEMS]={0},frames[QFT_REVIEW_MAX_ITEMS]={0};
            double peak[QFT_REVIEW_MAX_ITEMS]={0};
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
                puts("#baseline\tfull-grid GPU evaluation at the identical slot, view, controls and clock tick");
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
    if(candidate==QFT_BASE_TALBOT)
        puts("#time_samples\tthree starting imaginary offsets: 0, 0.125 and 0.173; each case advances one 400 Hz tick per paired round on the GUI's radius 0.5, 0.0625 Hz loop. Remaining controls stay neutral. Clock sampling and temporal coefficient preparation are inside the frame interval.");
    else if(candidate>=QFT_BASE_GGH_TORUS)
        puts("#time_samples\t0, 1/8 and 3/8 starting turns on a radius-0.5 loop at 0.0625 Hz; the third preset also varies three field controls. Each paired round advances one 400 Hz tick. Clock sampling and operator preparation are inside the frame interval.");
    else if(candidate) puts("#time_samples\tneutral time and controls, rightmost radius-0.5 sample, upper radius-0.5 sample with mixed controls");
    else if(fullscreen) puts("#time_samples\tstatic unit duration and the rightmost sample of a radius-0.5 circle");
    else if(sweep_time) puts("#time_samples\tstatic unit duration and radius 0.5 at quarter turns; timings measure one frozen sample. Frequency controls traversal, in cycles per second.");
    puts("#samples\t48 plain and 24 instrumented paired rounds per case, interleaved 2:1, balanced AB/BA");
    if (qft_base_is_seeded(candidate))
        puts("#seeds\tThree starting seeds, eight deterministic seed groups per preset. Every ninth round selects the next SplitMix64 seed. Each reference pair shares seed and clock. Flipping only the high seed bit changes the image; restoring it must reproduce every pixel.");
    puts("#times\tms; end-to-end includes synchronous GPU readback and host copy, excludes paint and UI input");
    puts("#profile\tseparate rounds; host submit, wait and memcpy are disjoint, HIP dispatch and stream readback spans overlap host time");
    if (candidate==QFT_BASE_GGH_TORUS)
        puts("#ggh_profile\tCPU preparation covers validation, buffer checks and construction of kernel arguments; the optimized HIP dispatch span runs from the first line-prepass command start to the pixel kernel finish; loop sampling is included in the frame total");
    puts("#device_validity\tnegative, nonfinite or unavailable event spans are omitted per metric; paired stage differences require both spans; empty numeric cells mean no valid samples");
    puts("#paired\ttest minus adjacent baseline; plain CI is the pointwise binomial 95% interval for the median paired difference; no multiple-comparison adjustment");
    if (batch) fputs("slot\tcandidate\t",stdout);
    fputs(sweep_time?"view\tradius\tturn\ttau_re\ttau_im":"view\tcontrol\ttarget\tencoder_tick\tparameter_u\tphysical",stdout);
    if (candidate) fputs("\tphase\tlinear_gain\tquadratic_gain\tdual_gain\thue\texposure",stdout);
    if (candidate==QFT_BASE_LINKED_TWIST) fputs("\tshear_reversal\tneutral_reversal_changed_pixels",stdout);
    if (candidate>=QFT_BASE_PASCAL_CARRY) fputs("\tnative_rgb_signature",stdout);
    if (moving_candidate(candidate)) fputs("\tfirst_tick_changed_pixels",stdout);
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
        report(&cases[i],sweep_time,candidate?cases[i].settings.base_fractal:0);
    }
    render_gpu_close(gpu);
    free(pixels);
    return gate_misses?EXIT_FAILURE:EXIT_SUCCESS;
}
