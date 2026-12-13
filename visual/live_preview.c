#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include "live_preview.h"
#include "preview_trace.h"
#include "model_catalogue.h"
#include "candidate_marks.h"
#include "../logic/qft_time_loop.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

enum { PREVIEW_READY = WM_APP + 31, PREVIEW_RESIZE = WM_APP + 32 };
static const wchar_t preview_class[] = L"QftLivePreview";
static const COLORREF background = RGB(27,30,35);
unsigned qft_preview_base_ids[] = {QFT_BASE_QQRH_WEDGE};
const unsigned qft_preview_base_count = sizeof qft_preview_base_ids / sizeof qft_preview_base_ids[0];

typedef struct {
    uint32_t *pixels;
    size_t count;
} PixelBuffer;

typedef struct {
    HWND window;
    HANDLE worker,wake,timer;
    SRWLOCK lock;
    int stopping, notice_pending, has_settings;
    PreviewAction pending,display;
    PreviewAction last_paint;
    CandidateMarks *marks;
    ReviewSession *review;
    uint64_t next_action,next_request,started_request,last_painted_id;
    LARGE_INTEGER frequency;
    QftTimeLoop loop;
    int trace_all_ticks;
    int64_t cadence_epoch,last_slot,last_trace_tick,last_label_tick;
    unsigned width,height;
    uint64_t viewport_generation;
    int fullscreen,resize_notice;
    PixelBuffer front;
    const wchar_t *error;
    QftPreviewMetrics metrics;
    PreviewTrace *trace;
} Preview;

static double elapsed_ms(const Preview *p, LARGE_INTEGER from, LARGE_INTEGER to) {
    return 1000. * (double)(to.QuadPart-from.QuadPart) / (double)p->frequency.QuadPart;
}

static void record(Preview *p,const char *event,const PreviewAction *action) {
    if (!action->clock_tick || action->trace_tick)
        preview_trace_record(p->trace,event,action,&p->metrics);
}

static void retire_front(Preview *p) {
    if (p->display.request && p->last_painted_id!=p->display.request)
        record(p,"unpainted",&p->display);
}

static void accept_action(Preview *p,PreviewAction *action,int redraw,LARGE_INTEGER sample_time);

/* A control request always wins over a tick. The slot is derived from the
   QPC epoch; missing a deadline skips the old sample instead of replaying it. */
static void wait_for_request(Preview *p) {
    while (!p->stopping && p->started_request==p->pending.request) {
        int animated=p->has_settings && !p->error && qft_time_loop_running(&p->loop);
        DWORD wait_ms=INFINITE,handles=1;
        HANDLE events[]={p->wake,p->timer};
        if (animated) {
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            int64_t hz=p->frequency.QuadPart,elapsed=now.QuadPart-p->cadence_epoch;
            int64_t seconds=elapsed/hz,remainder=elapsed%hz;
            int64_t slot=seconds*400+remainder*400/hz;
            if (slot>p->last_slot) {
                p->metrics.clock_frames_skipped+=(uint64_t)(slot-p->last_slot-1);
                p->last_slot=slot;
                ++p->metrics.clock_ticks;
                PreviewAction tick={.source="clock",.gesture="tick",.before_mode=-1,.after_mode=-1,
                                    .clock_tick=1,.entered=now,.settings=p->pending.settings};
                tick.trace_tick=p->trace_all_ticks || !p->last_trace_tick ||
                                now.QuadPart-p->last_trace_tick>=hz;
                if (tick.trace_tick) p->last_trace_tick=now.QuadPart;
                accept_action(p,&tick,1,now);
                break;
            }
            int64_t next=((slot%400+1)*hz+399)/400;
            int64_t left=next-remainder;
            LARGE_INTEGER due;
            due.QuadPart=-((left*10000000+hz-1)/hz);
            if (SetWaitableTimer(p->timer,&due,0,NULL,NULL,FALSE)) handles=2;
            else wait_ms=(DWORD)((left*1000+hz-1)/hz);
        }
        ReleaseSRWLockExclusive(&p->lock);
        WaitForMultipleObjects(handles,events,FALSE,wait_ms);
        AcquireSRWLockExclusive(&p->lock);
    }
}

/* The back buffer belongs exclusively to the worker. The UI can keep using
   the last completed front buffer while either CPU or GPU allocations change. */
