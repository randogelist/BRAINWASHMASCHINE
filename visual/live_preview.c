#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include "live_preview.h"
#include "preview_trace.h"
#include "../logic/qft_time_loop.h"
#include <stdio.h>
#include <stdlib.h>

enum { PREVIEW_READY = WM_APP + 31, PIXELS = QFT_PREVIEW_SIZE * QFT_PREVIEW_SIZE };
static const wchar_t preview_class[] = L"QftLivePreview";
static const wchar_t *const titles[] = {
    L"QFT explorer \u00b7 Drift", L"QFT explorer \u00b7 Phase response", L"QFT explorer \u00b7 Contours"
};
static const wchar_t *const halley_titles[] = {
    L"QFT explorer \u00b7 Root basins", L"QFT explorer \u00b7 Halley correction",
    L"QFT explorer \u00b7 Capture time"
};
static const wchar_t *const sextic_titles[] = {
    L"QFT explorer \u00b7 Six-root basins", L"QFT explorer \u00b7 Cubic root pairs",
    L"QFT explorer \u00b7 Sextic capture time"
};
static const wchar_t *view_title(unsigned base,unsigned view) {
    if (base==QFT_BASE_SEXTIC) return sextic_titles[view];
    return base==QFT_BASE_HALLEY ? halley_titles[view] : titles[view];
}
static const COLORREF background = RGB(27,30,35);
const unsigned qft_preview_base_ids[] = { QFT_BASE_CRITICAL_DUAL, QFT_BASE_HALLEY, QFT_BASE_SEXTIC };
const unsigned qft_preview_base_count = sizeof qft_preview_base_ids / sizeof qft_preview_base_ids[0];

