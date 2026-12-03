#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "bench_profile.h"
#include "qft_batch.h"
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { SAMPLES = 9 };

typedef struct {
    size_t count;
    int depth;
    QftSeed *seeds;
    QftCriticalResponse *out, *reference;
} Workload;

/* All calls share the same kick. Only the initial seed varies across the grid. */
static const double phase = .31, linear = 1., quadratic = 1.;
static double timer_hz;

static void die(const char *message) {
    fprintf(stderr,"benchmark: %s\n",message);
    exit(EXIT_FAILURE);
}

static LONGLONG ticks(void) {
    LARGE_INTEGER t;
    if (!QueryPerformanceCounter(&t)) die("performance counter unavailable");
    return t.QuadPart;
}

static int close_enough(double a, double b) {
    return isfinite(a) && isfinite(b) && fabs(a-b) <= 1e-12*(1.+fabs(b));
}

static void check_output(const Workload *w) {
    for (size_t i=0; i<w->count; ++i) {
        QftCriticalResponse a=w->out[i], b=w->reference[i];
        if (!a.valid || !close_enough(a.drift,b.drift) || !close_enough(a.dual,b.dual)) {
            fprintf(stderr,"output mismatch at seed %zu, depth %d\n",i,w->depth);
            exit(EXIT_FAILURE);
        }
    }
}

static double time_passes(Workload *w, int batch, unsigned passes) {
    LONGLONG start=ticks();
    for (unsigned p=0; p<passes; ++p) {
        if (batch) {
            qft_critical_evaluate_batch(w->seeds,w->count,w->depth,phase,linear,quadratic,w->out);
        } else {
            for (size_t i=0; i<w->count; ++i) {
                QftSeed s=w->seeds[i];
                w->out[i]=qft_critical_evaluate(s.re,s.im,w->depth,phase,linear,quadratic);
            }
        }
    }
    double seconds=(ticks()-start)/timer_hz;
    if (seconds<0.) die("non-monotonic clock");
    check_output(w);
    return seconds;
}

static unsigned calibrate(Workload *w, int batch) {
    unsigned passes=1;
    while (time_passes(w,batch,passes)<.035) {
        if (passes>=1u<<24) die("could not calibrate timer");
        passes*=2;
    }
    return passes;
}

static int ascending(const void *pa,const void *pb) {
    double a=*(const double *)pa,b=*(const double *)pb;
    return (a>b)-(a<b);
}

static void benchmark(int nx,int ny,int depth) {
    Workload w={.count=(size_t)nx*ny,.depth=depth};
    w.seeds=malloc(w.count*sizeof(*w.seeds));
    w.out=malloc(w.count*sizeof(*w.out));
    w.reference=malloc(w.count*sizeof(*w.reference));
    if (!w.seeds || !w.out || !w.reference) die("out of memory");
    QftWork work={0};
    for (int y=0;y<ny;++y) for (int x=0;x<nx;++x) {
        size_t i=(size_t)y*nx+x;
        QftSeed s={6*((x+.5)/nx-.5),6*((y+.5)/ny-.5)};
        w.seeds[i]=s;
        w.reference[i]=qft_critical_profile(s.re,s.im,depth,phase,linear,quadratic,&work);
        if (!w.reference[i].valid) die("undefined seed in benchmark grid");
    }
    if (work.kicks!=w.count*(size_t)depth || work.chart_switches>work.kicks ||
        work.inverse_kicks>work.kicks) die("invalid transition counts");

    /* Warm both paths and choose independent repeat counts so even the fast
       shallow batches have many timer ticks. Each sample is time per seed. */
    unsigned passes[2];
    passes[0]=calibrate(&w,0);
    passes[1]=calibrate(&w,1);
    double ns[2][SAMPLES],speedup[SAMPLES];
    for (int sample=0;sample<SAMPLES;++sample) {
        for (int j=0;j<2;++j) {
            int path=(sample+j)%2;
            double elapsed=time_passes(&w,path,passes[path]);
            if (elapsed<=0.) die("sample below timer resolution");
            ns[path][sample]=elapsed*1e9/((double)passes[path]*w.count);
        }
        speedup[sample]=ns[0][sample]/ns[1][sample];
    }
    qsort(speedup,SAMPLES,sizeof(double),ascending);
    for (int path=0;path<2;++path) {
        qsort(ns[path],SAMPLES,sizeof(double),ascending);
        double med=ns[path][SAMPLES/2];
        printf("%dx%d\t%zu\t%d\t%s\t%d\t%u\t%.3f\t%.3f\t%.3f\t%.4f\t%.3f\t"
               "%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n",
               nx,ny,w.count,depth,path?"batch":"scalar",QFT_BATCH_TILE,passes[path],
               med,ns[path][0],ns[path][SAMPLES-1],1000./med,path?speedup[SAMPLES/2]:1.,
               work.kicks,work.inverse_kicks,work.chart_switches);
    }
    free(w.reference); free(w.out); free(w.seeds);
}

int main(void) {
    LARGE_INTEGER f;
    if (!QueryPerformanceFrequency(&f) || f.QuadPart<=0) die("no performance timer");
    timer_hz=(double)f.QuadPart;
    printf("# qft-grid-v1; GCC %s; pointer_bits=%zu; samples=%d; timer_hz=%lld\n",
           __VERSION__,sizeof(void*)*8,SAMPLES,(long long)f.QuadPart);
    puts("grid\tseeds\tdepth\tpath\ttile\tpasses_per_sample\tmedian_ns_seed\tmin_ns_seed\tmax_ns_seed\t"
         "million_seeds_s\tpaired_speedup\tkicks_per_grid\tinverse_kicks_per_grid\tchart_switches_per_grid");
    const int depths[]={0,3,QFT_CRITICAL_MAX_DEPTH};
    for (size_t d=0;d<sizeof(depths)/sizeof(depths[0]);++d) {
        benchmark(32,16,depths[d]);
        benchmark(512,512,depths[d]);
    }
    return 0;
}