static int prepare_pixels(PixelBuffer *buffer,unsigned width,unsigned height) {
    uint64_t count=(uint64_t)width*height;
    if (!count || count>UINT_MAX/2u || count>SIZE_MAX/sizeof *buffer->pixels) return 0;
    if (count==buffer->count) return 1;
    free(buffer->pixels);
    buffer->pixels=malloc((size_t)count*sizeof *buffer->pixels);
    buffer->count=buffer->pixels?(size_t)count:0;
    return buffer->pixels!=NULL;
}

static DWORD WINAPI run_preview(void *context) {
    Preview *p=context;
    RenderGpu *gpu=NULL;
    PixelBuffer back={0};
    AcquireSRWLockExclusive(&p->lock);
    while (!p->stopping) {
        wait_for_request(p);
        if (p->stopping) break;
        PreviewAction action=p->pending;
        p->started_request=action.request;
        action.warmup=gpu==NULL;
        QueryPerformanceCounter(&action.started);
        record(p,"render_start",&action);
        ReleaseSRWLockExclusive(&p->lock);

        const wchar_t *error=NULL;
        if (!prepare_pixels(&back,action.width,action.height))
            error=L"Preview memory unavailable at this size. Leave fullscreen or free memory, then click to retry.";
        if (!error && !gpu) {
            gpu=render_gpu_open();
            if (!gpu) error=L"GPU preview unavailable. Check the AMD HIP driver and the kernel source in visual, then click to retry.";
        }
        if (!error && !render_gpu_resize(gpu,action.width,action.height))
            error=L"GPU memory unavailable at this size. Leave fullscreen or free GPU memory, then click to retry.";
        QueryPerformanceCounter(&action.initialized);
        if (!error) {
            if (!render_gpu_live_timed(gpu,action.width,action.height,&action.settings,back.pixels,
                                       p->trace && (!action.clock_tick || action.trace_tick) ? &action.gpu : NULL))
                error=L"GPU rendering failed. Check the AMD device, then click to retry.";
            QueryPerformanceCounter(&action.finished);
            action.has_gpu_timing=p->trace && (!action.clock_tick || action.trace_tick) && !error;
        }
        if (error) {
            render_gpu_close(gpu);
            gpu=NULL;
        }

        AcquireSRWLockExclusive(&p->lock);
        if (p->stopping) {
            record(p,"cancelled",&action);
            break;
        }
        /* Within the same viewport, show the newest completed sample while its
           successor renders. Fast pointer input must not starve presentation. */
        int present=action.viewport_generation==p->viewport_generation &&
                    (!error || action.request==p->pending.request);
        if (present) p->error=error;
        if (!error) {
            if (present) {
                retire_front(p);
                PixelBuffer previous=p->front;
                p->front=back;
                back=previous;
                QueryPerformanceCounter(&action.published);
                p->display=action;
            }
            p->metrics.last_gpu_ms=elapsed_ms(p,action.initialized,action.finished);
            ++p->metrics.frames;
            if (p->metrics.last_gpu_ms>2.5) ++p->metrics.deadline_misses;
            if (action.clock_tick) {
                ++p->metrics.clock_frames;
                if (p->metrics.last_gpu_ms>2.5) ++p->metrics.clock_deadline_misses;
            }
            record(p,"gpu",&action);
            if (!present) record(p,"unpainted",&action);
        } else {
            record(p,"error",&action);
        }
        /* At most one notification is outstanding while the UI processes input. */
        if (present && !p->notice_pending)
            p->notice_pending=PostMessageW(p->window,PREVIEW_READY,0,0)!=FALSE;
        if (present && !error && back.count>p->front.count) {
            ReleaseSRWLockExclusive(&p->lock);
            free(back.pixels);
            back=(PixelBuffer){0};
            AcquireSRWLockExclusive(&p->lock);
        }
    }
    ReleaseSRWLockExclusive(&p->lock);
    render_gpu_close(gpu);
    free(back.pixels);
    return 0;
}

