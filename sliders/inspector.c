#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <wchar.h>
#include "inspector.h"
#include "inspector_geometry.h"
#include "inspector_model.h"
#include "inspector_paint.h"
#include "qft_live_controls.h"
#include "../logic/qft_base.h"
#include "../logic/zg_parameters.h"

enum { TRACK, TOGGLE, PARTS };
enum { ID_BASE=1000, ID_RAIL_LABEL=2800, ID_DIAL=3000, DIAL_COLUMNS=3, DIAL_KEY=40, DIAL_PITCH=44 };
enum { ID_PANEL=2600, ID_MARK=2700, ID_MARK_NOTICE=2701, ID_NEXT=2702, ID_RESEED=2703, ID_RESTART=2704, ID_RESET=2705, MARK_NOTICE_TIMER=74, FULLSCREEN_COMMAND=0x1f10 };
enum { ID_PREVIOUS=2706, ID_GO=2707, ID_TITLE=2708, ID_HINT=2709 };
static int order[KNOBS];
static const wchar_t *names[KNOBS]={
    L"Kick depth",L"Output phase",L"Dual colour gain",L"Linear kick gain",
    L"Quadratic kick gain",L"Hue rotation",L"Exposure",L"Loop frequency",L"Loop radius",L"Loop angle",L"Shear reversal",L"Phase twist",L"Seed bend",L"Squeeze",L"Pulse strength",
    L"Driver lag",L"Kick separation",L"Kick balance",L"Body count"
};
static const char *const source_names[KNOBS]={
    "depth","phase","dual_gain","linear_gain","quadratic_gain","hue","exposure",
    "frequency","radius","angle","shear_reversal","phase_twist","seed_bend","squeeze","pulse_strength",
    "driver_lag","kick_separation","kick_balance","body_count"
};
static const char *scroll_gesture="key";
static const wchar_t *class_name=L"QftSliderInspector";
static HWND main_window, controls[KNOBS][PARTS];
static HWND canvas_window,rail_labels[KNOBS];
static const InspectorCanvas *canvas;
static int rows;
static int frozen_panel(void) {
    return canvas && canvas->dial_ids;
}
static int runner_controls(void) {
    return canvas && canvas->base_count==1 && qft_base_has_runner_controls(canvas->base_ids[0]);
}
static int generator_controls(void) {
    return canvas && canvas->base_count==1 && qft_base_is_zeta_generator(canvas->base_ids[0]);
}
static double last_nonzero[KNOBS];
static const double compare_default[KNOBS]={
    [PHASE_TWIST]=QFT_QG_PHASE_TWIST_DEFAULT,[SEED_BEND]=QFT_QG_SEED_BEND_DEFAULT,[SQUEEZE]=QFT_QG_SQUEEZE_DEFAULT,
    [PULSE_STRENGTH]=QFT_QG_PULSE_DEFAULT
};
static int dial_count,selected_dial;
static HFONT dial_font;
static InspectorRail rails[KNOBS];
static UINT dpi=96;
static void (*fullscreen_changed)(HWND,int);
static struct {
    InspectorMarkCallback submit;
    HWND button,notice,next,reseed,restart,reset;
    unsigned batch_index;
    int64_t count;
} marking;
typedef struct {
    HWND previous,go,title,hint;
    int typing;
    unsigned number;
} GalleryControls;
static GalleryControls gallery;
static struct {
    int active,wide;
    HWND panel,prior_focus,dock_focus;
    WINDOWPLACEMENT placement;
    LONG_PTR style,exstyle;
} screen;
static struct {
    HWND track;
    int start_x,last_x,fine;
    double start_position, units_per_pixel;
} drag;

static int dip(int n) { return MulDiv(n,(int)dpi,96); }
static void place(HWND w,int x,int y,int width,int height) {
    MoveWindow(w,dip(x),dip(y),dip(width),dip(height),TRUE);
}
static HWND child(const wchar_t *type,const wchar_t *caption,DWORD style,int id) {
    return CreateWindowExW(0,type,caption,WS_CHILD|WS_VISIBLE|style,0,0,1,1,main_window,
        (HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}
static int dial_height(void) {
    int dial_rows=dial_count?((dial_count+DIAL_COLUMNS-1)/DIAL_COLUMNS)*DIAL_PITCH+8:0;
    return dial_rows+(marking.submit && !frozen_panel()?(canvas->jump?148:52):0);
}
static void set_dial_font(void) {
    HFONT font=CreateFontW(-dip(16),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
                           DEFAULT_PITCH,L"Segoe UI");
    if(dial_font) DeleteObject(dial_font);
    dial_font=font;
}
static void update_marking_position(unsigned index);

static unsigned dial_candidate(int index) {
    return canvas->dial_ids?canvas->dial_ids[index]:canvas->base_ids[index];
}

static void caption_dial(int index) {
    wchar_t caption[48];
    swprintf(caption,sizeof caption/sizeof *caption,
             selected_dial==index?L"Base %u, selected":L"Select base %u",
             canvas->dial_ids?(unsigned)index+1:dial_candidate(index));
    HWND key=GetDlgItem(main_window,ID_DIAL+index);
    SetWindowTextW(key,caption);
    InvalidateRect(key,NULL,FALSE);
}
static void set_dial_selection(int index) {
    int old=selected_dial;
    selected_dial=index;
    if(old>=0) caption_dial(old);
    caption_dial(index);
}

static void select_dial(int index) {
    if(index==selected_dial || !canvas->select_base(canvas_window,dial_candidate(index))) return;
    set_dial_selection(index);
    if(marking.submit && canvas->advance) update_marking_position((unsigned)index);
}
static void show_notice(const wchar_t *text,int persistent) {
    if(!screen.active || !screen.wide || !marking.notice) return;
    SetWindowTextW(marking.notice,text);
    RECT r;GetClientRect(main_window,&r);
    int width=min(r.right,dip(gallery.title?340:238)),height=min(r.bottom,dip(40));
    SetWindowPos(marking.notice,HWND_TOP,max(0,(int)r.right-width-dip(16)),dip(16),width,height,
                 SWP_NOACTIVATE|SWP_SHOWWINDOW);
    InvalidateRect(marking.notice,NULL,FALSE);
    if(persistent) KillTimer(main_window,MARK_NOTICE_TIMER);
    else SetTimer(main_window,MARK_NOTICE_TIMER,1800,NULL);
}
static void show_mark_count(int failed,int notify) {
    if(!marking.button) return;
    wchar_t caption[96];
    if(marking.count>=0)
        swprintf(caption,96,L"Mark \u00b7 %lld%ls",(long long)marking.count,failed?L" \u2014 Save failed":L"");
    else
        swprintf(caption,96,L"Mark \u2014 %ls",failed?L"Save failed":L"Count unavailable");
    SetWindowTextW(marking.button,caption);
    InvalidateRect(marking.button,NULL,FALSE);
    if(notify && !gallery.typing) show_notice(caption,0);
}
void qft_inspector_read_rails(InspectorMarkRail output[KNOBS]) {
    int compact=runner_controls();
    for(int row=0;row<(compact?KNOBS:rows);++row) {
        int i=compact?row:order[row];
        const InspectorRail *r=&rails[i];
        InspectorMarkRail *m=&output[i];
        m->value=r->regime.value;
        m->mode=r->regime.mode;
        m->octave=r->regime.octave;
        m->zero_band=r->zero_band;
        m->unit=inspector_parameter_unit(r);
        m->position=inspector_position(r);
        m->physical=inspector_physical_value(r);
        inspector_bounds(r,&m->band_left,&m->band_right);
    }
}
static void submit_mark(const char *source) {
    InspectorMark mark={0};
    QueryPerformanceCounter(&mark.entered);
    mark.source=source;
    qft_inspector_read_rails(mark.rails);
    if(marking.submit(canvas_window,&mark)<0) show_mark_count(1,1);
}
static void hide_mark_notice(void) {
    if(!marking.notice) return;
    KillTimer(main_window,MARK_NOTICE_TIMER);
    ShowWindow(marking.notice,SW_HIDE);
}
static int is_slider_control(int id,int part) {
    int offset=id-ID_BASE;
    return offset>=0 && offset/10<KNOBS && offset%10==part && controls[offset/10][part]!=NULL;
}
static void update_canvas(const InspectorEdit *edit) {
    if(!canvas_window) return;
    double values[KNOBS]={0};
    if(runner_controls()) for(int i=0;i<KNOBS;++i) values[i]=inspector_physical_value(&rails[i]);
    else for(int row=0;row<rows;++row) values[order[row]]=inspector_physical_value(&rails[order[row]]);
    canvas->update(canvas_window,values,edit);
}
static const wchar_t *rail_name(int i) {
    if (generator_controls() && (i==DEPTH || i==PHASE || i==LINEAR_GAIN || i==QUADRATIC_GAIN || i==DUAL_GAIN)) {
        static wchar_t labels[KNOBS][64];
        if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,knobs[i].name,-1,labels[i],64))
            return labels[i];
    }
    if (!runner_controls()) {
        if (i==QUADRATIC_GAIN && canvas && canvas->base_count==1 && canvas->base_ids[0]==QFT_BASE_N_BODY)
            return L"Trail light / 3D level";
        return names[i];
    }
    if (i==DEPTH) return L"Iterations";
    if (i==QUADRATIC_GAIN) return L"Coupling";
    if (i==TIME_FREQUENCY) return L"Playback speed";
    return names[i];
}

