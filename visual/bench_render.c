#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "bench_cpu.h"
#include "bench_hip.h"
#include "../logic/qft_batch.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { PROBE_SIDE=32, PROBES=PROBE_SIDE*PROBE_SIDE, FRAMES=4, ROUNDS=9, MODES=3 };
enum { CPU_ONLY, GPU_SERIAL, GPU_OVERLAP };
enum { TARGET_FPS=400 };
static const double frame_budget_ms=1000.0/TARGET_FPS;
typedef struct {
    unsigned on_time, frames;
    double worst_ms;
} FrameBudget;
typedef struct {
    double total,logic,submit,finish,dispatch;
} Timing;
typedef struct {
    unsigned width,height,depth;
    size_t words;
    uint32_t *reference,*out;
    double phase[FRAMES+1];
} Scene;

static double ms_per_tick;
static QftSeed seeds[PROBES];
static QftCriticalResponse probes[PROBES];
static const char *names[MODES]={"cpu","gpu_serial","gpu_overlap"};
static void fail(const char *s) {
    fprintf(stderr,"render-bench: %s\n",s); exit(EXIT_FAILURE);
}
static LONGLONG ticks(void) {
    LARGE_INTEGER t;
    if(!QueryPerformanceCounter(&t)) fail("timer unavailable");
    return t.QuadPart;
}

/* A reproducible host-side control law for the benchmark. The current frame's
   operator is immutable after submission, so probe work can run concurrently. */
static double next_phase(double phase,unsigned depth) {
    qft_critical_evaluate_batch(seeds,PROBES,(int)depth,phase,1.,1.,probes);
    double sum=0.;
    for(unsigned i=0;i<PROBES;++i) {
        if(!probes[i].valid) fail("undefined control probe");
        sum+=probes[i].dual/(1.+fabs(probes[i].dual));
    }
    return phase+.03+.02*sum/PROBES;
}

static void cpu_frame(RenderCpu *cpu,const Scene *s,double phase,uint32_t *dest) {
    if(!render_cpu_draw(cpu,s->width,s->height,0,s->height,s->depth,phase,dest))
        fail("CPU render failed");
}

static Timing frame(int mode, RenderCpu *cpu,RenderGpu *gpu,const Scene *s,double *phase) {
    Timing t={0};
    double current=*phase;
    LONGLONG start=ticks(), logic_start, finish_start;
    if(mode==CPU_ONLY) {
        cpu_frame(cpu,s,current,s->out);
        logic_start=ticks();
        *phase=next_phase(current,s->depth);
        t.logic=(ticks()-logic_start)*ms_per_tick;
    } else {
        if(!render_gpu_submit(gpu,s->width,s->height,0,s->height,s->depth,cos(current),sin(current)))
            fail("GPU submit failed");
        LONGLONG submitted=ticks();
        t.submit=(submitted-start)*ms_per_tick;
        if(mode==GPU_OVERLAP) {
            *phase=next_phase(current,s->depth);
            t.logic=(ticks()-submitted)*ms_per_tick;
        }
        finish_start=ticks();
        if(!render_gpu_read(gpu,s->out)) fail("GPU completion or readback failed");
        LONGLONG ready=ticks();
        t.finish=(ready-finish_start)*ms_per_tick;
        if(mode==GPU_SERIAL) {
            *phase=next_phase(current,s->depth);
            t.logic=(ticks()-ready)*ms_per_tick;
        }
    }
    t.total=(ticks()-start)*ms_per_tick;
    t.dispatch=mode==CPU_ONLY?-1.:render_gpu_dispatch_ms(gpu);
    return t;
}

static unsigned compare(const uint32_t *ref,const uint32_t *out,size_t count) {
    unsigned worst=0;
    for(size_t i=0;i<count;++i) {
        if(ref[i]==0xffffffffu || out[i]>>24) fail("undefined or malformed RGB value");
        if(ref[i]==out[i]) continue;
        for(unsigned shift=0;shift<=16;shift+=8) {
            int diff=(int)((ref[i]>>shift)&255)-(int)((out[i]>>shift)&255);
            unsigned error=(unsigned)abs(diff);
            if(error>worst) worst=error;
        }
        if(worst>1) {
            fprintf(stderr,"RGB mismatch at colour %zu: CPU %06x, rendered %06x\n",
                    i,(unsigned)ref[i],(unsigned)out[i]);
            fail("colour channel error exceeds 1/255");
        }
    }
    return worst;
}

static int order(const void *x,const void *y) {
    double a=*(const double*)x,b=*(const double*)y;
    return (a>b)-(a<b);
}
static double median(double *v,unsigned n) {
    qsort(v,n,sizeof *v,order);
    return n%2?v[n/2]:(v[n/2-1]+v[n/2])*.5;
}
static double report(const Scene *s,int mode,const Timing samples[ROUNDS],
                     unsigned worst,double cpu_median,const FrameBudget *budget) {
    double total[ROUNDS],logic[ROUNDS],submit[ROUNDS],finish[ROUNDS],dispatch[ROUNDS];
    unsigned timed=0;
    for(unsigned i=0;i<ROUNDS;++i) {
        total[i]=samples[i].total; logic[i]=samples[i].logic;
        submit[i]=samples[i].submit; finish[i]=samples[i].finish;
        if(samples[i].dispatch>=0.) dispatch[timed++]=samples[i].dispatch;
    }
    double frame_median=median(total,ROUNDS);
    printf("%ux%u\t%u\t%s\t%.4f\t%.4f\t%.4f\t%.2f\t%.3f\t%.4f\t%.4f\t%.4f\t",
           s->width,s->height,s->depth,names[mode],frame_median,total[0],total[ROUNDS-1],
           1000./frame_median,mode==CPU_ONLY?1.:cpu_median/frame_median,
           median(logic,ROUNDS),median(submit,ROUNDS),median(finish,ROUNDS));
    if(timed) printf("%.4f",median(dispatch,timed)); else fputs("NA",stdout);
    printf("\t%u\t%u\t%u\t%u\t%.2f\t%.6f\n",timed,worst,budget->on_time,budget->frames,
           100.0*budget->on_time/budget->frames,budget->worst_ms);
    return frame_median;
}

