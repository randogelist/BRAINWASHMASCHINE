/* Opt-in Windows verified-step preview. Included by pixel_hip_bench.c
 * only when ZETA_INTERACTIVE_PREVIEW is explicitly selected at build.
 * A worker owns every HIP/transaction operation; the UI owns GDI and
 * the sole reader lease. No active catalogue or fast-path admission.
 */
#ifndef ZETA_VERIFIED_WINDOW_H
#define ZETA_VERIFIED_WINDOW_H
#include "zeta_stroke.h"

enum { ZWIN_INIT, ZWIN_READY, ZWIN_BUSY, ZWIN_FAILED, ZWIN_STOPPED };
enum { ZWIN_VIEW, ZWIN_EDIT, ZWIN_UNDO, ZWIN_REDO, ZWIN_SAVE };
typedef struct {
    uint64_t base;
    unsigned tick;
    int bend,kind;
    size_t index,count;
    ZtxEdit edits[ZBR_MAX];
} ZwinCommand;
typedef struct {
    int state,initialized,can_undo,can_redo;
    ZpubMeta meta;
    double verified_ms;
    uint64_t saves;
} ZwinStatus;
typedef struct {
    SRWLOCK gate;
    HANDLE stop,request;
    const char *path,*save_dir;
    Zpub pub;
    int brush_mode,restore_mode;
    Zbh *brush;
    uint16_t *display[ZPUB_SLOTS];
    ZwinStatus status;
    ZwinCommand command;
    /* UI-thread-only state below. */
    ZpubMeta painted;
    RECT image,stroke_box;
    ZpubMeta stroke_meta;
    Zstroke *stroke;
    int radius;
    int painted_valid,playing,ui_error;
    int last_status;
    uint64_t last_status_revision,last_saved;
    const char *notice;
} Zwin;

static ZwinStatus zwin_status(Zwin *w) {
    ZwinStatus s;
    AcquireSRWLockExclusive(&w->gate);
    s=w->status;
    ReleaseSRWLockExclusive(&w->gate);
    return s;
}
static void zwin_set_state(Zwin *w,int state) {
    AcquireSRWLockExclusive(&w->gate);
    w->status.state=state;
    ReleaseSRWLockExclusive(&w->gate);
}
static void zwin_ready(Zwin *w,const ZtxState *tx,int can_undo,int can_redo,double elapsed) {
    AcquireSRWLockExclusive(&w->gate);
    w->status=(ZwinStatus){ZWIN_READY,1,can_undo,can_redo,
        {tx->revision,tx->active.tick,tx->active.bend},elapsed,w->status.saves};
    ReleaseSRWLockExclusive(&w->gate);
}
/* Save does not advance the image revision or alter undo/redo counts. */
static void zwin_saved(Zwin *w,uint64_t serial) {
    AcquireSRWLockExclusive(&w->gate);
    w->status.saves=serial;w->status.state=ZWIN_READY;
    ReleaseSRWLockExclusive(&w->gate);
}
static int zwin_stopped(const Zwin *w) {
    return WaitForSingleObject(w->stop,0)==WAIT_OBJECT_0;
}
#include "zeta_brush_window.h"