static void accept_action(Preview *p,PreviewAction *action,int redraw,LARGE_INTEGER sample_time) {
    action->warmup=-1;
    action->action=++p->next_action;
    action->width=p->width;action->height=p->height;
    action->fullscreen=p->fullscreen;action->viewport_generation=p->viewport_generation;
    QueryPerformanceCounter(&action->queued);
    QftTimePoint point=qft_time_loop_sample(&p->loop,sample_time.QuadPart);
    action->frequency_hz=p->loop.frequency_hz;action->radius=p->loop.radius;
    action->angle_rad=p->loop.angle_rad;action->loop_turn=point.turn;
    action->running=qft_time_loop_running(&p->loop);
    action->settings.time_re_offset=point.re_offset;
    action->settings.time_im_offset=point.im_offset;
    action->settings.root_sheet_swap=point.root_sheet_swap;
    action->settings.simulation_time=p->loop.linear?point.turn:0.;
    if (!action->entered.QuadPart || action->entered.QuadPart>action->queued.QuadPart)
        action->entered=action->queued;
    if (redraw) action->request=++p->next_request;
    record(p,"input",action);
    if (!action->request) return;
    if (p->pending.request!=p->started_request) record(p,"coalesced",&p->pending);
    p->pending=*action;
    if (p->worker) {
        if (!action->clock_tick) SetEvent(p->wake);
    }
    else {
        p->started_request=action->request;
        record(p,"error",action);
    }
}

static int same_controls(const QftVisualSettings *a, const QftVisualSettings *b) {
    return a->depth==b->depth && a->body_count==b->body_count && a->phase==b->phase && a->linear_gain==b->linear_gain &&
           a->quadratic_gain==b->quadratic_gain && a->dual_gain==b->dual_gain &&
           a->hue==b->hue && a->exposure==b->exposure && a->shear_reversal==b->shear_reversal &&
           a->phase_twist==b->phase_twist && a->seed_bend==b->seed_bend && a->squeeze==b->squeeze &&
           a->pulse_strength==b->pulse_strength && a->driver_lag==b->driver_lag &&
           a->kick_separation==b->kick_separation && a->kick_balance==b->kick_balance;
}

static ReviewState review_state(Preview *p) {
    LARGE_INTEGER now;
    AcquireSRWLockShared(&p->lock);
    QueryPerformanceCounter(&now);
    QftTimePoint point=qft_time_loop_sample(&p->loop,now.QuadPart);
    ReviewState state={.visual=p->pending.settings,.frequency_hz=p->loop.frequency_hz,
        .radius=p->loop.radius,.angle_rad=p->loop.angle_rad,.turn=point.turn,
        .paused=p->loop.paused,.running=qft_time_loop_running(&p->loop),
        .width=p->width,.height=p->height,.fullscreen=p->fullscreen};
    state.visual.time_re_offset=point.re_offset;
    state.visual.time_im_offset=point.im_offset;
    state.visual.root_sheet_swap=point.root_sheet_swap;
    state.visual.simulation_time=p->loop.linear?point.turn:0.;
    ReleaseSRWLockShared(&p->lock);
    qft_inspector_read_rails(state.rails);
    state.has_rails=1;
    return state;
}

static void review_mark_saved(void *context,const char *id) {
    review_session_mark((ReviewSession *)context,id);
}

void qft_preview_begin_review(HWND preview,ReviewSession *review) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if(!p) return;
    p->review=review;
    if(p->marks) candidate_marks_set_observer(p->marks,review_mark_saved,review);
    ReviewState initial=review_state(p);
    review_session_present(review,&initial);
}

CandidateMarks *qft_preview_detach_review(HWND preview) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if(!p) return NULL;
    CandidateMarks *marks=p->marks;
    p->marks=NULL;
    p->review=NULL;
    return marks;
}

/* The old request may still be executing. Advance the generation before
   starting the new controller so it cannot publish into the new view. */
void qft_preview_reset_item(HWND preview,unsigned id,unsigned view,uint64_t seed) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if(!p) return;
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    AcquireSRWLockExclusive(&p->lock);
    ++p->viewport_generation;
    int visible=p->loop.visible;
    if (qft_base_has_linear_time(id)) qft_time_loop_init_linear(&p->loop,p->frequency.QuadPart,now.QuadPart);
    else qft_time_loop_init(&p->loop,p->frequency.QuadPart,now.QuadPart);
    p->loop.visible=visible;
    p->has_settings=0;
    p->pending.request=p->started_request;
    p->pending.settings.base_fractal=id;
    p->pending.settings.view=view;
    p->pending.settings.seed=seed;
    if(p->worker) p->error=NULL;
    ReleaseSRWLockExclusive(&p->lock);
    SetWindowTextW(GetParent(preview),qft_model_info(id)->views[view].title);
    InvalidateRect(preview,NULL,FALSE);
}