typedef struct {
    HWND window;
    HANDLE worker,wake,timer;
    SRWLOCK lock;
    int stopping, notice_pending, has_settings;
    PreviewAction pending,display;
    uint64_t next_action,next_request,started_request,last_painted_id;
    LARGE_INTEGER frequency;
    QftTimeLoop loop;
    int trace_all_ticks;
    int64_t cadence_epoch,last_slot,last_trace_tick;
    uint32_t *storage, *front, *back;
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

static DWORD WINAPI run_preview(void *context) {
    Preview *p=context;
    RenderGpu *gpu=NULL;
    AcquireSRWLockExclusive(&p->lock);
    while (!p->stopping) {
        wait_for_request(p);
        if (p->stopping) break;
        PreviewAction action=p->pending;
        p->started_request=action.request;
        action.warmup=gpu==NULL;
        QueryPerformanceCounter(&action.started);
        record(p,"render_start",&action);
        uint32_t *dest=p->back;
        ReleaseSRWLockExclusive(&p->lock);

        const wchar_t *error=NULL;
        if (!gpu) {
            gpu=render_gpu_open();
            if (!gpu) error=L"GPU preview unavailable. Check the AMD HIP driver and the kernel source in visual, then click to retry.";
            else if (!render_gpu_resize(gpu,QFT_PREVIEW_SIZE,QFT_PREVIEW_SIZE))
                error=L"GPU preview buffers could not be allocated. Free GPU memory, then click to retry.";
        }
        QueryPerformanceCounter(&action.initialized);
        if (!error) {
            if (!render_gpu_live_timed(gpu,QFT_PREVIEW_SIZE,QFT_PREVIEW_SIZE,&action.settings,dest,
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
        p->error=error;
        if (!error) {
            retire_front(p);
            p->back=p->front;
            p->front=dest;
            QueryPerformanceCounter(&action.published);
            p->display=action;
            p->metrics.last_gpu_ms=elapsed_ms(p,action.initialized,action.finished);
            ++p->metrics.frames;
            if (p->metrics.last_gpu_ms>2.5) ++p->metrics.deadline_misses;
            if (action.clock_tick) {
                ++p->metrics.clock_frames;
                if (p->metrics.last_gpu_ms>2.5) ++p->metrics.clock_deadline_misses;
            }
            record(p,"gpu",&action);
        } else {
            record(p,"error",&action);
        }
        /* At most one notification is outstanding while the UI processes input. */
        if (!p->notice_pending)
            p->notice_pending=PostMessageW(p->window,PREVIEW_READY,0,0)!=FALSE;
    }
    ReleaseSRWLockExclusive(&p->lock);
    render_gpu_close(gpu);
    return 0;
}

static void accept_action(Preview *p,PreviewAction *action,int redraw,LARGE_INTEGER sample_time) {
    action->warmup=-1;
    action->action=++p->next_action;
    QueryPerformanceCounter(&action->queued);
    QftTimePoint point=qft_time_loop_sample(&p->loop,sample_time.QuadPart);
    action->frequency_hz=p->loop.frequency_hz;action->radius=p->loop.radius;
    action->angle_rad=p->loop.angle_rad;action->loop_turn=point.turn;
    action->running=qft_time_loop_running(&p->loop);
    action->settings.time_re_offset=point.re_offset;
    action->settings.time_im_offset=point.im_offset;
    action->settings.root_sheet_swap=point.root_sheet_swap;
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
    return a->depth==b->depth && a->phase==b->phase && a->linear_gain==b->linear_gain &&
           a->quadratic_gain==b->quadratic_gain && a->dual_gain==b->dual_gain &&
           a->hue==b->hue && a->exposure==b->exposure;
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
                    radius!=p->loop.radius || (radius>0. && (angle!=p->loop.angle_rad || hz!=p->loop.frequency_hz));
        if (!qft_time_loop_set(&p->loop,hz,radius,angle,now.QuadPart)) {
            ReleaseSRWLockExclusive(&p->lock);return;
        }
        reset_cadence(p,was_running,now.QuadPart);
        PreviewAction action={0};
        action.settings=*settings;
        action.settings.view=p->pending.settings.view;
        action.settings.base_fractal=p->pending.settings.base_fractal;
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
        accept_action(p,&action,previous!=id || p->error,entered);
    } else if (accepted) {
        p->pending.settings.base_fractal=id;
    }
    ReleaseSRWLockExclusive(&p->lock);
    if (accepted) SetWindowTextW(GetParent(preview),view_title(id,view));
    return accepted;
}

static void choose_view(Preview *p,int choice,const char *gesture,LARGE_INTEGER entered) {
    AcquireSRWLockExclusive(&p->lock);
    unsigned previous=p->pending.settings.view,view=previous;
    unsigned base=p->pending.settings.base_fractal;
    /* A click on a GPU error retries the same view. */
    if (choice>=0) view=(unsigned)choice;
    else if (!p->error) view=(view+1)%3;
    if (!p->stopping) {
        PreviewAction action={.source="view",.entered=entered,.before_mode=-1,.after_mode=-1,
                              .before_physical=previous,.after_physical=view,.has_physical=1};
        snprintf(action.gesture,sizeof action.gesture,"%s",gesture);
        action.settings=p->pending.settings;
        action.settings.view=view;
        accept_action(p,&action,p->has_settings && (view!=previous || p->error),entered);
        /* Permit view selection before the host submits its first slider state. */
        if (!p->has_settings) p->pending.settings.view=view;
    }
    ReleaseSRWLockExclusive(&p->lock);
    SetWindowTextW(GetParent(p->window),view_title(base,view));
}

void qft_preview_select_view(HWND preview,unsigned view) {
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    Preview *p=(Preview *)GetWindowLongPtrW(preview,GWLP_USERDATA);
    if (p && view<3) choose_view(p,(int)view,"programmatic",now);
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
        if (restart) qft_time_loop_restart(&p->loop,now.QuadPart);
        else qft_time_loop_pause(&p->loop,!p->loop.paused,now.QuadPart);
        snprintf(action.gesture,sizeof action.gesture,"%s",restart?"restart":p->loop.paused?"pause":"resume");
        action.after_unit=qft_time_loop_sample(&p->loop,now.QuadPart).turn;
        reset_cadence(p,was_running,now.QuadPart);
        accept_action(p,&action,p->has_settings && p->loop.radius!=0.,now);
    }
    ReleaseSRWLockExclusive(&p->lock);
}

static void paint_preview(Preview *p, HDC dc, int report_paint) {
    RECT bounds;
    GetClientRect(p->window,&bounds);
    int width=bounds.right, height=bounds.bottom, side=width<height?width:height;
    if (side<=0) return;
    int left=(width-side)/2, top=(height-side)/2;
    int saved=SaveDC(dc);
    SetDCBrushColor(dc,background);
    HBRUSH brush=(HBRUSH)GetStockObject(DC_BRUSH);
    AcquireSRWLockExclusive(&p->lock);
    if (p->error || !p->display.request) {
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
        if (width!=height) {
            RECT before={0,0,width>height?left:width,width>height?height:top};
            RECT after={width>height?left+side:0,width>height?0:top+side,width,height};
            FillRect(dc,&before,brush);
            FillRect(dc,&after,brush);
        }
        BITMAPINFO info={0};
        info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),QFT_PREVIEW_SIZE,-QFT_PREVIEW_SIZE,
                                          1,32,BI_RGB,0,0,0,0,0};
        SetStretchBltMode(dc,COLORONCOLOR);
        int first_paint=report_paint && p->last_painted_id!=p->display.request;
        LARGE_INTEGER gdi={0};
        if (first_paint) QueryPerformanceCounter(&gdi);
        int lines=StretchDIBits(dc,left,top,side,side,0,0,QFT_PREVIEW_SIZE,QFT_PREVIEW_SIZE,p->front,
                                &info,DIB_RGB_COLORS,SRCCOPY);
        /* Finish using front before the worker can acquire it as its next back buffer. */
        GdiFlush();
        if (first_paint && lines>0) {
            LARGE_INTEGER now;
            QueryPerformanceCounter(&now);
            p->last_painted_id=p->display.request;
            p->display.gdi=gdi;
            p->display.painted=now;
            ++p->metrics.painted_frames;
            if (p->display.clock_tick) ++p->metrics.clock_painted_frames;
            p->metrics.last_input_to_paint_ms=elapsed_ms(p,p->display.entered,now);
            record(p,"paint",&p->display);
        }
    }
    ReleaseSRWLockExclusive(&p->lock);
    RestoreDC(dc,saved);
}

