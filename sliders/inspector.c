#ifndef UNICODE
#define UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <wchar.h>
#include "inspector_model.h"
#include "qft_live_controls.h"

enum { TRACK, TOGGLE, VALUE, RANGE, LABEL, PARTS };
static const int control_ids[PARTS]={0,1,5,6,7};
enum { STEPS=65536, ID_BASE=1000 };
static const int order[KNOBS]={DEPTH,PHASE,LINEAR_GAIN,QUADRATIC_GAIN,DUAL_GAIN,HUE,EXPOSURE};
static const wchar_t *names[KNOBS]={
    L"Kick depth",L"Output phase",L"Dual colour gain",L"Linear kick gain",
    L"Quadratic kick gain",L"Hue rotation",L"Exposure"
};
static const wchar_t *class_name=L"QftSliderInspector";
static HWND main_window, header[2], rules[2], controls[KNOBS][PARTS];
static InspectorRail rails[KNOBS];
static UINT dpi=96;
static HFONT normal_font,label_font,value_font,section_font;
static HBRUSH paper;
static const COLORREF background=RGB(250,250,247),ink=RGB(27,40,47),muted=RGB(73,98,104);

static int dip(int n) { return MulDiv(n,(int)dpi,96); }
static void place(HWND w,int x,int y,int width,int height) {
    MoveWindow(w,dip(x),dip(y),dip(width),dip(height),TRUE);
}
static HFONT font(int size,int weight,const wchar_t *face) {
    return CreateFontW(-dip(size),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                       OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,face);
}
static void set_fonts(void) {
    HFONT old[]={normal_font,label_font,value_font,section_font};
    normal_font=font(13,FW_NORMAL,L"Segoe UI");
    label_font=font(15,FW_SEMIBOLD,L"Segoe UI");
    value_font=font(14,FW_NORMAL,L"Consolas");
    section_font=font(20,FW_SEMIBOLD,L"Segoe UI");
    for(int g=0;g<2;++g) SendMessageW(header[g],WM_SETFONT,(WPARAM)section_font,TRUE);
    for(int i=0;i<KNOBS;++i) for(int j=0;j<PARTS;++j) {
        HFONT f=j==LABEL?label_font:j==VALUE?value_font:normal_font;
        SendMessageW(controls[i][j],WM_SETFONT,(WPARAM)f,TRUE);
    }
    for(int i=0;i<4;++i) if(old[i]) DeleteObject(old[i]);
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
    wchar_t text[108];
    unit_text(text,108,inspector_parameter_unit(r));
    SetWindowTextW(c[VALUE],text);
    if(r->regime.mode==QFT_DYADIC) {
        SetWindowTextW(c[RANGE],L"[0, 1)");
    } else {
        double left,right;
        wchar_t a[36],b[36];
        InspectorRail edge=*r;
        inspector_bounds(r,&left,&right);
        edge.regime.value=left;
        unit_text(a,36,inspector_parameter_unit(&edge));
        edge.regime.value=right;
        unit_text(b,36,inspector_parameter_unit(&edge));
        swprintf(text,108,L"%ls   \u2192   %ls",a,b);
        SetWindowTextW(c[RANGE],text);
    }
    int position=(int)(STEPS*inspector_position(r)+0.5);
    SendMessageW(c[TRACK],TBM_SETPOS,TRUE,position);
    InvalidateRect(c[TOGGLE],NULL,FALSE);
}
static int create_controls(void) {
    const wchar_t *groups[]={L"Operator",L"Appearance"};
    for(int g=0;g<2;++g) {
        header[g]=child(L"STATIC",groups[g],SS_LEFT,100+g);
        rules[g]=child(L"STATIC",L"",SS_ETCHEDHORZ,102+g);
        if(!header[g]||!rules[g]) return 0;
    }
    for(int n=0;n<KNOBS;++n) {
        int i=order[n],base=ID_BASE+10*i;
        inspector_init(&rails[i],i);
        HWND *c=controls[i];
        c[TRACK]=child(TRACKBAR_CLASSW,names[i],WS_TABSTOP|TBS_HORZ|TBS_NOTICKS,base+control_ids[TRACK]);
        c[TOGGLE]=child(L"BUTTON",L"",WS_TABSTOP|BS_OWNERDRAW,base+control_ids[TOGGLE]);
        c[VALUE]=child(L"STATIC",L"",SS_LEFT,base+control_ids[VALUE]);
        c[RANGE]=child(L"STATIC",L"",SS_CENTER,base+control_ids[RANGE]);
        c[LABEL]=child(L"STATIC",names[i],SS_LEFT,base+control_ids[LABEL]);
        for(int j=0;j<PARTS;++j) if(!c[j]) return 0;
        SendMessageW(c[TRACK],TBM_SETRANGEMAX,FALSE,STEPS);
        SendMessageW(c[TRACK],TBM_SETLINESIZE,0,STEPS/256);
        SendMessageW(c[TRACK],TBM_SETPAGESIZE,0,STEPS/16);
        sync_row(i);
    }
    set_fonts();return 1;
}
static void layout(void) {
    RECT r; GetClientRect(main_window,&r);
    int w=MulDiv(r.right,96,(int)dpi),h=MulDiv(r.bottom,96,(int)dpi);
    int pitch=(h-108)/KNOBS;
    if(pitch<40) pitch=40;
    if(pitch>76) pitch=76;
    int y=14;
    for(int n=0;n<KNOBS;++n) {
        if(n==0||n==4) {
            int g=n!=0;
            if(g)y+=8;
            place(header[g],20,y,128,28);
            place(rules[g],151,y+15,w-171,2);
            y+=34;
        }
        int i=order[n],bx=w-77,rx=188,rw=bx-rx-14,top=y+(pitch-40)/2;
        place(controls[i][LABEL],22,top,153,22);
        place(controls[i][VALUE],22,top+22,164,19);
        place(controls[i][TRACK],rx,top,rw,24);
        place(controls[i][RANGE],rx,top+24,rw,18);
        place(controls[i][TOGGLE],bx,top+2,55,34);
        y+=pitch;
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
        MINMAXINFO *m=(MINMAXINFO*)lp;m->ptMinTrackSize=(POINT){dip(620),dip(448)};return 0;
    }
    case WM_DPICHANGED:{
        dpi=HIWORD(wp);set_fonts();RECT *r=(RECT*)lp;
        SetWindowPos(w,NULL,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);
        layout();return 0;
    }
    case WM_SIZE:if(wp!=SIZE_MINIMIZED && controls[EXPOSURE][LABEL]) layout();return 0;
    case WM_CTLCOLORSTATIC:{
        HDC dc=(HDC)wp;int id=GetDlgCtrlID((HWND)lp);
        SetTextColor(dc,id>=ID_BASE && (id-ID_BASE)%10==control_ids[RANGE]?muted:ink);
        SetBkColor(dc,background);return (LRESULT)paper;
    }
    case WM_DRAWITEM:
        if(wp>=ID_BASE) {paint_button((DRAWITEMSTRUCT*)lp);return TRUE;}break;
    case WM_COMMAND:{
        int id=LOWORD(wp)-ID_BASE;
        if(id<0 || id/10>=KNOBS || id%10!=control_ids[TOGGLE] || HIWORD(wp)!=BN_CLICKED) break;
        int i=id/10;
        inspector_set_mode(&rails[i],rails[i].regime.mode==QFT_DYADIC?QFT_LINEAR:QFT_DYADIC);
        sync_row(i);return 0;
    }
    case WM_HSCROLL:{
        int i=(GetDlgCtrlID((HWND)lp)-ID_BASE)/10,action=LOWORD(wp);
        if(i<0||i>=KNOBS || (HWND)lp!=controls[i][TRACK] || action==TB_ENDTRACK) break;
        int pos=(int)SendMessageW((HWND)lp,TBM_GETPOS,0,0);
        double previous=rails[i].regime.value;
        inspector_drag(&rails[i],(double)pos/STEPS);
        if(i==DEPTH && rails[i].regime.value==previous &&
           (action==TB_LINEUP || action==TB_LINEDOWN || action==TB_PAGEUP || action==TB_PAGEDOWN)) {
            int direction=(action==TB_LINEUP || action==TB_PAGEUP)?-1:1;
            while(pos>0 && pos<STEPS && rails[i].regime.value==previous) {
                pos+=direction*min(256,direction<0?pos:STEPS-pos);
                inspector_drag(&rails[i],(double)pos/STEPS);
            }
        }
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
    int width=min(dip(880),work.right-work.left),height=min(dip(606),work.bottom-work.top);
    HWND w=CreateWindowExW(0,class_name,L"QFT slider inspector",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        work.left+((work.right-work.left)-width)/2,work.top+((work.bottom-work.top)-height)/2,
        width,height,NULL,NULL,inst,NULL);
    if(!w) return 1;
    ShowWindow(w,show); UpdateWindow(w); SetForegroundWindow(w); SetFocus(controls[DEPTH][TRACK]);
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0) {
        if(!IsDialogMessageW(w,&m)) {TranslateMessage(&m);DispatchMessageW(&m);}
    }
    DeleteObject(normal_font);DeleteObject(label_font);DeleteObject(value_font);DeleteObject(section_font);DeleteObject(paper);
    return 0;
}
