#define WIN32_LEAN_AND_MEAN
#include "preview_trace.h"
#include "model_catalogue.h"
#include <errno.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>

enum { CAPACITY=1024, FLUSH_ROWS=128, FLUSH_MS=125 };
typedef struct {
    const char *event;
    LARGE_INTEGER stamp;
    PreviewAction action;
    QftPreviewMetrics metrics;
} Row;

struct PreviewTrace {
    FILE *file;
    HANDLE writer;
    SRWLOCK lock;
    CONDITION_VARIABLE work,room;
    Row buffers[2][CAPACITY];
    unsigned active,used;
    int closing;
    LARGE_INTEGER origin,frequency;
};

static void interval(FILE *f,LARGE_INTEGER start,LARGE_INTEGER end,double ms_per_tick) {
    fputc('\t',f);
    if (start.QuadPart && end.QuadPart)
        fprintf(f,"%.6f",(double)(end.QuadPart-start.QuadPart)*ms_per_tick);
}

static void number(FILE *f,int present,double value) {
    fputc('\t',f);
    if (present) fprintf(f,"%.17g",value);
}

static void gpu_duration(FILE *f,int measured,double ms) {
    /* A driver event can report an invalid interval even when the frame succeeded. */
    number(f,measured && ms>=0. && ms<=DBL_MAX,ms);
}

static const char *mode(int m) { return m==0?"dyadic":m==1?"linear":""; }

static void write_row(PreviewTrace *t,const Row *row) {
    FILE *f=t->file;
    const PreviewAction *a=&row->action;
    const QftVisualSettings *s=&a->settings;
    double scale=1000./(double)t->frequency.QuadPart;
    fprintf(f,"%s\t%llu\t%llu\t%s\t%s\t%s\t%s",row->event,(unsigned long long)a->action,
            (unsigned long long)a->request,a->source,a->gesture,mode(a->before_mode),mode(a->after_mode));
    number(f,a->has_units,a->before_unit); number(f,a->has_units,a->after_unit);
    number(f,a->has_physical,a->before_physical); number(f,a->has_physical,a->after_physical);
    fprintf(f,"\t%u\t%u\t%.17g\t%.17g\t%.17g\t%.17g\t%.17g\t%.17g\t",s->view,s->depth,s->phase,
            s->linear_gain,s->quadratic_gain,s->dual_gain,s->hue,s->exposure);
    if (a->warmup>=0) fprintf(f,"%d",a->warmup);
    interval(f,a->entered,a->started,scale);
    interval(f,a->started,a->initialized,scale);
    interval(f,a->initialized,a->finished,scale);
    gpu_duration(f,a->has_gpu_timing,a->gpu.submit_ms); gpu_duration(f,a->has_gpu_timing,a->gpu.wait_ms);
    gpu_duration(f,a->has_gpu_timing,a->gpu.host_copy_ms); gpu_duration(f,a->has_gpu_timing,a->gpu.dispatch_ms);
    gpu_duration(f,a->has_gpu_timing,a->gpu.readback_span_ms);
    interval(f,a->gdi,a->painted,scale); interval(f,a->entered,a->painted,scale);
    fprintf(f,"\t%llu\t%llu\t%llu\t%u\t%u",(unsigned long long)row->metrics.frames,
            (unsigned long long)row->metrics.deadline_misses,(unsigned long long)row->metrics.painted_frames,
            a->width,a->height);
    interval(f,a->entered,a->queued,scale); interval(f,a->queued,a->started,scale);
    interval(f,a->published,a->gdi,scale); interval(f,t->origin,row->stamp,scale);
    fprintf(f,"\t%.17g\t%.17g\t%.17g\t%.17g\t%.17g\t%.17g\t%d\t%llu\t%llu\t%llu\t%llu\t%llu",
            a->frequency_hz,a->radius,a->angle_rad,a->loop_turn,1.+s->time_re_offset,s->time_im_offset,a->running,
            (unsigned long long)row->metrics.clock_frames,(unsigned long long)row->metrics.clock_deadline_misses,
            (unsigned long long)row->metrics.clock_ticks,(unsigned long long)row->metrics.clock_frames_skipped,
            (unsigned long long)row->metrics.clock_painted_frames);
    const char *operator_name=qft_model_info(s->base_fractal)->operator_tag;
    fprintf(f,"\t%u\t%s\t%u\t%d\t%llu",s->base_fractal,operator_name,s->root_sheet_swap,
            a->fullscreen,(unsigned long long)a->viewport_generation);
    number(f,s->base_fractal==QFT_BASE_LINKED_TWIST,s->shear_reversal);
    fputc('\t',f);
    if (qft_base_is_seeded(s->base_fractal)) fprintf(f,"%016llx",(unsigned long long)s->seed);
    fputc('\n',f);
}

/* A full batch wakes the writer immediately. A partial batch is flushed after
   a short delay, including the final gesture before an idle period. */