static void sync_row(int i) {
    InspectorRail *r=&rails[i];
    HWND *c=controls[i];
    int position=(int)(INSPECTOR_TICKS*inspector_position(r)+0.5);
    SendMessageW(c[TRACK],TBM_SETPOS,FALSE,position);
    InvalidateRect(c[TRACK],NULL,FALSE);
    if(rail_labels[i]) {
        wchar_t text[96];
        double value=inspector_physical_value(r);
        if(i==DEPTH && generator_controls()) swprintf(text,96,L"Depth  %u    D  \u00b7  9 / 16",(unsigned)value);
        else if(i==DEPTH || i==BODY_COUNT) swprintf(text,96,L"%ls  %u",rail_name(i),(unsigned)value);
        else if(generator_controls()) swprintf(text,96,L"%ls  %.5g%ls",rail_name(i),value,i==TIME_FREQUENCY?L" Hz":L"");
        else swprintf(text,96,L"%ls  %.2f%ls",rail_name(i),value,i==TIME_FREQUENCY?L"\u00d7":L"");
        SetWindowTextW(rail_labels[i],text);
    }
}
/* Show the actual value at the last paint without moving the editor
   handle or feeding the animated value back into a later frame. */
void qft_inspector_generator_frame(unsigned id,double phase,double ratio,double shape,double extent,double u,double v) {
    if(!generator_controls() || canvas->base_ids[0]!=id || screen.wide) return;
    ZgParameters center={phase,ratio,shape,extent};
    ZgParameters actual=zg_evolve(id,center,u,v);
    int which[]={PHASE,LINEAR_GAIN,QUADRATIC_GAIN,DUAL_GAIN};
    double base[]={phase,ratio,shape,extent};
    double live[]={actual.phase,actual.ratio,actual.shape,actual.extent};
    for(unsigned j=0;j<4;j++) {
        int i=which[j];
        if(!rail_labels[i] || inspector_physical_value(&rails[i])!=base[j])continue;
        wchar_t label[96],old[96];
        if(u==0. && v==0.) swprintf(label,96,L"%ls  %.5g",rail_name(i),base[j]);
        else swprintf(label,96,L"%ls  %.5g  \u2192  %.5g",rail_name(i),base[j],live[j]);
        GetWindowTextW(rail_labels[i],old,96);
        if(wcscmp(old,label))SetWindowTextW(rail_labels[i],label);
    }
}
void qft_inspector_reset_rails(void) {
    for(int i=0;i<KNOBS;++i) {
        last_nonzero[i]=knobs[i].value;
        if(runner_controls()) inspector_init(&rails[i],i);
    }
    for(int row=0;row<rows;++row) {
        int i=order[row];
        /* Keep the chosen depth while browsing the 100 presets. */
        if(!gallery.title || i!=DEPTH) inspector_init(&rails[i],i);
        if(generator_controls()) SetWindowTextW(controls[i][TRACK],rail_name(i));
        sync_row(i);
        InvalidateRect(controls[i][TOGGLE],NULL,FALSE);
    }
    update_canvas(NULL);
}
/* One update for the whole geometry. Keep the view, palette, loop and rail modes. */
static void reset_generator(void) {
    static const int geometry[]={DEPTH,PHASE,LINEAR_GAIN,QUADRATIC_GAIN,DUAL_GAIN};
    if(!generator_controls()) return;
    if(drag.track && GetCapture()==drag.track) ReleaseCapture();
    for(unsigned j=0;j<sizeof geometry/sizeof geometry[0];++j) {
        int i=geometry[j];
        QftRegimeMode mode=rails[i].regime.mode;
        inspector_init(&rails[i],i);
        inspector_set_mode(&rails[i],mode);
        sync_row(i);
        InvalidateRect(controls[i][TOGGLE],NULL,FALSE);
    }
    update_canvas(NULL);
}
static InspectorEdit begin_edit(int knob,const char *gesture) {
    InspectorEdit edit={0};
    if(canvas_window) {
        QueryPerformanceCounter(&edit.entered);
        edit.source=source_names[knob];
        edit.gesture=gesture;
        edit.before_linear=rails[knob].regime.mode==QFT_LINEAR;
        edit.before_unit=inspector_parameter_unit(&rails[knob]);
        edit.before_physical=inspector_physical_value(&rails[knob]);
    }
    return edit;
}
static void finish_edit(int knob,InspectorEdit *edit) {
    if(compare_default[knob]!=0. && rails[knob].regime.value!=0.) last_nonzero[knob]=rails[knob].regime.value;
    sync_row(knob);
    if(canvas_window) {
        edit->after_linear=rails[knob].regime.mode==QFT_LINEAR;
        edit->after_unit=inspector_parameter_unit(&rails[knob]);
        edit->after_physical=inspector_physical_value(&rails[knob]);
        update_canvas(edit);
    }
}
static void edit_position(int knob,double position,const char *gesture) {
    InspectorEdit edit=begin_edit(knob,gesture);
    inspector_drag(&rails[knob],position);
    finish_edit(knob,&edit);
}
static void draw_track(HWND track,HDC dc,int knob) {
    RECT bounds,channel;
    GetClientRect(track,&bounds);
    SendMessageW(track,TBM_GETCHANNELRECT,0,(LPARAM)&channel);
    int span=channel.right-channel.left-1;
    int center=channel.left+(int)(span*inspector_position(&rails[knob])+0.5);
    int focus=GetFocus()==track && !(SendMessageW(track,WM_QUERYUISTATE,0,0)&UISF_HIDEFOCUS);
    inspector_paint_track(dc,bounds,channel.left,channel.right-1,center,dpi,focus,drag.track==track);
}
static void move_drag(int knob,int x) {
    if(x==drag.last_x) return;
    drag.last_x=x;
    edit_position(knob,drag.start_position+(x-drag.start_x)*drag.units_per_pixel,
                  drag.fine?"fine_drag":"drag");
}
static LRESULT CALLBACK track_input(HWND track,UINT msg,WPARAM wp,LPARAM lp,
                                    UINT_PTR subclass,DWORD_PTR data) {
    int knob=(int)data;
    switch(msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(track,&ps);
        draw_track(track,dc,knob);
        EndPaint(track,&ps);
        return 0;
    }
    case WM_PRINTCLIENT:
        draw_track(track,(HDC)wp,knob);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_SETFOCUS:
    case WM_KILLFOCUS:
    case WM_UPDATEUISTATE: {
        LRESULT result=DefSubclassProc(track,msg,wp,lp);
        InvalidateRect(track,NULL,FALSE);
        return result;
    }
    case WM_LBUTTONDOWN: {
        RECT channel;
        SendMessageW(track,TBM_GETCHANNELRECT,0,(LPARAM)&channel);
        int x=GET_X_LPARAM(lp),span=channel.right-channel.left-1;
        if(span<=0) break;
        SetFocus(track);
        SetCapture(track);
        drag.track=track;
        int center=channel.left+(int)(span*inspector_position(&rails[knob])+0.5);
        if(!(wp&MK_SHIFT) && (x<center-dip(10) || x>center+dip(10))) {
            edit_position(knob,(double)(x-channel.left)/span,"jump");
        }
        drag.start_x=drag.last_x=x;
        drag.fine=(wp&MK_SHIFT)!=0;
        drag.start_position=inspector_position(&rails[knob]);
        drag.units_per_pixel=drag.fine?(96.0/dpi)/INSPECTOR_TICKS:1.0/span;
        InvalidateRect(track,NULL,FALSE);
        return 0;
    }
    case WM_MOUSEMOVE:
        if(drag.track==track && GetCapture()==track) {
            move_drag(knob,GET_X_LPARAM(lp));
            return 0;
        }
        break;
    case WM_LBUTTONUP:
        if(drag.track==track) {
            move_drag(knob,GET_X_LPARAM(lp));
            ReleaseCapture();
            return 0;
        }
        break;
    case WM_CANCELMODE:
        if(drag.track==track && GetCapture()==track) ReleaseCapture();
        break;
    case WM_CAPTURECHANGED:
        if(drag.track==track) {
            drag.track=NULL;
            InvalidateRect(track,NULL,FALSE);
        }
        break;
    case WM_MOUSEWHEEL: {
        const char *previous=scroll_gesture;
        scroll_gesture="wheel";
        LRESULT result=DefSubclassProc(track,msg,wp,lp);
        scroll_gesture=previous;
        return result;
    }
    case WM_NCDESTROY:
        RemoveWindowSubclass(track,track_input,subclass);
        break;
    }
    return DefSubclassProc(track,msg,wp,lp);
}
static void gallery_caption(void) {
    if(!gallery.title) return;
    wchar_t text[96];
    if(gallery.typing) {
        if(!gallery.number) swprintf(text,96,L"Go to candidate 1\u2013%u",canvas->batch_size);
        else if(gallery.number>canvas->batch_size)
            swprintf(text,96,L"%u is outside 1\u2013%u",gallery.number,canvas->batch_size);
        else swprintf(text,96,L"Go to %u  \u00b7  Enter to open",gallery.number);
    } else {
        swprintf(text,96,L"%u/%u  \u00b7  %ls",marking.batch_index+1,canvas->batch_size,
                 canvas->item_name(canvas->base_ids[0]));
    }
    SetWindowTextW(gallery.title,text);
    SetWindowTextW(gallery.hint,gallery.typing?L"Enter to open   \u00b7   Esc to cancel":
                                               L"PgUp / PgDn   \u00b7   G + number + Enter");
    SetWindowTextW(gallery.go,gallery.typing?L"Open":L"Go to (G)");
    EnableWindow(gallery.previous,marking.batch_index>0);
    InvalidateRect(gallery.go,NULL,FALSE);
    show_notice(text,gallery.typing);
}
static void caption_next(void) {
    wchar_t text[64];
    unsigned position=marking.batch_index+1;
    swprintf(text,64,L"%ls \u00b7 %u/%u",position==canvas->batch_size?L"Finish":L"Next",position,canvas->batch_size);
    SetWindowTextW(marking.next,text);
    InvalidateRect(marking.next,NULL,FALSE);
}
static void update_marking_position(unsigned index) {
    marking.batch_index=index;
    gallery.typing=0;
    if(marking.next) caption_next();
    hide_mark_notice();
    gallery_caption();
    marking.count=marking.submit(canvas_window,NULL);
    show_mark_count(0,0);
}