int qft_preview_reseed(HWND preview,uint64_t seed) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p || !p->review) return 0;
    LARGE_INTEGER entered;QueryPerformanceCounter(&entered);
    ReviewState current=review_state(p);
    if (!qft_base_is_seeded(current.visual.base_fractal) || current.visual.seed==seed) return 0;
    current.visual.seed=seed;
    if (!review_session_reseed(p->review,&current,entered)) return 0;
    AcquireSRWLockExclusive(&p->lock);
    ++p->viewport_generation;
    PreviewAction action={.source="seed",.gesture="reseed",.entered=entered,.before_mode=-1,.after_mode=-1,
                          .settings=p->pending.settings};
    action.settings.seed=seed;
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    accept_action(p,&action,1,now);
    ReleaseSRWLockExclusive(&p->lock);
    InvalidateRect(preview,NULL,FALSE);
    return 1;
}

void qft_preview_capture_review(HWND preview) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if(p && p->review) {
        ReviewState current=review_state(p);
        review_session_update(p->review,&current);
    }
}

/* Sample the last presented orbit when it still agrees with the UI. A mark
   made directly after a slider/view edit captures the new parameters and
   press-time phase, even if the corresponding render is still queued. */
int64_t qft_preview_mark(HWND preview,const InspectorMark *controls) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p) return -1;
    if (!p->marks) {
        p->marks=candidate_marks_open(GetParent(preview),p->review?p->review->candidate_id:qft_preview_base_ids[0]);
        if(p->marks && p->review) candidate_marks_set_observer(p->marks,review_mark_saved,p->review);
    }
    int64_t count=candidate_marks_count(p->marks);
    if (!controls || count<0) return count;
    CandidateMark m={.controls=*controls};
    if(p->review) {
        snprintf(m.presentation_id,sizeof m.presentation_id,"%s",p->review->id);
        qft_preview_capture_review(preview);
    }
    GetSystemTime(&m.captured);
    AcquireSRWLockShared(&p->lock);
    if (!p->has_settings || p->stopping) {
        ReleaseSRWLockShared(&p->lock);return -1;
    }
    const PreviewAction *paint=&p->last_paint;
    m.settings=p->pending.settings;
    m.width=p->width;m.height=p->height;m.fullscreen=p->fullscreen;
    m.frequency=p->loop.frequency_hz;m.radius=p->loop.radius;m.angle=p->loop.angle_rad;
    m.paused=p->loop.paused;m.running=qft_time_loop_running(&p->loop);
    QftTimePoint pressed=qft_time_loop_sample(&p->loop,controls->entered.QuadPart);
    m.from_paint=paint->request && paint->viewport_generation==p->viewport_generation &&
        paint->settings.view==m.settings.view && paint->settings.base_fractal==m.settings.base_fractal &&
        paint->settings.seed==m.settings.seed && same_controls(&paint->settings,&m.settings) && paint->frequency_hz==m.frequency &&
        paint->radius==m.radius && paint->angle_rad==m.angle && paint->running==m.running &&
        (!m.paused || paint->loop_turn==pressed.turn);
    if (m.from_paint) {
        m.settings=paint->settings;
        m.turn=paint->loop_turn;
    } else {
        m.settings.time_re_offset=pressed.re_offset;m.settings.time_im_offset=pressed.im_offset;
        m.settings.root_sheet_swap=pressed.root_sheet_swap;m.turn=pressed.turn;
        m.settings.simulation_time=p->loop.linear?pressed.turn:0.;
    }
    ReleaseSRWLockShared(&p->lock);
    return candidate_marks_enqueue(p->marks,&m)?count:-1;
}

static void reset_cadence(Preview *p,int was_running,int64_t now) {
    if (!was_running && qft_time_loop_running(&p->loop)) {
        p->cadence_epoch=now;
        p->last_slot=0;
        p->last_trace_tick=0;
    }
}

