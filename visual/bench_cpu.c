#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include "bench_cpu.h"
#include "qft_palette.h"
#include "../logic/qft_batch.h"

enum { SEED_BLOCK=256 };

typedef struct {
    RenderCpu *cpu;
    PTP_WORK work;
    size_t begin, end;
} CpuWork;

struct RenderCpu {
    PTP_POOL pool;
    CpuWork *items;
    unsigned workers, width, height, first_row, depth;
    double phase;
    uint32_t *pixels;
};

static void render_stripe(const RenderCpu *cpu, size_t begin, size_t end) {
    QftSeed seeds[SEED_BLOCK];
    QftCriticalResponse results[SEED_BLOCK];
    while (begin<end) {
        unsigned x=(unsigned)(begin%cpu->width);
        unsigned y=cpu->first_row+(unsigned)(begin/cpu->width);
        size_t count=end-begin;
        if (count>cpu->width-x) count=cpu->width-x;
        if (count>SEED_BLOCK) count=SEED_BLOCK;
        double im=6*((y+.5)/cpu->height-.5);
        for (size_t i=0; i<count; ++i)
            seeds[i]=(QftSeed){6*((x+i+.5)/cpu->width-.5), im};
        qft_critical_evaluate_batch(seeds,count,(int)cpu->depth,cpu->phase,1,1,results);
        uint32_t *p=cpu->pixels+2*begin;
        for (size_t i=0; i<count; ++i,p+=2) {
            if (results[i].valid)
                qft_palette(results[i].drift,results[i].dual,1,0,1,p,p+1);
            else
                p[0]=p[1]=UINT32_MAX;
        }
        begin+=count;
    }
}

/* Each work item has a stable address, and start/end are updated only after
   all work items from the preceding draw have completed. */
static void CALLBACK draw_work(PTP_CALLBACK_INSTANCE instance, void *context, PTP_WORK work) {
    (void)instance;
    (void)work;
    CpuWork *item=context;
    render_stripe(item->cpu,item->begin,item->end);
}

void render_cpu_close(RenderCpu *cpu) {
    if (!cpu) return;
    for (unsigned i=0; i<cpu->workers; ++i)
        if (cpu->items[i].work) CloseThreadpoolWork(cpu->items[i].work);
    if (cpu->pool) CloseThreadpool(cpu->pool);
    free(cpu->items);
    free(cpu);
}

RenderCpu *render_cpu_open(unsigned workers) {
    if (!workers) return NULL;
    RenderCpu *cpu=calloc(1,sizeof *cpu);
    if (!cpu) return NULL;
    CpuWork *items=calloc(workers,sizeof *items);
    if (!items) { free(cpu); return NULL; }
    cpu->items=items;
    cpu->workers=workers;
    cpu->pool=CreateThreadpool(NULL);
    if (!cpu->pool) { render_cpu_close(cpu); return NULL; }
    SetThreadpoolThreadMaximum(cpu->pool,workers);
    if (!SetThreadpoolThreadMinimum(cpu->pool,workers)) { render_cpu_close(cpu); return NULL; }

    TP_CALLBACK_ENVIRON env;
    InitializeThreadpoolEnvironment(&env);
    SetThreadpoolCallbackPool(&env,cpu->pool);
    unsigned n=0;
    for (; n<workers; ++n) {
        items[n].cpu=cpu;
        items[n].work=CreateThreadpoolWork(draw_work,&items[n],&env);
        if (!items[n].work) break;
    }
    DestroyThreadpoolEnvironment(&env);
    if (n!=workers) { render_cpu_close(cpu); return NULL; }
    return cpu;
}

int render_cpu_draw(RenderCpu *cpu, unsigned width, unsigned height, unsigned first_row,
                    unsigned row_count, unsigned depth, double phase, uint32_t *output) {
    if (!cpu || !width || !height || first_row>height || row_count>height-first_row ||
        depth>QFT_CRITICAL_MAX_DEPTH || !isfinite(phase)) return 0;
    if (!row_count) return 1;
    if (!output || row_count>SIZE_MAX/sizeof(uint32_t)/2/width) return 0;
    size_t count=(size_t)width*row_count;
    size_t jobs=1+(count-1)/SEED_BLOCK;
    if (jobs>cpu->workers) jobs=cpu->workers;
    cpu->width=width; cpu->height=height; cpu->first_row=first_row;
    cpu->depth=depth; cpu->phase=phase; cpu->pixels=output;

    CpuWork *items=cpu->items;
    size_t base=count/jobs,remainder=count%jobs,offset=0;
    for (size_t i=0; i<jobs; ++i) {
        items[i].begin=offset;
        offset+=base+(i<remainder);
        items[i].end=offset;
        SubmitThreadpoolWork(items[i].work);
    }
    for (size_t i=0; i<jobs; ++i) WaitForThreadpoolWorkCallbacks(items[i].work,FALSE);
    return 1;
}