static void advance_review(HWND window) {
    unsigned next=marking.batch_index+1;
    if(!canvas->advance(canvas_window,next)) return;
    if(next==canvas->batch_size) DestroyWindow(window);
    else {
        if(frozen_panel()) set_dial_selection((int)next);
        update_marking_position(next);
    }
}

static void gallery_jump(unsigned index) {
    gallery.typing=0;
    if(index!=marking.batch_index && index<canvas->batch_size && canvas->jump(canvas_window,index))
        update_marking_position(index);
    else gallery_caption();
}

static void gallery_go(void) {
    if(!gallery.typing) {
        gallery.number=0;
        gallery.typing=1;
    } else if(gallery.number && gallery.number<=canvas->batch_size) {
        gallery_jump(gallery.number-1);
        return;
    } else gallery.number=0;
    gallery_caption();
}

/* Consume the digits before the preview can treat 1, 2 and 3 as view shortcuts. */
static int gallery_key(WPARAM key,int repeated) {
    if(!gallery.title || GetKeyState(VK_CONTROL)<0 || GetKeyState(VK_MENU)<0) return 0;
    if(key==VK_PRIOR || key==VK_NEXT) {
        if(!repeated) {
            if(key==VK_PRIOR && marking.batch_index) gallery_jump(marking.batch_index-1);
            else if(key==VK_NEXT && marking.batch_index+1<canvas->batch_size) advance_review(main_window);
        }
        return 1;
    }
    if(key=='G') {
        if(!repeated && !gallery.typing) gallery_go();
        return 1;
    }
    if(!gallery.typing) return 0;
    if(repeated) return 1;
    if(key==VK_RETURN) {gallery_go();return 1;}
    if(key==VK_ESCAPE) gallery.typing=0;
    else if(key==VK_BACK) gallery.number/=10;
    else {
        if(key>=VK_NUMPAD0 && key<=VK_NUMPAD9) key=key-VK_NUMPAD0+'0';
        if(key<'0' || key>'9') return 1;
        if(gallery.number<100) gallery.number=10*gallery.number+(unsigned)(key-'0');
    }
    gallery_caption();
    return 1;
}