void qft_preview_controls(HWND preview,const QftVisualSettings *settings,double hz,double radius,
                          double angle,const QftPreviewEdit *edit) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p || !settings) return;
    AcquireSRWLockExclusive(&p->lock);
    if (!p->stopping) {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        int was_running=qft_time_loop_running(&p->loop);
        int changed=!p->has_settings || !same_controls(&p->pending.settings,settings) ||
                    radius!=p->loop.radius || ((radius>0. || p->loop.linear) &&
                    (angle!=p->loop.angle_rad || hz!=p->loop.frequency_hz));
        if (!qft_time_loop_set(&p->loop,hz,radius,angle,now.QuadPart)) {
            ReleaseSRWLockExclusive(&p->lock);return;
        }
        if (p->has_settings && p->pending.settings.base_fractal==QFT_BASE_N_BODY &&
            p->pending.settings.body_count!=settings->body_count) {
            qft_time_loop_restart(&p->loop,now.QuadPart);
            ++p->viewport_generation;
        }
        reset_cadence(p,was_running,now.QuadPart);
        PreviewAction action={0};
        action.settings=*settings;
        action.settings.view=p->pending.settings.view;
        action.settings.base_fractal=p->pending.settings.base_fractal;
        action.settings.seed=p->pending.settings.seed;
        action.before_mode=action.after_mode=-1;
        const char *source=p->has_settings?"programmatic":"startup";
        const char *gesture=p->has_settings?"update":"startup";
        if (edit) {
            source=edit->source;gesture=edit->gesture;
            action.before_mode=edit->before_linear;action.after_mode=edit->after_linear;
            action.before_unit=edit->before_unit;action.after_unit=edit->after_unit;
            action.before_physical=edit->before_physical;action.after_physical=edit->after_physical;
            action.entered=edit->entered;
            action.has_units=action.has_physical=1;
        }
        snprintf(action.source,sizeof action.source,"%s",source);
        snprintf(action.gesture,sizeof action.gesture,"%s",gesture);
        accept_action(p,&action,changed,now);
        p->has_settings=1;
    }
    ReleaseSRWLockExclusive(&p->lock);
}

void qft_preview_edit(HWND preview,const QftVisualSettings *settings,const QftPreviewEdit *edit) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p) return;
    /* All controls and transport writers run on the window thread. */
    qft_preview_controls(preview,settings,p->loop.frequency_hz,p->loop.radius,p->loop.angle_rad,edit);
}

void qft_preview_update(HWND preview,const QftVisualSettings *settings) {
    qft_preview_edit(preview,settings,NULL);
}

int qft_preview_metrics(HWND preview, QftPreviewMetrics *out) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p || !out) return 0;
    AcquireSRWLockShared(&p->lock);
    *out=p->metrics;
    ReleaseSRWLockShared(&p->lock);
    return 1;
}

int qft_preview_select_base(HWND preview,unsigned id) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p) return 0;
    unsigned index=0;
    while (index<qft_preview_base_count && qft_preview_base_ids[index]!=id) ++index;
    if (index==qft_preview_base_count) return 0;
    LARGE_INTEGER entered;
    QueryPerformanceCounter(&entered);
    AcquireSRWLockExclusive(&p->lock);
    int accepted=!p->stopping;
    unsigned view=p->pending.settings.view;
    if (accepted && p->has_settings) {
        unsigned previous=p->pending.settings.base_fractal;
        PreviewAction action={.source="base_fractal",.gesture="dial",.entered=entered,
                              .before_mode=-1,.after_mode=-1,.has_physical=1,
                              .before_physical=previous,.after_physical=id,.settings=p->pending.settings};
        action.settings.base_fractal=id;
        if (previous!=id) ++p->viewport_generation;
        accept_action(p,&action,previous!=id || p->error,entered);
    } else if (accepted) {
        p->pending.settings.base_fractal=id;
    }
    ReleaseSRWLockExclusive(&p->lock);
    if (accepted) SetWindowTextW(GetParent(preview),qft_model_info(id)->views[view].title);
    return accepted;
}

static void choose_view(Preview *p,int choice,const char *gesture,LARGE_INTEGER entered) {
    AcquireSRWLockExclusive(&p->lock);
    unsigned previous=p->pending.settings.view,view=previous;
    unsigned base=p->pending.settings.base_fractal;
    /* A click on a GPU error retries the same view. */
    if (choice>=0) view=(unsigned)choice;
    else if (!p->error) view=(view+1)%qft_base_view_count(base);
    if (p->stopping || view>=qft_base_view_count(base)) {
        ReleaseSRWLockExclusive(&p->lock);
        return;
    }
    PreviewAction action={.source="view",.entered=entered,.before_mode=-1,.after_mode=-1,
                          .before_physical=previous,.after_physical=view,.has_physical=1};
    snprintf(action.gesture,sizeof action.gesture,"%s",gesture);
    action.settings=p->pending.settings;
    action.settings.view=view;
    accept_action(p,&action,p->has_settings && (view!=previous || p->error),entered);
    /* Permit view selection before the host submits its first slider state. */
    if (!p->has_settings) p->pending.settings.view=view;
    ReleaseSRWLockExclusive(&p->lock);
    SetWindowTextW(GetParent(p->window),qft_model_info(base)->views[view].title);
}