static Zpub *zwin_mailbox(Zwin *w) {
    return w->brush_mode?&w->brush->pub:&w->pub;
}
static DWORD WINAPI zwin_producer(LPVOID arg) {
    Zwin *w=(Zwin *)arg;
    Gpu gpu={0}; ZgtCheck c={0};
    uint16_t *bank0=NULL,*bank1=NULL,*shadow0=NULL,*shadow1=NULL,*expected=NULL;
    void *second=NULL;
    DWORD rc=1;
    ZgtUpload up;
    LARGE_INTEGER hz;
    ZtxEdit previous={0,0};
    int can_undo=0;
    bank0=malloc(frame_bytes);bank1=malloc(frame_bytes);
    shadow0=malloc(frame_bytes);shadow1=malloc(frame_bytes);expected=malloc(frame_bytes);
    if(!bank0 || !bank1 || !shadow0 || !shadow1 || !expected ||
       !QueryPerformanceFrequency(&hz) || hz.QuadPart<=0) goto done;
    if(zwin_stopped(w)) {rc=0;goto done;}
    printf("PREVIEW_BASELINE\t%s\n",w->path);
    if(!read_reference_bmp(w->path,bank0) ||
       !ztx_init(&c.tx,bank0,bank1,UINT16_C(0xf800),0,256) ||
       !open_gpu(&gpu) ||
       !checked(hipMalloc(&second,frame_bytes),"preview spare source")) goto done;
    c.gpu=&gpu;c.expected=expected;c.receipt_slot=2;
    c.slots[0]=(ZgtSlot){gpu.dsource,shadow0,0,0,0};
    c.slots[1]=(ZgtSlot){second,shadow1,0,0,0};
    if(!zgt_upload(&c,0,c.tx.active.canonical,&up) ||
       zgt_verify_source(&c,0,c.tx.active.canonical,0)!=1 ||
       !zgt_frame(&c,0,&c.tx.active)) goto done;
    memcpy(w->display[0],gpu.staging,frame_bytes);
    if(memcmp(w->display[0],expected,frame_bytes)!=0 ||
       !zpub_init(&w->pub,w->display[0],w->display[1],w->display[2],0,256)) goto done;
    c.publication=&w->pub;
    zwin_ready(w,&c.tx,0,0,0);
    puts("PREVIEW_INITIAL_FRAME_VERIFIED");
    fflush(stdout);
    HANDLE events[]={w->stop,w->request};
    for(;;) {
        DWORD wait=WaitForMultipleObjects(2,events,FALSE,INFINITE);
        if(wait==WAIT_OBJECT_0) {rc=0;break;}
        if(wait!=WAIT_OBJECT_0+1) goto done;
        ZwinCommand cmd;
        AcquireSRWLockExclusive(&w->gate);
        int busy=w->status.state==ZWIN_BUSY;
        cmd=w->command;
        ReleaseSRWLockExclusive(&w->gate);
        if(!busy || cmd.base!=c.tx.revision) {
            fputs("Preview command rejected: stale or absent revision\n",stderr);
            goto done;
        }
        if(zwin_stopped(w)) {rc=0;break;}
        ZtxEdit edit={0,0},record={0,0};
        size_t count=0;
        ZtxSpace space=ZTX_CANONICAL;
        if(cmd.kind==ZWIN_EDIT) {
            size_t canonical;
            if(!zctl_locate(&c.tx.active,cmd.index,&canonical)) goto done;
            edit=(ZtxEdit){(uint32_t)cmd.index,UINT16_C(0x001f)};
            record=(ZtxEdit){(uint32_t)canonical,edit.mask};
            count=1;space=ZTX_DISPLAY;
        } else if(cmd.kind==ZWIN_UNDO) {
            if(!can_undo) goto done;
            edit=previous;count=1;
        } else if(cmd.kind!=ZWIN_VIEW) goto done;
        LARGE_INTEGER start,end;
        if(!now(&start)) goto done;
        uint64_t token=ztx_stage(&c.tx,cmd.base,cmd.tick,cmd.bend,
                                space,count?&edit:NULL,count);
        unsigned slot;
        if(!token || !zgt_stage_check(&c,token,&slot,&up) ||
           zgt_verify_source(&c,slot,c.tx.staged.canonical,token)!=1 ||
           !zgt_frame(&c,slot,&c.tx.staged)) goto done;
        if(zwin_stopped(w)) {
            if(!ztx_abort(&c.tx,token)) goto done;
            rc=0;break;
        }
        if(!zgt_commit_checked(&c,slot,token) ||
           !now(&end) || end.QuadPart<start.QuadPart) goto done;
        if(cmd.kind==ZWIN_EDIT) {previous=record;can_undo=1;}
        else if(cmd.kind==ZWIN_UNDO) can_undo=0;
        double ms=1000.0*(double)(end.QuadPart-start.QuadPart)/(double)hz.QuadPart;
        zwin_ready(w,&c.tx,can_undo,0,ms);
        printf("PREVIEW_REVISION\t%llu\ttick=%u\tbend=%d\tsource_words=%zu\t"
               "verified_ms=%.6f\tverified_path_over_2.50=%u\n",
            (unsigned long long)c.tx.revision,c.tx.active.tick,c.tx.active.bend,
            up.words,ms,(unsigned)(ms>2.50));
        fflush(stdout);
    }
done:
    /* Keep display banks alive: the UI may still paint the last good
     * snapshot while worker-owned GPU and canonical resources retire. */
    if(rc) {
        fputs("PREVIEW_PRODUCER_FAILED; no further transactions\n",stderr);
        zwin_set_state(w,ZWIN_FAILED);
    } else zwin_set_state(w,ZWIN_STOPPED);
    if(gpu.stream) (void)hipStreamSynchronize(gpu.stream);
    if(second) (void)hipFree(second);
    close_gpu(&gpu);
    free(expected);free(shadow1);free(shadow0);free(bank1);free(bank0);
    return rc;
}