static int continuous_time(void) {
    return canvas && canvas->transport && canvas->base_count==1 && qft_base_has_linear_time(canvas->base_ids[0]);
}

static int create_controls(void) {
    if(dial_count || marking.submit) set_dial_font();
    if(marking.submit && !frozen_panel()) {
        marking.button=child(L"BUTTON",L"Mark",WS_TABSTOP|BS_OWNERDRAW,ID_MARK);
        marking.notice=CreateWindowExW(WS_EX_TRANSPARENT,L"STATIC",L"",WS_CHILD|SS_OWNERDRAW,0,0,1,1,
                      main_window,(HMENU)(INT_PTR)ID_MARK_NOTICE,GetModuleHandleW(NULL),NULL);
        if(!marking.button || !marking.notice) return 0;
        if(canvas->reseed) {
            marking.reseed=child(L"BUTTON",L"Reseed",WS_TABSTOP|BS_OWNERDRAW,ID_RESEED);
            if(!marking.reseed) return 0;
        }
        if(generator_controls()) {
            marking.reset=child(L"BUTTON",L"Reset (R)",WS_TABSTOP|BS_OWNERDRAW,ID_RESET);
            if(!marking.reset) return 0;
        }
        if(continuous_time()) {
            marking.restart=child(L"BUTTON",L"Restart",WS_TABSTOP|BS_OWNERDRAW,ID_RESTART);
            if(!marking.restart) return 0;
        }
        if(canvas->advance && canvas->batch_size) {
            marking.next=child(L"BUTTON",L"Next",WS_TABSTOP|BS_OWNERDRAW,ID_NEXT);
            if(!marking.next) return 0;
            caption_next();
        }
        if(canvas->jump) {
            gallery.previous=child(L"BUTTON",L"Previous",WS_TABSTOP|BS_OWNERDRAW,ID_PREVIOUS);
            gallery.go=child(L"BUTTON",L"Go to (G)",WS_TABSTOP|BS_OWNERDRAW,ID_GO);
            gallery.title=child(L"STATIC",L"",SS_CENTER|SS_NOPREFIX,ID_TITLE);
            gallery.hint=child(L"STATIC",L"",SS_CENTER|SS_NOPREFIX,ID_HINT);
            if(!gallery.previous || !gallery.go || !gallery.title || !gallery.hint) return 0;
            SendMessageW(gallery.title,WM_SETFONT,(WPARAM)dial_font,FALSE);
            SendMessageW(gallery.hint,WM_SETFONT,(WPARAM)dial_font,FALSE);
            gallery_caption();
        }
    }
    for(int n=0;n<dial_count;++n) {
        if(!child(L"BUTTON",L"",WS_TABSTOP|BS_OWNERDRAW,ID_DIAL+n)) return 0;
        caption_dial(n);
    }
    for(int n=0;n<rows;++n) {
        int i=order[n],base=ID_BASE+10*i;
        inspector_init(&rails[i],i);
        HWND *c=controls[i];
        c[TRACK]=child(TRACKBAR_CLASSW,rail_name(i),WS_TABSTOP|TBS_HORZ|TBS_NOTICKS,base+TRACK);
        int gravity_level=i==QUADRATIC_GAIN && canvas && canvas->base_count==1 && canvas->base_ids[0]==QFT_BASE_N_BODY;
        if((runner_controls() && !frozen_panel()) || i==BODY_COUNT || gravity_level || generator_controls()) {
            rail_labels[i]=child(L"STATIC",L"",SS_LEFT|SS_NOPREFIX,ID_RAIL_LABEL+i);
            if(!rail_labels[i]) return 0;
            SendMessageW(rail_labels[i],WM_SETFONT,(WPARAM)dial_font,FALSE);
        }
        c[TOGGLE]=child(L"BUTTON",L"",WS_TABSTOP|BS_OWNERDRAW,base+TOGGLE);
        for(int j=0;j<PARTS;++j) if(!c[j]) return 0;
        if(!SetWindowSubclass(c[TRACK],track_input,1,(DWORD_PTR)i)) return 0;
        SendMessageW(c[TRACK],TBM_SETRANGEMAX,FALSE,INSPECTOR_TICKS);
        SendMessageW(c[TRACK],TBM_SETLINESIZE,0,1);
        SendMessageW(c[TRACK],TBM_SETPAGESIZE,0,INSPECTOR_TICKS/64);
        sync_row(i);
    }
    return 1;
}
static void layout(void) {
    RECT r; GetClientRect(main_window,&r);
    int w=MulDiv(r.right,96,(int)dpi),h=MulDiv(r.bottom,96,(int)dpi);
    int group_gap=canvas?12:0;
    int pad=dial_height();
    int generators=generator_controls();
    int pitch=max(1,min((runner_controls() && !frozen_panel()) || generators?66:52,(h-pad-24-group_gap)/rows));
    int first_center=pad+(h-pad-group_gap-pitch*(rows-1))/2;
    int controls_left=0,controls_right=w;
    if(screen.active) {
        if(screen.wide) {
            SetWindowPos(canvas_window,HWND_BOTTOM,0,0,r.right,r.bottom,SWP_NOACTIVATE);
            return;
        }
        int side=inspector_docked_side(r.right,r.bottom,dpi);
        SetWindowPos(screen.panel,HWND_BOTTOM,side,0,r.right-side,r.bottom,SWP_NOACTIVATE);
        SetWindowPos(canvas_window,HWND_BOTTOM,0,(r.bottom-side)/2,side,side,SWP_NOACTIVATE);
        int panel_left=MulDiv(side,96,(int)dpi);
        int width=min(512,w-panel_left);
        controls_left=panel_left+(w-panel_left-width)/2;
        controls_right=controls_left+width;
    } else if(canvas_window) {
        int side=max(1,min(h-36,w-max(250,w/3)-44));
        place(canvas_window,18,(h-side)/2,side,side);
        controls_left=side+24;
    }
    int control_width=controls_right-controls_left;
    if(gallery.title) {
        int width=min(456,max(1,control_width-16));
        int x=controls_left+(control_width-width)/2,y=max(0,first_center-pitch/2-pad);
        int half=max(1,(width-8)/2),third=max(1,(width-16)/3);
        place(gallery.title,x,y,width,24);
        place(gallery.previous,x,y+28,half,36);
        place(marking.next,x+half+8,y+28,half,36);
        place(marking.button,x,y+72,third,36);
        place(marking.reset,x+third+8,y+72,third,36);
        place(gallery.go,x+2*(third+8),y+72,third,36);
        place(gallery.hint,controls_left,y+116,control_width,24);
    } else if(marking.button) {
        int width=min(marking.restart?512:(marking.reseed || marking.reset)?456:marking.next?336:224,max(1,control_width-16));
        int x=controls_left+(control_width-width)/2,y=max(0,first_center-pitch/2-pad);
        int count=1+(marking.next!=NULL)+(marking.reseed!=NULL)+(marking.restart!=NULL)+(marking.reset!=NULL);
        int key=max(1,(width-8*(count-1))/count);
        place(marking.button,x,y,key,36);
        if(marking.reseed) {x+=key+8;place(marking.reseed,x,y,key,36);}
        if(marking.restart) {x+=key+8;place(marking.restart,x,y,key,36);}
        if(marking.reset) {x+=key+8;place(marking.reset,x,y,key,36);}
        if(marking.next) place(marking.next,x+key+8,y,key,36);
    }
    if(dial_count) {
        int cols=min(DIAL_COLUMNS,dial_count);
        int gap=DIAL_PITCH-DIAL_KEY;
        int key=max(1,min(DIAL_KEY,(control_width-(cols-1)*gap)/cols));
        int width=cols*key+(cols-1)*gap;
        int x=controls_left+(control_width-width)/2;
        int y=max(0,first_center-pitch/2-pad);
        if(marking.button) y+=52;
        for(int n=0;n<dial_count;++n)
            place(GetDlgItem(main_window,ID_DIAL+n),x+(n%DIAL_COLUMNS)*(key+gap),
                  y+(n/DIAL_COLUMNS)*DIAL_PITCH,key,key);
    }
    int margin=min(24,control_width/8),gap=min(16,control_width/12);
    int toggle_width=min(48,max(1,control_width/3)),toggle_x=controls_right-margin-toggle_width;
    int rail_x=controls_left+margin,row_height=frozen_panel() && !screen.active?32:min(32,pitch);
    /* Keep generator values visible in compact windows as well as the fullscreen dock. */
    int label_height=generators?min(22,max(1,pitch-12)):22;
    if(generators) row_height=max(1,min(row_height,pitch-label_height));
    for(int n=0;n<rows;++n) {
        int i=order[n];
        int time_group=frozen_panel()?n>=FIELD_KNOBS:i>=TIME_FREQUENCY && i<=TIME_ANGLE;
        int y=first_center+n*pitch+(time_group?group_gap:0)+(generators?label_height/2:0);
        place(controls[i][TRACK],rail_x,y-row_height/2,max(1,toggle_x-gap-rail_x),row_height);
        place(controls[i][TOGGLE],toggle_x,y-row_height/2,toggle_width,row_height);
        if(rail_labels[i]) place(rail_labels[i],rail_x,y-row_height/2-label_height,
                                 max(1,toggle_x-rail_x+(generators?toggle_width:0)),label_height);
    }
}
static void controls_visible(int visible) {
    int show=visible?SW_SHOWNA:SW_HIDE;
    if(marking.button) ShowWindow(marking.button,show);
    if(marking.next) ShowWindow(marking.next,show);
    if(marking.reseed) ShowWindow(marking.reseed,show);
    if(marking.restart) ShowWindow(marking.restart,show);
    if(marking.reset) ShowWindow(marking.reset,show);
    if(gallery.title) {
        ShowWindow(gallery.previous,show);
        ShowWindow(gallery.go,show);
        ShowWindow(gallery.title,show);
        ShowWindow(gallery.hint,show);
    }
    for(int i=0;i<dial_count;++i) ShowWindow(GetDlgItem(main_window,ID_DIAL+i),show);
    for(int i=0;i<rows;++i) {
        int knob=order[i];
        for(int j=0;j<PARTS;++j) ShowWindow(controls[knob][j],show);
        if(rail_labels[knob]) ShowWindow(rail_labels[knob],show);
    }
}
static void toggle_fullscreen_dock(void) {
    if(GetCapture()) return;
    hide_mark_notice();
    screen.wide=!screen.wide;
    if(screen.wide) {
        screen.dock_focus=GetFocus();
        SetFocus(canvas_window);
        controls_visible(0);
        ShowWindow(screen.panel,SW_HIDE);
    }
    layout();
    if(!screen.wide) {
        ShowWindow(screen.panel,SW_SHOWNA);
        controls_visible(1);
        if(IsChild(main_window,screen.dock_focus)) SetFocus(screen.dock_focus);
    }
}
static void fit_monitor(HMONITOR monitor) {
    MONITORINFO info={.cbSize=sizeof(info)};
    if(GetMonitorInfoW(monitor,&info)) {
        RECT m=info.rcMonitor;
        SetWindowPos(main_window,NULL,m.left,m.top,m.right-m.left,m.bottom-m.top,
                     SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
    }
}
static void set_fullscreen(int enabled) {
    if(!fullscreen_changed || !canvas_window || screen.active==enabled) return;
    HWND captor=GetCapture();
    if(captor && IsChild(main_window,captor)) SendMessageW(captor,WM_CANCELMODE,0,0);
    if(enabled) {
        screen.placement.length=sizeof screen.placement;
        if(!GetWindowPlacement(main_window,&screen.placement)) return;
        HMONITOR monitor=MonitorFromWindow(main_window,MONITOR_DEFAULTTONEAREST);
        screen.prior_focus=GetFocus();
        screen.style=GetWindowLongPtrW(main_window,GWL_STYLE);
        screen.exstyle=GetWindowLongPtrW(main_window,GWL_EXSTYLE);
        screen.active=1;screen.wide=0;
        SetWindowLongPtrW(main_window,GWL_STYLE,
            (screen.style & ~(LONG_PTR)(WS_OVERLAPPEDWINDOW|WS_MAXIMIZE|WS_MINIMIZE))|WS_POPUP);
        SetWindowLongPtrW(main_window,GWL_EXSTYLE,
            screen.exstyle & ~(LONG_PTR)(WS_EX_DLGMODALFRAME|WS_EX_WINDOWEDGE|WS_EX_CLIENTEDGE|WS_EX_STATICEDGE));
        fit_monitor(monitor);
        layout();
        ShowWindow(screen.panel,SW_SHOWNA);
    } else {
        hide_mark_notice();
        screen.active=screen.wide=0;
        ShowWindow(screen.panel,SW_HIDE);
        SetWindowLongPtrW(main_window,GWL_STYLE,screen.style);
        SetWindowLongPtrW(main_window,GWL_EXSTYLE,screen.exstyle);
        SetWindowPlacement(main_window,&screen.placement);
        SetWindowPos(main_window,NULL,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|
                     SWP_NOOWNERZORDER|SWP_NOACTIVATE|SWP_FRAMECHANGED);
        layout();
        controls_visible(1);
        if(IsWindow(screen.prior_focus) && IsChild(main_window,screen.prior_focus))
            SetFocus(screen.prior_focus);
        else SetFocus(canvas_window);
    }
    fullscreen_changed(canvas_window,enabled);
}
static int inspector_key(WPARAM key,LPARAM flags) {
    int repeated=(flags & ((LPARAM)1<<30))!=0;
    if(gallery_key(key,repeated)) return 1;
    if(marking.button && repeated && (GetFocus()==marking.button || (marking.next && GetFocus()==marking.next) ||
       (marking.reseed && GetFocus()==marking.reseed) || (marking.restart && GetFocus()==marking.restart) ||
       (marking.reset && GetFocus()==marking.reset) ||
       (gallery.title && (GetFocus()==gallery.go || GetFocus()==gallery.previous))) &&
       (key==VK_SPACE || key==VK_RETURN)) return 1;
    if(marking.submit && key=='M' && GetKeyState(VK_CONTROL)>=0 && GetKeyState(VK_MENU)>=0) {
        if(!repeated) submit_mark("key");
        return 1;
    }
    if(frozen_panel() && marking.submit && canvas->advance && key=='N' &&
       GetKeyState(VK_CONTROL)>=0 && GetKeyState(VK_MENU)>=0) {
        if(!repeated) advance_review(main_window);
        return 1;
    }
    if((marking.restart || (frozen_panel() && continuous_time())) && key==VK_HOME &&
       GetKeyState(VK_CONTROL)>=0 && GetKeyState(VK_MENU)>=0) {
        if(!repeated) canvas->transport(canvas_window,1);
        return 1;
    }
    if(marking.reset && key=='D' && GetKeyState(VK_CONTROL)>=0 && GetKeyState(VK_MENU)>=0) {
        if(!repeated) {
            InspectorEdit edit=begin_edit(DEPTH,"depth");
            QftRegimeMode mode=rails[DEPTH].regime.mode;
            double target=inspector_physical_value(&rails[DEPTH])==knobs[DEPTH].hi?9.:knobs[DEPTH].hi;
            qft_regime_init(&rails[DEPTH].regime,target);
            rails[DEPTH].zero_band=0;
            inspector_set_mode(&rails[DEPTH],mode);
            finish_edit(DEPTH,&edit);
        }
        return 1;
    }
    if(marking.reset && key=='R' && GetKeyState(VK_CONTROL)>=0 && GetKeyState(VK_MENU)>=0) {
        if(!repeated) reset_generator();
        return 1;
    }
    if(marking.reseed && key=='R' && GetKeyState(VK_CONTROL)>=0 && GetKeyState(VK_MENU)>=0) {
        if(!repeated) canvas->reseed(canvas_window);
        return 1;
    }
    int compare_knob=key=='T'?PHASE_TWIST:key=='A'?SEED_BEND:key=='S'?SQUEEZE:key=='P'?PULSE_STRENGTH:-1;
    if(compare_knob>=0 && controls[compare_knob][TRACK] && GetKeyState(VK_CONTROL)>=0 && GetKeyState(VK_MENU)>=0) {
        if(!repeated) {
            InspectorRail *rail=&rails[compare_knob];
            InspectorEdit edit=begin_edit(compare_knob,"compare");
            double *last=&last_nonzero[compare_knob];
            double initial=compare_default[compare_knob];
            double value=0.;
            if(rail->regime.value!=0.) *last=rail->regime.value;
            else value=*last!=0.?*last:initial;
            QftRegime next;
            qft_regime_init(&next,value);
            next.mode=rail->regime.mode;
            if(inspector_restore(rail,compare_knob,&next,value==0. && next.mode==QFT_LINEAR)) {
                InvalidateRect(controls[compare_knob][TOGGLE],NULL,FALSE);
                finish_edit(compare_knob,&edit);
            }
        }
        return 1;
    }
    if(!fullscreen_changed) return 0;
    if(key==VK_F11 || (key==VK_ESCAPE && screen.active)) {
        if(!repeated) set_fullscreen(!screen.active);
        return 1;
    }
    if(screen.active && key==VK_TAB && GetKeyState(VK_CONTROL)<0) {
        if(!repeated) toggle_fullscreen_dock();
        return 1;
    }
    return 0;
}
static LRESULT CALLBACK screen_input(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data;
    if(msg==WM_KEYDOWN && inspector_key(wp,lp)) return 0;
    if(w==marking.notice && msg==WM_NCHITTEST) return HTTRANSPARENT;
    if(w==screen.panel) {
        if(msg==WM_NCHITTEST) return HTCLIENT;
        if(msg==WM_ERASEBKGND) return 1;
        if(msg==WM_PAINT) {
            PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);
            RECT r;GetClientRect(w,&r);
            SetDCBrushColor(dc,QFT_PANEL_COLOR);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
            EndPaint(w,&ps);return 0;
        }
    }
    if(msg==WM_NCDESTROY) RemoveWindowSubclass(w,screen_input,id);
    return DefSubclassProc(w,msg,wp,lp);
}
static BOOL CALLBACK add_screen_input(HWND w,LPARAM ok) {
    if(SetWindowSubclass(w,screen_input,2,0)) return TRUE;
    *(int *)ok=0;return FALSE;
}
static void paint_button(const DRAWITEMSTRUCT *d) {
    int i=((int)d->CtlID-ID_BASE)/10;
    int focus=(d->itemState&ODS_FOCUS) && !(d->itemState&ODS_NOFOCUSRECT);
    inspector_paint_switch(d->hDC,d->rcItem,dpi,rails[i].regime.mode==QFT_LINEAR,
                           focus,(d->itemState&ODS_SELECTED)!=0);
}
static void paint_mark(const DRAWITEMSTRUCT *d) {
    HDC dc=d->hDC;
    RECT r=d->rcItem;
    int saved=SaveDC(dc);
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SelectObject(dc,GetStockObject(DC_PEN));
    SetDCBrushColor(dc,QFT_PANEL_COLOR);
    FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
    int focused=(d->itemState&ODS_FOCUS) && !(d->itemState&ODS_NOFOCUSRECT);
    SetDCPenColor(dc,focused?RGB(161,187,209):RGB(82,91,102));
    SetDCBrushColor(dc,(d->itemState&ODS_SELECTED)?RGB(53,61,71):RGB(42,48,56));
    RoundRect(dc,r.left,r.top,r.right,r.bottom,dip(12),dip(12));
    SelectObject(dc,dial_font?(HGDIOBJ)dial_font:GetStockObject(DEFAULT_GUI_FONT));
    SetTextColor(dc,(d->itemState&ODS_DISABLED)?RGB(140,148,159):RGB(233,237,241));SetBkMode(dc,TRANSPARENT);
    wchar_t text[96];GetWindowTextW(d->hwndItem,text,96);
    DrawTextW(dc,text,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX|DT_END_ELLIPSIS);
    RestoreDC(dc,saved);
}
static LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        main_window=w;dpi=GetDpiForWindow(w);
        if(!create_controls()) return -1;
        if(canvas) {
            canvas_window=canvas->create(w);
            if(!canvas_window) return -1;
            if(fullscreen_changed) {
                screen.panel=CreateWindowExW(0,L"STATIC",L"Fullscreen controls",WS_CHILD|WS_CLIPSIBLINGS,
                    0,0,1,1,w,(HMENU)(INT_PTR)ID_PANEL,GetModuleHandleW(NULL),NULL);
                if(!screen.panel) return -1;
                SetWindowLongPtrW(canvas_window,GWL_STYLE,
                    GetWindowLongPtrW(canvas_window,GWL_STYLE)|WS_CLIPSIBLINGS);
                HMENU menu=GetSystemMenu(w,FALSE);
                AppendMenuW(menu,MF_SEPARATOR,0,NULL);
                AppendMenuW(menu,MF_STRING,FULLSCREEN_COMMAND,L"Full screen\tF11");
            }
            if(fullscreen_changed || marking.submit) {
                int ok=1;
                EnumChildWindows(w,add_screen_input,(LPARAM)&ok);
                if(!ok) return -1;
            }
            if(dial_count) select_dial(0);
            if(marking.submit) {
                if(canvas->base_count && !canvas->select_base(canvas_window,canvas->base_ids[0])) return -1;
                marking.count=marking.submit(canvas_window,NULL);
                show_mark_count(0,0);
            }
            update_canvas(NULL);
        }
        return 0;
    case WM_GETMINMAXINFO:{
        MINMAXINFO *m=(MINMAXINFO*)lp;
        m->ptMinTrackSize=screen.active?(POINT){1,1}:
            (POINT){dip(canvas?640:480),dip(canvas?(generator_controls()?482:402)+dial_height():318)};
        return 0;
    }
    case WM_DPICHANGED:{
        dpi=HIWORD(wp);RECT *r=(RECT*)lp;
        if(dial_count || marking.submit) set_dial_font();
        if(generator_controls()) {
            for(int i=0;i<rows;++i) SendMessageW(rail_labels[order[i]],WM_SETFONT,(WPARAM)dial_font,TRUE);
            if(gallery.title) {
                SendMessageW(gallery.title,WM_SETFONT,(WPARAM)dial_font,TRUE);
                SendMessageW(gallery.hint,WM_SETFONT,(WPARAM)dial_font,TRUE);
            }
        }
        if(screen.active) fit_monitor(MonitorFromRect(r,MONITOR_DEFAULTTONEAREST));
        else SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        layout();return 0;
    }
    case WM_DISPLAYCHANGE:
        if(screen.active) {fit_monitor(MonitorFromWindow(w,MONITOR_DEFAULTTONEAREST));return 0;}
        break;
    case WM_SYSCOMMAND:
        if((wp&0xfff0)==FULLSCREEN_COMMAND && fullscreen_changed) {set_fullscreen(!screen.active);return 0;}
        break;
    case WM_KEYDOWN:
        if(inspector_key(wp,lp)) return 0;
        break;
    case INSPECTOR_MARK_RESULT:
        if(marking.submit && canvas_window && (!lp || (unsigned)lp==canvas->base_ids[0])) {
            int64_t count=marking.submit(canvas_window,NULL);
            if(count>=0) marking.count=count;
            show_mark_count(!wp || count<0,1);
        }
        return 0;
    case WM_TIMER:
        if(wp==MARK_NOTICE_TIMER && marking.notice) {hide_mark_notice();return 0;}
        break;
    case WM_SIZE:
        if(wp!=SIZE_MINIMIZED && controls[order[rows-1]][TOGGLE]) layout();
        if(canvas_window) canvas->visible(canvas_window,wp!=SIZE_MINIMIZED && IsWindowVisible(w));
        return 0;
    case WM_SHOWWINDOW:
        if(canvas_window) canvas->visible(canvas_window,wp && !IsIconic(w));
        break;
    case WM_CTLCOLORSTATIC:
        if((HWND)lp==gallery.title || (HWND)lp==gallery.hint ||
           (GetDlgCtrlID((HWND)lp)>=ID_RAIL_LABEL && GetDlgCtrlID((HWND)lp)<ID_RAIL_LABEL+KNOBS)) {
            HDC dc=(HDC)wp;
            SetTextColor(dc,RGB(230,235,240));
            SetBkMode(dc,TRANSPARENT);
            SetDCBrushColor(dc,QFT_PANEL_COLOR);
            return (LRESULT)GetStockObject(DC_BRUSH);
        }
        break;
    case WM_DRAWITEM:{
        const DRAWITEMSTRUCT *d=(const DRAWITEMSTRUCT*)lp;
        if(!d || d->CtlID!=(UINT)wp) break;
        if(marking.submit && ((d->CtlType==ODT_BUTTON && (d->hwndItem==marking.button || d->hwndItem==marking.next ||
              d->hwndItem==marking.reseed || d->hwndItem==marking.restart || d->hwndItem==marking.reset ||
              d->hwndItem==gallery.previous || d->hwndItem==gallery.go)) ||
              (d->CtlType==ODT_STATIC && d->hwndItem==marking.notice))) {
            paint_mark(d);return TRUE;
        }
        if(d->CtlType!=ODT_BUTTON) break;
        int id=(int)d->CtlID;
        if(id>=ID_DIAL && id<ID_DIAL+dial_count) {
            int n=id-ID_DIAL;
            int focus=(d->itemState&ODS_FOCUS) && !(d->itemState&ODS_NOFOCUSRECT);
            inspector_paint_base(d->hDC,d->rcItem,dpi,canvas->dial_ids?(unsigned)n+1:dial_candidate(n),dial_font,
                                 selected_dial==n,focus,(d->itemState&ODS_SELECTED)!=0);
            return TRUE;
        }
        if(is_slider_control(id,TOGGLE)) {paint_button(d);return TRUE;}
        break;
    }
    case WM_COMMAND:{
        int id=LOWORD(wp);
        if(HIWORD(wp)!=BN_CLICKED || !lp || (HWND)lp!=GetDlgItem(w,id)) break;
        if(id==ID_GO && gallery.go) {gallery_go();return 0;}
        if(id==ID_PREVIOUS && gallery.previous && marking.batch_index) {gallery_jump(marking.batch_index-1);return 0;}
        if(gallery.typing) {gallery.typing=0;gallery_caption();}
        if(id==ID_NEXT && marking.next) {advance_review(w);return 0;}
        if(id==ID_MARK && marking.submit) {submit_mark("button");return 0;}
        if(id==ID_RESTART && marking.restart) {canvas->transport(canvas_window,1);return 0;}
        if(id==ID_RESET && marking.reset) {reset_generator();return 0;}
        if(id==ID_RESEED && marking.reseed) {canvas->reseed(canvas_window);return 0;}
        if(id>=ID_DIAL && id<ID_DIAL+dial_count) {select_dial(id-ID_DIAL);return 0;}
        if(!is_slider_control(id,TOGGLE)) break;
        int i=(id-ID_BASE)/10;
        InspectorEdit edit=begin_edit(i,"mode");
        inspector_set_mode(&rails[i],rails[i].regime.mode==QFT_DYADIC?QFT_LINEAR:QFT_DYADIC);
        InvalidateRect(controls[i][TOGGLE],NULL,FALSE);
        finish_edit(i,&edit);return 0;
    }
    case WM_HSCROLL:{
        int i=(GetDlgCtrlID((HWND)lp)-ID_BASE)/10,action=LOWORD(wp);
        if(i<0||i>=KNOBS || (HWND)lp!=controls[i][TRACK] || action==TB_ENDTRACK) break;
        double position=(double)SendMessageW((HWND)lp,TBM_GETPOS,0,0)/INSPECTOR_TICKS;
        if(action==TB_LINEUP || action==TB_LINEDOWN)
            position=inspector_position(&rails[i])+(action==TB_LINEUP?-1.0:1.0)/INSPECTOR_TICKS;
        edit_position(i,position,scroll_gesture);return 0;
    }
    case WM_DESTROY:
        if(canvas && canvas->closing) canvas->closing(canvas_window);
        if(dial_font) {DeleteObject(dial_font);dial_font=NULL;}
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int qft_inspector_run_marking(HINSTANCE inst,int show,const wchar_t *title,const InspectorCanvas *content,
                              int start_fullscreen,void (*on_fullscreen)(HWND,int),InspectorMarkCallback mark) {
    canvas=content;
    gallery=(GalleryControls){0};
    marking.button=marking.notice=marking.next=marking.reseed=marking.restart=marking.reset=NULL;
    marking.batch_index=0;
    marking.submit=content?mark:NULL;
    marking.count=-1;
    fullscreen_changed=content?on_fullscreen:NULL;
    screen.active=screen.wide=0;
    screen.panel=NULL;
    if(canvas && canvas->base_count &&
       (!canvas->base_ids || !canvas->select_base || canvas->base_count>65536u-ID_DIAL)) return 1;
    if(canvas && canvas->dial_count &&
       (!canvas->dial_ids || !canvas->select_base || canvas->dial_count>65536u-ID_DIAL)) return 1;
    if(canvas && canvas->jump && (!canvas->item_name || !marking.submit || !canvas->advance ||
       !canvas->batch_size || !generator_controls() || frozen_panel())) return 1;
    dial_count=canvas?(canvas->dial_ids?(int)canvas->dial_count:!marking.submit?(int)canvas->base_count:0):0;
    selected_dial=canvas && canvas->dial_ids && dial_count?0:-1;
    canvas_window=NULL;
    static const int display_order[KNOBS]={BODY_COUNT,DEPTH,PHASE,LINEAR_GAIN,QUADRATIC_GAIN,DUAL_GAIN,HUE,EXPOSURE,
                                           SHEAR_REVERSAL,PHASE_TWIST,SEED_BEND,SQUEEZE,PULSE_STRENGTH,
                                           DRIVER_LAG,KICK_SEPARATION,KICK_BALANCE,TIME_FREQUENCY,TIME_RADIUS,TIME_ANGLE};
    int has_body_count=marking.submit && canvas->base_count==1 && canvas->base_ids[0]==QFT_BASE_N_BODY;
    int has_reversal=marking.submit && canvas->base_count==1 && canvas->base_ids[0]==QFT_BASE_LINKED_TWIST;
    int has_twist=marking.submit && canvas->base_count==1 && qft_base_is_quantum_geometry(canvas->base_ids[0]);
    int has_pulse=has_twist && qft_base_is_quantum_pulse(canvas->base_ids[0]);
    for(int i=0;i<KNOBS;++i) {
        last_nonzero[i]=knobs[i].value;
        if(runner_controls()) inspector_init(&rails[i],i);
    }
    rows=0;
    for(int i=0;i<KNOBS;++i) {
        int knob=display_order[i];
        if(!canvas && knob>=FIELD_KNOBS) continue;
        if(knob==BODY_COUNT && !has_body_count) continue;
        if(knob>=DRIVER_LAG && knob<=KICK_BALANCE && !(runner_controls() && canvas->dial_ids)) continue;
        if(runner_controls() && knob<DRIVER_LAG &&
           knob!=DEPTH && knob!=QUADRATIC_GAIN && knob!=TIME_FREQUENCY) continue;
        if((knob==TIME_RADIUS || knob==TIME_ANGLE) && continuous_time()) continue;
        if(knob==SHEAR_REVERSAL && !has_reversal) continue;
        if(compare_default[knob]!=0. && !has_twist) continue;
        if((knob==SQUEEZE && has_pulse) || (knob==PULSE_STRENGTH && !has_pulse)) continue;
        order[rows++]=knob;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX init={sizeof(init),ICC_BAR_CLASSES};
    if(!InitCommonControlsEx(&init)) return 1;
    HBRUSH surface=CreateSolidBrush(QFT_PANEL_COLOR);
    WNDCLASSW cls={0};cls.lpfnWndProc=procedure;cls.hInstance=inst;cls.hbrBackground=surface;
    cls.hCursor=LoadCursorW(NULL,IDC_ARROW);cls.lpszClassName=class_name;
    if(!RegisterClassW(&cls)) return 1;
    RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);dpi=GetDpiForSystem();
    int width=min(dip(720),work.right-work.left),height=min(dip(360),work.bottom-work.top);
    DWORD style=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;
    if(canvas) {
        RECT size={0,0,dip(1040),dip(max(canvas->jump?660:548,380+dial_height()))};
        AdjustWindowRectExForDpi(&size,style,FALSE,WS_EX_DLGMODALFRAME,dpi);
        width=min(size.right-size.left,work.right-work.left);
        height=min(size.bottom-size.top,work.bottom-work.top);
    }
    HWND w=CreateWindowExW(WS_EX_DLGMODALFRAME,class_name,title,style,
        work.left+((work.right-work.left)-width)/2,work.top+((work.bottom-work.top)-height)/2,
        width,height,NULL,NULL,inst,NULL);
    if(!w) return 1;
    BOOL dark=TRUE;
    COLORREF caption=QFT_PANEL_COLOR;
    DwmSetWindowAttribute(w,DWMWA_USE_IMMERSIVE_DARK_MODE,&dark,sizeof(dark));
    DwmSetWindowAttribute(w,DWMWA_CAPTION_COLOR,&caption,sizeof(caption));
    ShowWindow(w,show); SetForegroundWindow(w); SetFocus(controls[DEPTH][TRACK]);
    if(start_fullscreen && !IsIconic(w)) set_fullscreen(1);
    UpdateWindow(w);
    if(canvas && canvas->ready) canvas->ready(canvas_window);
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0) {
        if(m.message==WM_KEYDOWN && (m.hwnd==w || IsChild(w,m.hwnd)) &&
           inspector_key(m.wParam,m.lParam)) continue;
        if(canvas_window && m.message==WM_KEYDOWN && m.wParam==VK_SPACE &&
           (m.hwnd==canvas_window || (GetParent(m.hwnd)==w &&
            is_slider_control(GetDlgCtrlID(m.hwnd),TRACK)))) {
            if(!(m.lParam & (1L<<30))) canvas->transport(canvas_window,0);
            continue;
        }
        if(!IsDialogMessageW(w,&m)) {TranslateMessage(&m);DispatchMessageW(&m);}
    }
    UnregisterClassW(class_name,inst);
    return 0;
}

int qft_inspector_run_ex(HINSTANCE inst,int show,const wchar_t *title,const InspectorCanvas *content,
                         int start_fullscreen,void (*on_fullscreen)(HWND,int)) {
    return qft_inspector_run_marking(inst,show,title,content,start_fullscreen,on_fullscreen,NULL);
}

int qft_inspector_run(HINSTANCE inst,int show,const wchar_t *title,const InspectorCanvas *content) {
    return qft_inspector_run_ex(inst,show,title,content,0,NULL);
}