void qft_preview_select_view(HWND preview,unsigned view) {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (p && view<QFT_N_BODY_VIEW_COUNT) choose_view(p,(int)view,"programmatic",now);
}

static void set_viewport(Preview *p,int fullscreen) {
    RECT client;
    if (!GetClientRect(p->window,&client)) return;
    unsigned width=QFT_PREVIEW_SIZE,height=QFT_PREVIEW_SIZE;
    if (fullscreen) {
        /* A minimized child has no drawable size. Its restore WM_SIZE
           supplies the next physical pixel dimensions. */
        width=client.right>0 && client.bottom>0?(unsigned)client.right:p->width;
        height=client.right>0 && client.bottom>0?(unsigned)client.bottom:p->height;
    }
    AcquireSRWLockExclusive(&p->lock);
    int mode_change=p->fullscreen!=fullscreen;
    if (!p->stopping && (mode_change || width!=p->width || height!=p->height)) {
        LARGE_INTEGER now;
        QueryPerformanceCounter(&now);
        p->width=width;p->height=height;p->fullscreen=fullscreen;
        ++p->viewport_generation;
        if (p->worker) p->error=NULL;
        if (p->has_settings) {
            PreviewAction action={.source="viewport",.entered=now,.before_mode=-1,.after_mode=-1,
                                  .settings=p->pending.settings};
            snprintf(action.gesture,sizeof action.gesture,"%s",mode_change?(fullscreen?"fullscreen":"windowed"):"resize");
            accept_action(p,&action,1,now);
        }
    }
    ReleaseSRWLockExclusive(&p->lock);
}

void qft_preview_fullscreen(HWND preview,int enabled) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p) return;
    set_viewport(p,!!enabled);
    InvalidateRect(preview,NULL,FALSE);
}

void qft_preview_visible(HWND preview,int visible) {
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p) return;
    AcquireSRWLockExclusive(&p->lock);
    if (p->loop.visible!=!!visible) {
        LARGE_INTEGER now;QueryPerformanceCounter(&now);
        int was_running=qft_time_loop_running(&p->loop);
        qft_time_loop_visible(&p->loop,visible,now.QuadPart);
        reset_cadence(p,was_running,now.QuadPart);
        if (p->wake) SetEvent(p->wake);
    }
    ReleaseSRWLockExclusive(&p->lock);
}

void qft_preview_transport(HWND preview,int restart) {
    LARGE_INTEGER now;QueryPerformanceCounter(&now);
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (!p) return;
    AcquireSRWLockExclusive(&p->lock);
    if (!p->stopping) {
        PreviewAction action={.source="transport",.entered=now,.before_mode=-1,.after_mode=-1,
                              .has_units=1,.settings=p->pending.settings};
        action.before_unit=qft_time_loop_sample(&p->loop,now.QuadPart).turn;
        int was_running=qft_time_loop_running(&p->loop);
        if (restart) {
            qft_time_loop_restart(&p->loop,now.QuadPart);
            if (p->loop.linear) ++p->viewport_generation;
        } else qft_time_loop_pause(&p->loop,!p->loop.paused,now.QuadPart);
        snprintf(action.gesture,sizeof action.gesture,"%s",restart?"restart":p->loop.paused?"pause":"resume");
        action.after_unit=qft_time_loop_sample(&p->loop,now.QuadPart).turn;
        reset_cadence(p,was_running,now.QuadPart);
        accept_action(p,&action,p->has_settings && (p->loop.linear || p->loop.radius!=0.),now);
    }
    ReleaseSRWLockExclusive(&p->lock);
}