static LRESULT CALLBACK preview_proc(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    Preview *p=(Preview *)GetWindowLongPtrW(w,GWLP_USERDATA);
    switch (msg) {
    case WM_CREATE:
        p=calloc(1,sizeof *p);
        if (!p) return -1;
        p->window=w;
        InitializeSRWLock(&p->lock);
        p->pending.settings.base_fractal=qft_preview_base_ids[0];
        p->pending.settings.view=2;
        p->trace=preview_trace_open();
        wchar_t trace_option[8];
        p->trace_all_ticks=GetEnvironmentVariableW(L"QFT_PREVIEW_CLOCK_TRACE",trace_option,8)==3 &&
                           wcscmp(trace_option,L"all")==0;
        SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)p);
        p->storage=malloc(2u*PIXELS*sizeof *p->storage);
        p->wake=CreateEventW(NULL,FALSE,FALSE,NULL);
        p->timer=CreateWaitableTimerExW(NULL,NULL,CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,TIMER_ALL_ACCESS);
        if (!p->timer) p->timer=CreateWaitableTimerW(NULL,FALSE,NULL);
        if (QueryPerformanceFrequency(&p->frequency)) {
            LARGE_INTEGER now;QueryPerformanceCounter(&now);
            qft_time_loop_init(&p->loop,p->frequency.QuadPart,now.QuadPart);
        }
        if (p->storage && p->wake && p->timer && p->frequency.QuadPart) {
            p->front=p->storage;
            p->back=p->storage+PIXELS;
            p->worker=CreateThread(NULL,0,run_preview,p,0,NULL);
        }
        if (!p->worker) p->error=L"Could not start the preview worker. Close and reopen the QFT explorer.";
        SetWindowTextW(GetParent(w),titles[2]);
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
        InvalidateRect(w,NULL,FALSE);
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
                PreviewAction summary={.source="clock",.gesture="summary",.before_mode=-1,.after_mode=-1,
                                       .warmup=-1,.settings=p->display.request?p->display.settings:p->pending.settings,
                                       .frequency_hz=p->display.frequency_hz,
                                       .radius=p->display.radius,.angle_rad=p->display.angle_rad,
                                       .loop_turn=p->display.loop_turn,.running=p->display.running};
                record(p,"clock_summary",&summary);
            }
            preview_trace_close(p->trace);
            free(p->storage);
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