/* UI request gate. The source coordinates are exactly those of the last
 * completed GDI paint. Busy requests are not queued or silently replayed.
 */
static int zwin_send(Zwin *w,unsigned tick,int bend,int kind,size_t index) {
    int accepted=0;
    AcquireSRWLockExclusive(&w->gate);
    if(!w->ui_error && w->painted_valid && w->status.state==ZWIN_READY &&
       zpub_meta_equal(w->painted,w->status.meta) && tick<=1024 &&
       bend>=-256 && bend<=256 &&
       (kind==ZWIN_VIEW || (kind==ZWIN_EDIT && index<ZPT_COUNT) ||
        (kind==ZWIN_UNDO && w->status.can_undo) ||
        (kind==ZWIN_REDO && w->brush_mode && w->status.can_redo) ||
        (kind==ZWIN_SAVE && w->brush_mode && w->save_dir))) {
        w->command=(ZwinCommand){.base=w->painted.revision,.tick=tick,.bend=bend,
            .kind=kind,.index=index};
        w->status.state=ZWIN_BUSY;
        if(SetEvent(w->request)) accepted=1;
        else {w->status.state=ZWIN_FAILED;w->ui_error=1;}
    }
    ReleaseSRWLockExclusive(&w->gate);
    if(accepted) w->notice=kind==ZWIN_SAVE?"Saving verified checkpoint.":"";
    else w->notice="Request not accepted; wait for the verified frame or use a valid control.";
    if(w->ui_error) (void)SetEvent(w->stop);
    return accepted;
}

/* Screen-coordinate stroke capture. Only the UI owner accesses stroke.
 * Resize, capture loss, leaving the image, or overflow discards it.
 * No partial transaction or live mutation during the drag.
 */
static int zwin_grid(RECT r,int x,int y,int *col,int *row) {
    if(r.right<=r.left || r.bottom<=r.top ||
       x<r.left || x>=r.right || y<r.top || y>=r.bottom) return 0;
    *col=(int)((size_t)(x-r.left)*ZPT_SIDE/(size_t)(r.right-r.left));
    *row=(int)((size_t)(y-r.top)*ZPT_SIDE/(size_t)(r.bottom-r.top));
    return zst_inside(*col,*row);
}
static void zwin_cancel_stroke(HWND hwnd,Zwin *w,const char *notice) {
    if(!w->stroke || !w->stroke->started) return;
    zst_cancel(w->stroke);
    if(GetCapture()==hwnd) (void)ReleaseCapture();
    w->notice=notice;
    (void)InvalidateRect(hwnd,NULL,FALSE);
}
static int zwin_send_stroke(Zwin *w) {
    Zstroke *s=w->stroke;
    int accepted=0;
    if(!s || !s->started || s->failed || !s->covered.n) return 0;
    AcquireSRWLockExclusive(&w->gate);
    if(!w->ui_error && w->painted_valid && w->status.state==ZWIN_READY &&
       zpub_meta_equal(w->stroke_meta,w->painted) &&
       zpub_meta_equal(w->stroke_meta,w->status.meta) &&
       EqualRect(&w->stroke_box,&w->image)) {
        w->command.base=w->stroke_meta.revision;
        w->command.tick=w->stroke_meta.tick;
        w->command.bend=w->stroke_meta.bend;
        w->command.kind=ZWIN_EDIT;w->command.count=s->covered.n;
        memcpy(w->command.edits,s->covered.item,s->covered.n*sizeof(ZtxEdit));
        w->status.state=ZWIN_BUSY;
        if(SetEvent(w->request)) accepted=1;
        else {w->status.state=ZWIN_FAILED;w->ui_error=1;}
    }
    ReleaseSRWLockExclusive(&w->gate);
    if(w->ui_error) (void)SetEvent(w->stop);
    return accepted;
}

