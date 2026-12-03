#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <stdio.h>
#include <wchar.h>
#include "inspector_model.h"
#include "qft_live_controls.h"

enum { TRACK, TOGGLE, VALUE, PARTS };
static const int control_ids[PARTS]={0,1,5};
enum { ID_BASE=1000 };
static const int order[KNOBS]={DEPTH,PHASE,LINEAR_GAIN,QUADRATIC_GAIN,DUAL_GAIN,HUE,EXPOSURE};
static const wchar_t *names[KNOBS]={
    L"Kick depth",L"Output phase",L"Dual colour gain",L"Linear kick gain",
    L"Quadratic kick gain",L"Hue rotation",L"Exposure"
};
static const wchar_t *class_name=L"QftSliderInspector";
static HWND main_window, controls[KNOBS][PARTS];
static InspectorRail rails[KNOBS];
static UINT dpi=96;
static HFONT value_font;
static HBRUSH paper;
static const COLORREF background=RGB(250,250,247),ink=RGB(27,40,47);
static struct {
    HWND track;
    int start_x;
    double start_position, units_per_pixel;
} drag;

static int dip(int n) { return MulDiv(n,(int)dpi,96); }
static void place(HWND w,int x,int y,int width,int height) {
    MoveWindow(w,dip(x),dip(y),dip(width),dip(height),TRUE);
}
static void set_value_font(void) {
    HFONT old=value_font;
    value_font=CreateFontW(-dip(14),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
                           DEFAULT_PITCH,L"Consolas");
    for(int i=0;i<KNOBS;++i)
        SendMessageW(controls[i][VALUE],WM_SETFONT,(WPARAM)value_font,TRUE);
    if(old) DeleteObject(old);
}
static HWND child(const wchar_t *type,const wchar_t *caption,DWORD style,int id) {
    return CreateWindowExW(0,type,caption,WS_CHILD|WS_VISIBLE|style,0,0,1,1,main_window,
        (HMENU)(INT_PTR)id,GetModuleHandleW(NULL),NULL);
}
static void unit_text(wchar_t *buffer,size_t size,double unit) {
    /* A rounded decimal at the upper edge must still read strictly below one. */
    swprintf(buffer,size,unit>0.9999999999?L"%.17g":L"%.10g",unit);
}
static void sync_row(int i) {
    InspectorRail *r=&rails[i];
    HWND *c=controls[i];
    wchar_t text[32];
    unit_text(text,32,inspector_parameter_unit(r));
    SetWindowTextW(c[VALUE],text);
    int position=(int)(INSPECTOR_TICKS*inspector_position(r)+0.5);
    SendMessageW(c[TRACK],TBM_SETPOS,TRUE,position);
}
static void move_drag(int knob,int x) {
    if(x==drag.start_x && inspector_position(&rails[knob])==drag.start_position) return;
    inspector_drag(&rails[knob],drag.start_position+(x-drag.start_x)*drag.units_per_pixel);
    sync_row(knob);
}
static LRESULT CALLBACK track_input(HWND track,UINT msg,WPARAM wp,LPARAM lp,
                                    UINT_PTR subclass,DWORD_PTR data) {
    int knob=(int)data;
    switch(msg) {
    case WM_LBUTTONDOWN: {
        RECT thumb,channel;
        SendMessageW(track,TBM_GETTHUMBRECT,0,(LPARAM)&thumb);
        SendMessageW(track,TBM_GETCHANNELRECT,0,(LPARAM)&channel);
        int x=GET_X_LPARAM(lp),span=channel.right-channel.left-1;
        if(span<=0) break;
        SetFocus(track);
        SetCapture(track);
        drag.track=track;
        if(!(wp&MK_SHIFT) && (x<thumb.left || x>=thumb.right)) {
            inspector_drag(&rails[knob],(double)(x-channel.left)/span);
            sync_row(knob);
        }
        drag.start_x=x;
        drag.start_position=inspector_position(&rails[knob]);
        drag.units_per_pixel=(wp&MK_SHIFT)?(96.0/dpi)/INSPECTOR_TICKS:1.0/(8.0*span);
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
        if(drag.track==track) drag.track=NULL;
        break;
    case WM_NCDESTROY:
        RemoveWindowSubclass(track,track_input,subclass);
        break;
    }
    return DefSubclassProc(track,msg,wp,lp);
}
static int create_controls(void) {
    for(int n=0;n<KNOBS;++n) {
        int i=order[n],base=ID_BASE+10*i;
        inspector_init(&rails[i],i);
        HWND *c=controls[i];
        c[TRACK]=child(TRACKBAR_CLASSW,names[i],WS_TABSTOP|TBS_HORZ|TBS_NOTICKS,base+control_ids[TRACK]);
        c[TOGGLE]=child(L"BUTTON",L"",WS_TABSTOP|BS_OWNERDRAW,base+control_ids[TOGGLE]);
        c[VALUE]=child(L"STATIC",L"",SS_RIGHT|SS_CENTERIMAGE,base+control_ids[VALUE]);
        for(int j=0;j<PARTS;++j) if(!c[j]) return 0;
        if(!SetWindowSubclass(c[TRACK],track_input,1,(DWORD_PTR)i)) return 0;
        SendMessageW(c[TRACK],TBM_SETRANGEMAX,FALSE,INSPECTOR_TICKS);
        SendMessageW(c[TRACK],TBM_SETLINESIZE,0,1);
        SendMessageW(c[TRACK],TBM_SETPAGESIZE,0,INSPECTOR_TICKS/64);
        sync_row(i);
    }
    set_value_font();return 1;
}
static void layout(void) {
    RECT r; GetClientRect(main_window,&r);
    int w=MulDiv(r.right,96,(int)dpi),h=MulDiv(r.bottom,96,(int)dpi);
    int pitch=min(68,(h-20)/KNOBS);
    int first_center=(h-pitch*(KNOBS-1))/2;
    for(int n=0;n<KNOBS;++n) {
        int i=order[n],y=first_center+n*pitch;
        int toggle_x=w-72,value_x=toggle_x-173;
        place(controls[i][TRACK],20,y-12,value_x-34,24);
        place(controls[i][VALUE],value_x,y-12,158,24);
        place(controls[i][TOGGLE],toggle_x,y-17,52,34);
    }
}
static void paint_button(const DRAWITEMSTRUCT *d) {
    int i=((int)d->CtlID-ID_BASE)/10;
    int linear=rails[i].regime.mode==QFT_LINEAR;
    COLORREF color=linear?RGB(198,53,66):RGB(41,98,195);
    HDC dc=d->hDC;
    int saved=SaveDC(dc);
    RECT pill=d->rcItem;
    FillRect(dc,&pill,paper);
    InflateRect(&pill,-dip(4),-dip(5));
    SelectObject(dc,GetStockObject(NULL_PEN));
    SelectObject(dc,GetStockObject(DC_BRUSH));
    SetDCBrushColor(dc,color);
    int h=pill.bottom-pill.top;
    RoundRect(dc,pill.left,pill.top,pill.right,pill.bottom,h,h);
    int pad=dip((d->itemState&ODS_SELECTED)?5:4);
    int diameter=h-2*pad;
    int x=linear?pill.right-pad-diameter:pill.left+pad;
    SetDCBrushColor(dc,RGB(255,255,255));
    Ellipse(dc,x,pill.top+pad,x+diameter,pill.bottom-pad);
    if((d->itemState&ODS_FOCUS) && !(d->itemState&ODS_NOFOCUSRECT)) {
        InflateRect(&pill,dip(2),dip(2));
        DrawFocusRect(dc,&pill);
    }
    RestoreDC(dc,saved);
}
static LRESULT CALLBACK procedure(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    switch(msg) {
    case WM_CREATE:
        main_window=w;dpi=GetDpiForWindow(w);
        return create_controls()?0:-1;
    case WM_GETMINMAXINFO:{
        MINMAXINFO *m=(MINMAXINFO*)lp;m->ptMinTrackSize=(POINT){dip(480),dip(318)};return 0;
    }
    case WM_DPICHANGED:{
        dpi=HIWORD(wp);set_value_font();RECT *r=(RECT*)lp;
        SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        layout();return 0;
    }
    case WM_SIZE:if(wp!=SIZE_MINIMIZED && controls[EXPOSURE][VALUE]) layout();return 0;
    case WM_CTLCOLORSTATIC:{
        HDC dc=(HDC)wp;
        SetTextColor(dc,ink);
        SetBkColor(dc,background);return (LRESULT)paper;
    }
    case WM_DRAWITEM:
        if(wp>=ID_BASE) {paint_button((DRAWITEMSTRUCT*)lp);return TRUE;}break;
    case WM_COMMAND:{
        int id=LOWORD(wp)-ID_BASE;
        if(id<0 || id/10>=KNOBS || id%10!=control_ids[TOGGLE] || HIWORD(wp)!=BN_CLICKED) break;
        int i=id/10;
        inspector_set_mode(&rails[i],rails[i].regime.mode==QFT_DYADIC?QFT_LINEAR:QFT_DYADIC);
        InvalidateRect(controls[i][TOGGLE],NULL,FALSE);
        sync_row(i);return 0;
    }
    case WM_HSCROLL:{
        int i=(GetDlgCtrlID((HWND)lp)-ID_BASE)/10,action=LOWORD(wp);
        if(i<0||i>=KNOBS || (HWND)lp!=controls[i][TRACK] || action==TB_ENDTRACK) break;
        double position=(double)SendMessageW((HWND)lp,TBM_GETPOS,0,0)/INSPECTOR_TICKS;
        if(action==TB_LINEUP || action==TB_LINEDOWN)
            position=inspector_position(&rails[i])+(action==TB_LINEUP?-1.0:1.0)/INSPECTOR_TICKS;
        inspector_drag(&rails[i],position);
        sync_row(i);return 0;
    }
    case WM_DESTROY:PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE prev,PWSTR cmd,int show) {
    (void)prev;(void)cmd;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX init={sizeof(init),ICC_BAR_CLASSES};
    if(!InitCommonControlsEx(&init)) return 1;
    paper=CreateSolidBrush(background);
    WNDCLASSW cls={0};cls.lpfnWndProc=procedure;cls.hInstance=inst;cls.hbrBackground=paper;
    cls.hCursor=LoadCursorW(NULL,IDC_ARROW);cls.lpszClassName=class_name;
    if(!RegisterClassW(&cls)) return 1;
    RECT work;SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);dpi=GetDpiForSystem();
    int width=min(dip(880),work.right-work.left),height=min(dip(432),work.bottom-work.top);
    HWND w=CreateWindowExW(0,class_name,L"QFT slider inspector",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        work.left+((work.right-work.left)-width)/2,work.top+((work.bottom-work.top)-height)/2,
        width,height,NULL,NULL,inst,NULL);
    if(!w) return 1;
    ShowWindow(w,show); UpdateWindow(w); SetForegroundWindow(w); SetFocus(controls[DEPTH][TRACK]);
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0) {
        if(!IsDialogMessageW(w,&m)) {TranslateMessage(&m);DispatchMessageW(&m);}
    }
    DeleteObject(value_font);DeleteObject(paper);
    return 0;
}