static void paint_preview(Preview *p, HDC dc, int report_paint) {
    QftVisualSettings label_frame={0};
    RECT bounds;
    GetClientRect(p->window,&bounds);
    int width=bounds.right, height=bounds.bottom, side=width<height?width:height;
    if (side<=0) return;
    int left=(width-side)/2, top=(height-side)/2;
    int saved=SaveDC(dc);
    SetDCBrushColor(dc,background);
    HBRUSH brush=(HBRUSH)GetStockObject(DC_BRUSH);
    AcquireSRWLockExclusive(&p->lock);
    int mismatch=p->display.viewport_generation!=p->viewport_generation ||
                 (p->fullscreen && (p->display.width!=(unsigned)width || p->display.height!=(unsigned)height));
    if (p->error || !p->display.request || mismatch) {
        FillRect(dc,&bounds,brush);
        if (p->error) {
            RECT area=bounds;
            InflateRect(&area,-12,-12);
            SetBkMode(dc,TRANSPARENT);
            SetTextColor(dc,RGB(242,242,242));
            SelectObject(dc,GetStockObject(DEFAULT_GUI_FONT));
            DrawTextW(dc,p->error,-1,&area,DT_CENTER|DT_WORDBREAK|DT_NOPREFIX);
        }
    } else {
        if (!p->fullscreen && width!=height) {
            RECT before={0,0,width>height?left:width,width>height?height:top};
            RECT after={width>height?left+side:0,width>height?0:top+side,width,height};
            FillRect(dc,&before,brush);
            FillRect(dc,&after,brush);
        }
        BITMAPINFO info={0};
        int src_width=(int)p->display.width,src_height=(int)p->display.height;
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),src_width,-src_height,
                                          1,32,BI_RGB,0,0,0,0,0};
        SetStretchBltMode(dc,COLORONCOLOR);
        int first_paint=report_paint && p->last_painted_id!=p->display.request;
        LARGE_INTEGER gdi={0};
        if (first_paint) QueryPerformanceCounter(&gdi);
        int lines=p->fullscreen ?
            SetDIBitsToDevice(dc,0,0,p->display.width,p->display.height,0,0,0,p->display.height,p->front.pixels,
                              &info,DIB_RGB_COLORS) :
            StretchDIBits(dc,left,top,side,side,0,0,src_width,src_height,p->front.pixels,
                          &info,DIB_RGB_COLORS,SRCCOPY);
        /* Finish using front before the worker can acquire it as its next back buffer. */
        GdiFlush();
        if (first_paint && lines>0) {
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            p->last_painted_id=p->display.request;
            p->display.gdi=gdi;
            p->display.painted=now;
            p->last_paint=p->display;
            if(qft_base_is_zeta_generator(p->display.settings.base_fractal) &&
               (!p->display.clock_tick || now.QuadPart-p->last_label_tick>=p->frequency.QuadPart/20)) {
                p->last_label_tick=now.QuadPart;
                label_frame=p->display.settings;
            }
            ++p->metrics.painted_frames;
            if (p->display.clock_tick) ++p->metrics.clock_painted_frames;
            p->metrics.last_input_to_paint_ms=elapsed_ms(p,p->display.entered,now);
            record(p,"paint",&p->display);
        }
    }
    ReleaseSRWLockExclusive(&p->lock);
    RestoreDC(dc,saved);
    if(label_frame.base_fractal)
        qft_inspector_generator_frame(label_frame.base_fractal,label_frame.phase,label_frame.linear_gain,
              label_frame.quadratic_gain,label_frame.dual_gain,label_frame.time_re_offset,label_frame.time_im_offset);
}

static LRESULT CALLBACK preview_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    Preview *p=(Preview *)GetWindowLongPtrW(w,GWLP_USERDATA);
    switch (msg) {
    case WM_CREATE:
        p=calloc(1,sizeof *p);
        if (!p) return -1;
        p->window=w;
        p->width=p->height=QFT_PREVIEW_SIZE;
        p->viewport_generation=1;
        InitializeSRWLock(&p->lock);
        p->pending.settings.base_fractal=qft_preview_base_ids[0];
        p->pending.settings.view=0;
        p->trace=preview_trace_open();
        wchar_t trace_option[8];
        p->trace_all_ticks=GetEnvironmentVariableW(L"QFT_PREVIEW_CLOCK_TRACE",trace_option,8)==3 &&
                           wcscmp(trace_option,L"all")==0;
        SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)p);
        p->wake=CreateEventW(NULL,FALSE,FALSE,NULL);
        p->timer=CreateWaitableTimerExW(NULL,NULL,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);
        if (!p->timer) p->timer=CreateWaitableTimerW(NULL,FALSE,NULL);
        if (QueryPerformanceFrequency(&p->frequency)) {
            LARGE_INTEGER now;QueryPerformanceCounter(&now);
            qft_time_loop_init(&p->loop,p->frequency.QuadPart,now.QuadPart);
        }
        if (p->wake && p->timer && p->frequency.QuadPart) {
            p->worker=CreateThread(NULL,0,run_preview,p,0,NULL);
        }
        if (!p->worker) p->error=L"Could not start the preview worker. Close and reopen the QFT explorer.";
        SetWindowTextW(GetParent(w),qft_model_info(p->pending.settings.base_fractal)->views[0].title);
        return 0;
    case PREVIEW_READY:
        if (p) {
            AcquireSRWLockExclusive(&p->lock);
            p->notice_pending=0;
            ReleaseSRWLockExclusive(&p->lock);
            InvalidateRect(w,NULL,FALSE);
        }
        return 0;
    case WM_SIZE:
