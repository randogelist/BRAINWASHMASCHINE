#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <dwmapi.h>
#include "inspector.h"
#include "inspector_model.h"
#include "inspector_paint.h"
#include "qft_live_controls.h"

enum { TRACK, TOGGLE, PARTS };
enum { ID_BASE=1000 };
static const int order[KNOBS]={DEPTH,PHASE,LINEAR_GAIN,QUADRATIC_GAIN,DUAL_GAIN,HUE,EXPOSURE,
                              TIME_FREQUENCY,TIME_RADIUS,TIME_ANGLE};
static const wchar_t *names[KNOBS]={
    L"Kick depth",L"Output phase",L"Dual colour gain",L"Linear kick gain",
    L"Quadratic kick gain",L"Hue rotation",L"Exposure",L"Loop frequency",L"Loop radius",L"Loop angle"
};
static const char *const source_names[KNOBS]={
    "depth","phase","dual_gain","linear_gain","quadratic_gain","hue","exposure",
    "frequency","radius","angle"
};
static const char *scroll_gesture="key";
static const wchar_t *class_name=L"QftSliderInspector";
static HWND main_window, controls[KNOBS][PARTS];
static HWND canvas_window;
static const InspectorCanvas *canvas;
static int rows;
static InspectorRail rails[KNOBS];
static UINT dpi=96;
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
static void update_canvas(const InspectorEdit *edit) {
    if(!canvas_window) return;
    double values[KNOBS];
    for(int i=0;i<KNOBS;++i) values[i]=inspector_physical_value(&rails[i]);
    canvas->update(canvas_window,values,edit);
}
static void sync_row(int i) {
    InspectorRail *r=&rails[i];
    HWND *c=controls[i];
    int position=(int)(INSPECTOR_TICKS*inspector_position(r)+0.5);
    SendMessageW(c[TRACK],TBM_SETPOS,FALSE,position);
    InvalidateRect(c[TRACK],NULL,FALSE);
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
static int create_controls(void) {
    for(int n=0;n<rows;++n) {
        int i=order[n],base=ID_BASE+10*i;
        inspector_init(&rails[i],i);
        HWND *c=controls[i];
        c[TRACK]=child(TRACKBAR_CLASSW,names[i],WS_TABSTOP|TBS_HORZ|TBS_NOTICKS,base+TRACK);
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
    int pitch=min(52,(h-24-group_gap)/rows);
    int first_center=(h-group_gap-pitch*(rows-1))/2;
    int controls_left=0;
    if(canvas_window) {
        int side=max(1,min(h-36,w-max(250,w/3)-44));
        place(canvas_window,18,(h-side)/2,side,side);
        controls_left=side+24;
    }
    for(int n=0;n<rows;++n) {
        int i=order[n],y=first_center+n*pitch+(n>=FIELD_KNOBS?group_gap:0);
        int toggle_x=w-72;
        place(controls[i][TRACK],controls_left+24,y-16,toggle_x-controls_left-40,32);
        place(controls[i][TOGGLE],toggle_x,y-16,48,32);
    }
}
static void paint_button(const DRAWITEMSTRUCT *d) {
    int i=((int)d->CtlID-ID_BASE)/10;
    int focus=(d->itemState&ODS_FOCUS) && !(d->itemState&ODS_NOFOCUSRECT);
    inspector_paint_switch(d->hDC,d->rcItem,dpi,rails[i].regime.mode==QFT_LINEAR,
                           focus,(d->itemState&ODS_SELECTED)!=0);
}
static LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        main_window=w;dpi=GetDpiForWindow(w);
        if(!create_controls()) return -1;
        if(canvas) {
            canvas_window=canvas->create(w);
            if(!canvas_window) return -1;
            update_canvas(NULL);
        }
        return 0;
    case WM_GETMINMAXINFO:{
        MINMAXINFO *m=(MINMAXINFO*)lp;m->ptMinTrackSize=(POINT){dip(canvas?640:480),dip(canvas?402:318)};return 0;
    }
    case WM_DPICHANGED:{
        dpi=HIWORD(wp);RECT *r=(RECT*)lp;
        SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        layout();return 0;
    }
    case WM_SIZE:
        if(wp!=SIZE_MINIMIZED && controls[order[rows-1]][TOGGLE]) layout();
        if(canvas_window) canvas->visible(canvas_window,wp!=SIZE_MINIMIZED && IsWindowVisible(w));
        return 0;
    case WM_SHOWWINDOW:
        if(canvas_window) canvas->visible(canvas_window,wp && !IsIconic(w));
        break;
    case WM_DRAWITEM:
        if(wp>=ID_BASE) {paint_button((DRAWITEMSTRUCT*)lp);return TRUE;}break;
    case WM_COMMAND:{
        int id=LOWORD(wp)-ID_BASE;
        if(id<0 || id/10>=KNOBS || id%10!=TOGGLE || HIWORD(wp)!=BN_CLICKED) break;
        int i=id/10;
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
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int qft_inspector_run(HINSTANCE inst,int show,const wchar_t *title,const InspectorCanvas *content) {
    canvas=content;
    rows=canvas?KNOBS:FIELD_KNOBS;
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
        RECT size={0,0,dip(1040),dip(548)};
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
    ShowWindow(w,show); UpdateWindow(w); SetForegroundWindow(w); SetFocus(controls[DEPTH][TRACK]);
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0) {
        if(canvas_window && m.message==WM_KEYDOWN && m.wParam==VK_SPACE &&
           (m.hwnd==canvas_window || (GetParent(m.hwnd)==w &&
            GetDlgCtrlID(m.hwnd)>=ID_BASE && (GetDlgCtrlID(m.hwnd)-ID_BASE)%10==TRACK))) {
            if(!(m.lParam & (1L<<30))) canvas->transport(canvas_window,0);
            continue;
        }
        if(!IsDialogMessageW(w,&m)) {TranslateMessage(&m);DispatchMessageW(&m);}
    }
    UnregisterClassW(class_name,inst);
    return 0;
}