static void benchmark(RenderCpu *cpu,RenderGpu *gpu,unsigned w,unsigned h,unsigned depth) {
    Scene s={.width=w,.height=h,.depth=depth,.words=(size_t)w*h*2};
    s.reference=malloc(FRAMES*s.words*sizeof(*s.reference));
    s.out=malloc(s.words*sizeof(*s.out));
    if(!s.reference||!s.out||!render_gpu_resize(gpu,w,h)) fail("could not prepare target");
    s.phase[0]=.31;
    for(int f=0;f<FRAMES;++f) {
        cpu_frame(cpu,&s,s.phase[f],s.reference+(size_t)f*s.words);
        s.phase[f+1]=next_phase(s.phase[f],s.depth);
    }
    Timing samples[MODES][ROUNDS]={0};
    unsigned worst[MODES]={0};
    FrameBudget budget[MODES]={0};
    for(int r=-1;r<ROUNDS;++r) {
        for(int p=0;p<MODES;++p) {
            int mode=(p+r+1)%MODES;
            double phase=s.phase[0];
            Timing sum={0};
            int dispatch_available=1;
            for(int f=0;f<FRAMES;++f) {
                Timing t=frame(mode,cpu,gpu,&s,&phase);
                if(r>=0) {
                    ++budget[mode].frames;
                    budget[mode].on_time+=(t.total<=frame_budget_ms);
                    if(t.total>budget[mode].worst_ms) budget[mode].worst_ms=t.total;
                }
                if(phase!=s.phase[f+1]) fail("control paths diverged");
                unsigned delta=compare(s.reference+(size_t)f*s.words,s.out,s.words);
                if(delta>worst[mode]) worst[mode]=delta;
                sum.total+=t.total;sum.logic+=t.logic;
                sum.submit+=t.submit;sum.finish+=t.finish;
                if(t.dispatch<0.) dispatch_available=0;
                sum.dispatch+=t.dispatch;
            }
            if(r>=0) {
                samples[mode][r]=(Timing){sum.total/FRAMES,sum.logic/FRAMES,sum.submit/FRAMES,
                    sum.finish/FRAMES,dispatch_available?sum.dispatch/FRAMES:-1.};
            }
        }
    }
    double base=0.;
    for(int mode=0;mode<MODES;++mode) {
        double med=report(&s,mode,samples[mode],worst[mode],base,&budget[mode]);
        if(mode==CPU_ONLY) base=med;
    }
    free(s.reference);free(s.out);
}

int main(int argc,char **argv) {
    unsigned workers=GetActiveProcessorCount(ALL_PROCESSOR_GROUPS);
    if(workers>16) workers=16;
    if(argc>2) {
        fputs("Usage: qft_render_bench [CPU_WORKERS]\n",stderr);return 2;
    }
    if(argc==2) {
        char *end;
        long n=strtol(argv[1],&end,10);
        if(!*argv[1]||*end||n<1||n>64) {fputs("CPU workers must be 1..64\n",stderr);return 2;}
        workers=(unsigned)n;
    }
    LARGE_INTEGER freq;
    if(!QueryPerformanceFrequency(&freq)||freq.QuadPart<=0) fail("no performance timer");
    ms_per_tick=1000./(double)freq.QuadPart;
    for(unsigned y=0;y<PROBE_SIDE;++y) for(unsigned x=0;x<PROBE_SIDE;++x)
        seeds[y*PROBE_SIDE+x]=(QftSeed){6*((x+.5)/PROBE_SIDE-.5),6*((y+.5)/PROBE_SIDE-.5)};
    RenderCpu *cpu=render_cpu_open(workers);
    RenderGpu *gpu=render_gpu_open();
    if(!cpu||!gpu) fail("could not initialize requested renderer");
    printf("# qft-hip-v2; adapter=%s; gcc=%s; cpu_workers=%u; probes=%d; "
           "rounds=%d; frames_per_round=%d; target_fps=%d; frame_budget_ms=%.2f; "
           "compile_ms=%.3f; module_load_ms=%.3f\n",
           render_gpu_name(gpu),__VERSION__,workers,PROBES,
           ROUNDS,FRAMES,TARGET_FPS,frame_budget_ms,render_gpu_compile_ms(gpu),render_gpu_module_load_ms(gpu));
    puts("seed_grid\tdepth\tmode\tmedian_ms_frame\tmin_ms_frame\tmax_ms_frame\tequivalent_fps\t"
         "speedup_vs_cpu\tcpu_logic_ms\tsubmit_ms\tfinish_read_ms\tdispatch_ms\tdispatch_rounds\tmax_channel_error\t"
         "on_time_frames\tmeasured_frames\ton_time_pct\tworst_frame_ms");
    benchmark(cpu,gpu,129,97,3);
    benchmark(cpu,gpu,512,512,3);
    benchmark(cpu,gpu,512,512,16);
    render_gpu_close(gpu); render_cpu_close(cpu);
    return 0;
}