typedef struct {
    BITMAPINFOHEADER header;
    DWORD masks[3];
} ZwinDib;
_Static_assert(sizeof(BITMAPINFOHEADER)==40 &&
               offsetof(ZwinDib,masks)==40,"RGB565 DIB header layout");

static void zwin_paint(HWND hwnd,Zwin *w) {
    /* Expand the update to the whole client; no partial-new-revision paint. */
    (void)InvalidateRect(hwnd,NULL,FALSE);
    PAINTSTRUCT ps;
    HDC dc=BeginPaint(hwnd,&ps);
    if(!dc) {
        w->ui_error=1;w->painted_valid=0;
        fputs("PREVIEW_BEGIN_PAINT_FAILED\n",stderr);
        (void)EndPaint(hwnd,&ps);
        (void)SetEvent(w->stop);
        (void)PostMessageW(hwnd,WM_CLOSE,0,0);
        return;
    }
    RECT client;
    int ok=GetClientRect(hwnd,&client)!=0;
    ZwinStatus status=zwin_status(w);
    if(w->last_saved!=status.saves)
        w->notice="Checkpoint saved and read back in this session's output directory.";
    if(status.state==ZWIN_FAILED)
        w->notice="Worker stopped; inspect the session diagnostics.";
    ZpubRead read={0};
    w->painted_valid=0;
    if(ok) {
        (void)FillRect(dc,&client,(HBRUSH)GetStockObject(BLACK_BRUSH));
        LONG width=client.right-client.left,height=client.bottom-client.top-78;
        LONG side=width<height?width:height;
        if(side>512) side=512;
        if(side>0 && status.initialized) {
            if(!zpub_acquire(zwin_mailbox(w),&read)) ok=0;
            else {
                RECT box={(width-side)/2,78,(width+side)/2,78+side};
                ZwinDib dib={0};
                dib.header.biSize=sizeof(BITMAPINFOHEADER);
                dib.header.biWidth=ZPT_SIDE;dib.header.biHeight=-ZPT_SIDE;
                dib.header.biPlanes=1;dib.header.biBitCount=16;
                dib.header.biCompression=BI_BITFIELDS;
                dib.header.biSizeImage=(DWORD)frame_bytes;
                dib.masks[0]=0xf800;dib.masks[1]=0x07e0;dib.masks[2]=0x001f;
                int scan=0;
                if(SetStretchBltMode(dc,COLORONCOLOR))
                    scan=StretchDIBits(dc,box.left,box.top,(int)side,(int)side,
                         0,0,ZPT_SIDE,ZPT_SIDE,read.pixels,
                         (const BITMAPINFO *)&dib,DIB_RGB_COLORS,SRCCOPY);
                int flushed=GdiFlush()!=0;
                int released=zpub_release(zwin_mailbox(w),&read);
                if(scan!=0 && scan!=(int)GDI_ERROR && flushed && released) {
                    w->painted=read.meta;w->image=box;w->painted_valid=1;
                } else ok=0;
            }
        }
        char line[768];
        const char *name=status.state==ZWIN_READY?"ready":
            status.state==ZWIN_BUSY?"verifying":status.state==ZWIN_FAILED?"failed":
            status.state==ZWIN_STOPPED?"stopped":"initializing";
        if(w->painted_valid && w->brush_mode)
            (void)snprintf(line,sizeof(line),
                "Packed brush | %s | rev %llu | tick %u | bend %d | radius %d | undo %d / redo %d | saved %llu\n"
                "Arrows: time/bend  Space: play  Drag: blue brush  1/2/3: radius 2/4/8  U/R: undo/redo  S: save\n%s",
                name,(unsigned long long)w->painted.revision,w->painted.tick,
                w->painted.bend,w->radius,status.can_undo,status.can_redo,
                (unsigned long long)status.saves,w->notice?w->notice:"");
        else if(w->painted_valid)
            (void)snprintf(line,sizeof(line),
                "Verified-step preview | %s | rev %llu | tick %u | bend %d | %s | last verify %.2f ms\n"
                "Left/Right: time  Up/Down: bend  Space: play/pause  Home: neutral  Click: toggle blue  U: undo\n%s",
                name,(unsigned long long)w->painted.revision,w->painted.tick,
                w->painted.bend,w->playing?"playing":"paused",status.verified_ms,
                w->notice?w->notice:"");
        else
            (void)snprintf(line,sizeof(line),"Verified-step preview | %s\n%s",
                name,w->notice?w->notice:"Waiting for a complete frame.");
        RECT caption={8,4,client.right-8,76};
        (void)SetBkMode(dc,TRANSPARENT);
        (void)SetTextColor(dc,RGB(230,235,245));
        (void)DrawTextA(dc,line,-1,&caption,DT_LEFT|DT_WORDBREAK|DT_NOPREFIX);
    }
    w->last_status=status.state;w->last_status_revision=status.meta.revision;
    w->last_saved=status.saves;
    (void)EndPaint(hwnd,&ps);
    if(!ok) {
        w->ui_error=1;w->painted_valid=0;
        fputs("PREVIEW_PAINT_FAILED\n",stderr);
        (void)SetEvent(w->stop);
        (void)PostMessageW(hwnd,WM_CLOSE,0,0);
    }
}
static LRESULT CALLBACK zwin_proc(HWND hwnd,UINT message,WPARAM wp,LPARAM lp) {
    if(message==WM_NCCREATE) {
        const CREATESTRUCTW *create=(const CREATESTRUCTW *)lp;
        (void)SetWindowLongPtrW(hwnd,GWLP_USERDATA,(LONG_PTR)create->lpCreateParams);
        return TRUE;
    }
    Zwin *w=(Zwin *)GetWindowLongPtrW(hwnd,GWLP_USERDATA);
    if(!w) return DefWindowProcW(hwnd,message,wp,lp);
    switch(message) {
    case WM_CREATE:
        return SetTimer(hwnd,1,50,NULL)?0:-1;
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        zwin_cancel_stroke(hwnd,w,"Stroke canceled: viewport resized.");
        w->painted_valid=0;
        (void)InvalidateRect(hwnd,NULL,FALSE);return 0;
    case WM_PAINT:
        zwin_paint(hwnd,w);return 0;
    case WM_TIMER:
        if(wp==1) {
            ZwinStatus status=zwin_status(w);
            if(status.state==ZWIN_FAILED || status.state==ZWIN_STOPPED) w->playing=0;
            if(w->last_saved!=status.saves)
                w->notice="Checkpoint saved and read back in this session's output directory.";
            if(w->last_status!=status.state || w->last_status_revision!=status.meta.revision ||
               w->last_saved!=status.saves)
                (void)InvalidateRect(hwnd,NULL,FALSE);
            if(w->playing && (!w->stroke || !w->stroke->started) &&
               status.state==ZWIN_READY && w->painted_valid &&
               zpub_meta_equal(w->painted,status.meta)) {
                if(zwin_send(w,(w->painted.tick+8)%1024,w->painted.bend,ZWIN_VIEW,0))
                    (void)InvalidateRect(hwnd,NULL,FALSE);
            }
        }
        return 0;
    case WM_KEYDOWN: {
        if(wp==VK_ESCAPE) {
            if(w->stroke && w->stroke->started) {
                zwin_cancel_stroke(hwnd,w,"Stroke canceled.");return 0;
            }
            (void)DestroyWindow(hwnd);return 0;
        }
        if(w->stroke && w->stroke->started) {
            w->notice="Release or cancel the stroke before changing controls.";
            (void)InvalidateRect(hwnd,NULL,FALSE);return 0;
        }
        if(w->brush_mode && (wp=='1' || wp=='2' || wp=='3')) {
            w->radius=wp=='1'?2:wp=='2'?4:8;
            (void)InvalidateRect(hwnd,NULL,FALSE);return 0;
        }
        if(wp==VK_SPACE) {
            w->playing=!w->playing;w->notice="";
            (void)InvalidateRect(hwnd,NULL,FALSE);return 0;
        }
        unsigned tick=w->painted.tick; int bend=w->painted.bend,kind=ZWIN_VIEW;
        if(wp==VK_LEFT) tick=(tick+1024-8)%1024;
        else if(wp==VK_RIGHT) tick=(tick+8)%1024;
        else if(wp==VK_UP) {bend+=16;if(bend>256) bend=256;}
        else if(wp==VK_DOWN) {bend-=16;if(bend<-256) bend=-256;}
        else if(wp==VK_HOME) tick=0;
        else if(wp=='U') kind=ZWIN_UNDO;
        else if(wp=='R' && w->brush_mode) kind=ZWIN_REDO;
        else if(wp=='S' && w->brush_mode) kind=ZWIN_SAVE;
        else break;
        w->playing=0;
        (void)zwin_send(w,tick,bend,kind,0);
        (void)InvalidateRect(hwnd,NULL,FALSE);return 0;
    }
    case WM_LBUTTONDOWN: {
        int x=(int)(short)LOWORD(lp),y=(int)(short)HIWORD(lp);
        RECT r=w->image;
        if(w->brush_mode) {
            int col,row;
            ZwinStatus status=zwin_status(w);
            w->playing=0;
            if(w->stroke->started) return 0;
            if(w->painted_valid && status.state==ZWIN_READY &&
               zpub_meta_equal(w->painted,status.meta) &&
               zwin_grid(r,x,y,&col,&row) &&
               zst_begin(w->stroke,col,row,w->radius,UINT16_C(0x001f))) {
                w->stroke_meta=w->painted;w->stroke_box=r;
                (void)SetCapture(hwnd);
                if(GetCapture()!=hwnd)
                    zwin_cancel_stroke(hwnd,w,"Stroke canceled: capture unavailable.");
                else w->notice="Stroke recording; release to commit.";
            } else w->notice="Brush requires the latest verified painted frame.";
            (void)InvalidateRect(hwnd,NULL,FALSE);return 0;
        }
        if(w->painted_valid && x>=r.left && x<r.right && y>=r.top && y<r.bottom) {
            size_t col=(size_t)(x-r.left)*ZPT_SIDE/(size_t)(r.right-r.left);
            size_t row=(size_t)(y-r.top)*ZPT_SIDE/(size_t)(r.bottom-r.top);
            w->playing=0;
            (void)zwin_send(w,w->painted.tick,w->painted.bend,ZWIN_EDIT,row*ZPT_SIDE+col);
            (void)InvalidateRect(hwnd,NULL,FALSE);
        }
        return 0;
    }
    case WM_MOUSEMOVE:
        if(w->stroke && w->stroke->started) {
            int col,row,x=(int)(short)LOWORD(lp),y=(int)(short)HIWORD(lp);
            if(!zwin_grid(w->stroke_box,x,y,&col,&row))
                zwin_cancel_stroke(hwnd,w,"Stroke canceled: left the image.");
            else if(!zst_extend(w->stroke,col,row))
                zwin_cancel_stroke(hwnd,w,"Stroke canceled: 4096-word capacity exceeded.");
        }
        return 0;
    case WM_LBUTTONUP:
        if(w->stroke && w->stroke->started) {
            int col,row,x=(int)(short)LOWORD(lp),y=(int)(short)HIWORD(lp);
            if(!zwin_grid(w->stroke_box,x,y,&col,&row) ||
               !zst_extend(w->stroke,col,row)) {
                zwin_cancel_stroke(hwnd,w,"Stroke canceled: invalid endpoint or capacity.");
            } else {
                int ok=zwin_send_stroke(w);
                zwin_cancel_stroke(hwnd,w,ok?"Verifying complete stroke.":"Stroke rejected: stale frame.");
            }
        }
        return 0;
    case WM_CAPTURECHANGED:
        zwin_cancel_stroke(hwnd,w,"Stroke canceled: mouse capture lost.");return 0;
    case WM_CANCELMODE:
        zwin_cancel_stroke(hwnd,w,"Stroke canceled.");return 0;
    case WM_CLOSE:
        zwin_cancel_stroke(hwnd,w,"Stroke canceled.");
        (void)DestroyWindow(hwnd);return 0;
    case WM_DESTROY:
        (void)KillTimer(hwnd,1);
        (void)SetEvent(w->stop);
        PostQuitMessage(0);return 0;
    default:break;
    }
    return DefWindowProcW(hwnd,message,wp,lp);
}
static int run_zeta_preview(const char *path,int brush_mode,const char *save_dir,int restore_mode) {
    Zwin w={0};
    HANDLE worker=NULL;
    HWND hwnd=NULL;
    int rc=1;
    DWORD worker_rc=1;
    w.path=path;w.status.state=ZWIN_INIT;w.last_status=-1;
    w.brush_mode=brush_mode;w.radius=4;w.save_dir=save_dir;w.restore_mode=restore_mode;
    InitializeSRWLock(&w.gate);
    w.stop=CreateEventW(NULL,TRUE,FALSE,NULL);
    w.request=CreateEventW(NULL,FALSE,FALSE,NULL);
    if(!w.stop || !w.request) goto done;
    if(brush_mode) {
        w.brush=calloc(1,sizeof(*w.brush));w.stroke=calloc(1,sizeof(*w.stroke));
        if(!w.brush || !w.stroke) goto done;
    }
    for(unsigned i=0;i<ZPUB_SLOTS;++i) {
        w.display[i]=malloc(frame_bytes);
        if(!w.display[i]) goto done;
    }
    HINSTANCE instance=GetModuleHandleW(NULL);
    WNDCLASSW wc={0};
    wc.lpfnWndProc=zwin_proc;wc.hInstance=instance;
    wc.hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512));
    wc.lpszClassName=L"ZetaVerifiedStepPreview";
    if(!instance || !RegisterClassW(&wc)) goto done;
    RECT rect={0,0,768,600};
    if(!AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE)) goto done;
    hwnd=CreateWindowExW(0,wc.lpszClassName,
        brush_mode?L"Zeta - verified packed brush":L"Zeta - verified-step preview",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,
        rect.bottom-rect.top,NULL,NULL,instance,&w);
    if(!hwnd) goto done;
    worker=CreateThread(NULL,0,brush_mode?zwin_brush_producer:zwin_producer,&w,0,NULL);
    if(!worker) goto done;
    ShowWindow(hwnd,SW_SHOW);
    (void)UpdateWindow(hwnd);
    MSG msg;
    BOOL gm;
    while((gm=GetMessageW(&msg,NULL,0,0))>0) {
        (void)TranslateMessage(&msg);
        (void)DispatchMessageW(&msg);
    }
    if(gm>=0 && !w.ui_error) rc=0;
done:
    if(hwnd && IsWindow(hwnd)) (void)DestroyWindow(hwnd);
    if(w.stop) (void)SetEvent(w.stop);
    if(worker) {
        /* No freeing display/worker data until all device work retires.
         * A genuinely wedged driver is not silently terminated or reset. */
        if(WaitForSingleObject(worker,INFINITE)!=WAIT_OBJECT_0 ||
           !GetExitCodeThread(worker,&worker_rc) || worker_rc!=0) rc=1;
        (void)CloseHandle(worker);
    }
    if(w.request) (void)CloseHandle(w.request);
    if(w.stop) (void)CloseHandle(w.stop);
    for(unsigned i=0;i<ZPUB_SLOTS;++i) free(w.display[i]);
    free(w.stroke);free(w.brush);
    if(rc) fputs("VERIFIED_PREVIEW_FAILED\n",stderr);
    else puts("VERIFIED_PREVIEW_CLOSED (not a frame-budget or catalogue-admission pass)");
    return rc;
}
#endif