#ifdef WM_DPICHANGED_AFTERPARENT
    case WM_DPICHANGED_AFTERPARENT:
#endif
        /* Mode switches can trigger WM_SIZE before the host sets the new
           mode. Defer allocation until all synchronous layout work completes. */
        if (p && p->fullscreen && !p->resize_notice)
            p->resize_notice=PostMessageW(w,PREVIEW_RESIZE,0,0)!=FALSE;
        InvalidateRect(w,NULL,FALSE);
        return 0;
    case PREVIEW_RESIZE:
        if (p) {
            p->resize_notice=0;
            if (p->fullscreen) set_viewport(p,1);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(w,&ps);
        if (p) paint_preview(p,dc,1);
        EndPaint(w,&ps);
        return 0;
    }
    case WM_PRINTCLIENT:
        if (p) paint_preview(p,(HDC)wp,0);
        return 0;
    case WM_LBUTTONUP: {
        LARGE_INTEGER entered;
        QueryPerformanceCounter(&entered);
        SetFocus(w);
        if (p) choose_view(p,-1,"click",entered);
        return 0;
    }
    case WM_GETDLGCODE:
        if (lp && (wp==VK_SPACE || wp==VK_HOME)) return DLGC_WANTMESSAGE;
        return DLGC_WANTCHARS;
    case WM_KEYDOWN:
        if (p && (wp==VK_SPACE || wp==VK_HOME)) {
            if (!(lp & ((LPARAM)1<<30))) qft_preview_transport(w,wp==VK_HOME);
            return 0;
        }
        if (p && wp>='1' && wp<='3') {
            LARGE_INTEGER entered;
            QueryPerformanceCounter(&entered);
            choose_view(p,(int)wp-'1',"key",entered); return 0;
        }
        break;
    case WM_DESTROY:
        if (p) {
            AcquireSRWLockExclusive(&p->lock);
            p->stopping=1;
            if (p->pending.request!=p->started_request) record(p,"cancelled",&p->pending);
            retire_front(p);
            if (p->wake) SetEvent(p->wake);
            ReleaseSRWLockExclusive(&p->lock);
            if (p->worker) {
                WaitForSingleObject(p->worker,INFINITE);
                CloseHandle(p->worker);
            }
            if (p->wake) CloseHandle(p->wake);
            if (p->timer) CloseHandle(p->timer);
            if (p->metrics.clock_ticks) {
                const PreviewAction *last=p->display.request?&p->display:&p->pending;
                PreviewAction summary={.source="clock",.gesture="summary",.before_mode=-1,.after_mode=-1,
                                       .warmup=-1,.settings=last->settings,.width=last->width,.height=last->height,
                                       .fullscreen=last->fullscreen,.viewport_generation=last->viewport_generation,
                                       .frequency_hz=last->frequency_hz,.radius=last->radius,.angle_rad=last->angle_rad,
                                       .loop_turn=last->loop_turn,.running=last->running};
                record(p,"clock_summary",&summary);
            }
            preview_trace_close(p->trace);
            candidate_marks_close(p->marks);
            free(p->front.pixels);
            SetWindowLongPtrW(w,GWLP_USERDATA,0);
            free(p);
        }
        return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}

HWND qft_preview_create(HWND parent) {
    HINSTANCE instance=GetModuleHandleW(NULL);
    WNDCLASSW cls={0};
    cls.lpfnWndProc=preview_proc;
    cls.hInstance=instance;
    cls.hCursor=LoadCursorW(NULL,IDC_HAND);
    cls.lpszClassName=preview_class;
    if (!RegisterClassW(&cls) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return NULL;
    return CreateWindowExW(0,preview_class,L"GPU preview",WS_VISIBLE|WS_CHILD|WS_TABSTOP,
                           0,0,1,1,parent,(HMENU)(INT_PTR)QFT_PREVIEW_ID,instance,NULL);
}