static DWORD WINAPI drain(void *context) {
    PreviewTrace *t=context;
    AcquireSRWLockExclusive(&t->lock);
    for (;;) {
        while (!t->used && !t->closing) SleepConditionVariableSRW(&t->work,&t->lock,INFINITE,0);
        if (!t->used && t->closing) break;
        ULONGLONG deadline=GetTickCount64()+FLUSH_MS;
        while (!t->closing && t->used<FLUSH_ROWS) {
            ULONGLONG now=GetTickCount64();
            if (now>=deadline) break;
            SleepConditionVariableSRW(&t->work,&t->lock,(DWORD)(deadline-now),0);
        }
        Row *rows=t->buffers[t->active];
        unsigned count=t->used;
        t->active^=1;
        t->used=0;
        WakeAllConditionVariable(&t->room);
        ReleaseSRWLockExclusive(&t->lock);
        for (unsigned i=0;i<count;i++) write_row(t,&rows[i]);
        fflush(t->file);
        AcquireSRWLockExclusive(&t->lock);
    }
    ReleaseSRWLockExclusive(&t->lock);
    return 0;
}

PreviewTrace *preview_trace_open(void) {
    wchar_t preference[4];
    if (GetEnvironmentVariableW(L"QFT_PREVIEW_METRICS",preference,4)==1 && preference[0]==L'0') return NULL;
    PreviewTrace *t=calloc(1,sizeof *t);
    if (!t) return NULL;
    FILETIME born,end,kernel,user;
    if (!GetProcessTimes(GetCurrentProcess(),&born,&end,&kernel,&user) ||
        !QueryPerformanceFrequency(&t->frequency) || !QueryPerformanceCounter(&t->origin)) {
        free(t); return NULL;
    }
    unsigned long long birth=((unsigned long long)born.dwHighDateTime<<32)|born.dwLowDateTime;
    char path[128];
    unsigned long pid=(unsigned long)GetCurrentProcessId();
    snprintf(path,sizeof path,"build/preview-%lu-%llu.tsv",pid,birth);
    for (unsigned suffix=1; !(t->file=fopen(path,"wx")) && errno==EEXIST; ++suffix)
        snprintf(path,sizeof path,"build/preview-%lu-%llu-%u.tsv",pid,birth,suffix);
    if (!t->file) { free(t); return NULL; }
    fputs("event\taction\trequest\tsource\tgesture\tbefore_mode\tafter_mode\tbefore_unit\tafter_unit"
          "\tbefore_physical\tafter_physical\tview\tdepth\tphase\tlinear_gain\tquadratic_gain\tdual_gain"
          "\thue\texposure\twarmup\tqueue_ms\tinit_ms\tgpu_ms\tsubmit_ms\twait_ms\thost_copy_ms"
          "\tdispatch_ms\treadback_span_ms\tgdi_ms\tinput_to_paint_ms\tframes\tdeadline_misses\tpainted_frames"
          "\twidth\theight\thandler_ms\tworker_queue_ms\tready_to_paint_ms\tsession_ms"
          "\tfrequency_hz\tradius\tangle_rad\tloop_turn\ttau_re\ttau_im\ttransport_running"
          "\tclock_frames\tclock_deadline_misses\tclock_ticks\tclock_frames_skipped\tclock_painted_frames\tbase_fractal\tbase_operator\troot_sheet_swap"
          "\tfullscreen\tviewport_generation\tshear_reversal\tseed\n",t->file);
    fflush(t->file);
    InitializeSRWLock(&t->lock);
    InitializeConditionVariable(&t->work);
    InitializeConditionVariable(&t->room);
    t->writer=CreateThread(NULL,0,drain,t,0,NULL);
    if (!t->writer) { fclose(t->file);free(t);return NULL; }
    return t;
}

void preview_trace_record(PreviewTrace *t,const char *stage,const PreviewAction *action,
                          const QftPreviewMetrics *metrics) {
    if (!t) return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    AcquireSRWLockExclusive(&t->lock);
    /* A stalled disk applies backpressure only after a full 1,024-row buffer.
       Preserve every event while bounding memory even in very long sessions. */
    while (t->used==CAPACITY) SleepConditionVariableSRW(&t->room,&t->lock,INFINITE,0);
    Row *row=&t->buffers[t->active][t->used++];
    row->stamp=now; row->event=stage; row->action=*action; row->metrics=*metrics;
    if (t->used==1 || t->used==FLUSH_ROWS) WakeConditionVariable(&t->work);
    ReleaseSRWLockExclusive(&t->lock);
}

void preview_trace_close(PreviewTrace *t) {
    if (!t) return;
    AcquireSRWLockExclusive(&t->lock);
    t->closing=1;
    WakeConditionVariable(&t->work);
    ReleaseSRWLockExclusive(&t->lock);
    WaitForSingleObject(t->writer,INFINITE);
    CloseHandle(t->writer);
    fclose(t->file);
    free(t);
}
