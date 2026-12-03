#ifndef QFT_PREVIEW_TRACE_H
#define QFT_PREVIEW_TRACE_H

#include "live_preview.h"

typedef struct PreviewTrace PreviewTrace;
typedef struct {
    uint64_t action,request;
    uint64_t viewport_generation;
    unsigned width,height;
    int fullscreen;
    char source[20],gesture[20];
    int before_mode,after_mode,has_units,has_physical,warmup,has_gpu_timing;
    double before_unit,after_unit,before_physical,after_physical;
    double frequency_hz,radius,angle_rad,loop_turn;
    int running,clock_tick,trace_tick;
    QftVisualSettings settings;
    QftGpuTiming gpu;
    LARGE_INTEGER entered,queued,started,initialized,finished,published,gdi,painted;
} PreviewAction;

PreviewTrace *preview_trace_open(void);
/* Stage is a static literal. Action and counters are copied before returning. */
void preview_trace_record(PreviewTrace *trace,const char *stage,const PreviewAction *action,
                          const QftPreviewMetrics *metrics);
void preview_trace_close(PreviewTrace *trace);

#endif
