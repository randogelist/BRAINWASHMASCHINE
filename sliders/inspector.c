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

enum { TRACK, DYADIC, LINEAR, HALF, TWICE, VALUE, RANGE, LABEL, PARTS };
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
static void number(wchar_t *buf,size_t cap,double x) {
    swprintf(buf,cap,L"%.12g",x);
}
static void sync_row(int i) {
    InspectorRail *r=&rails[i];
    HWND *c=controls[i];
    double lo,hi;
    inspector_bounds(r,&lo,&hi);
    wchar_t a[36],b[36],text[108];
    number(a,36,r->regime.value);
    swprintf(text,108,L"%ls%ls",a,(i==PHASE||i==HUE)?L" rad":L"");
    SetWindowTextW(c[VALUE],text);
    number(a,36,lo); number(b,36,hi);
    swprintf(text,108,L"%ls   \u2192   %ls",a,b);
    SetWindowTextW(c[RANGE],text);
    int position=(int)(STEPS*inspector_position(r)+0.5);
    SendMessageW(c[TRACK],TBM_SETPOS,TRUE,position);
    EnableWindow(c[LINEAR],r->regime.value!=0.);
    for(int j=HALF;j<=TWICE;++j) {
        InspectorRail trial=*r;
        EnableWindow(c[j],inspector_step(&trial,j==HALF?-1:1));
    }
    for(int j=DYADIC;j<=TWICE;++j) InvalidateRect(c[j],NULL,TRUE);
}
static int create_controls(void) {
    const wchar_t *groups[]={L"Operator",L"Appearance"};
    for(int g=0;g<2;++g) {
        header[g]=child(L"STATIC",groups[g],SS_LEFT,100+g);
        rules[g]=child(L"STATIC",L"",SS_ETCHEDHORZ,102+g);
        if(!header[g]||!rules[g]) return 0;
    }
    const wchar_t *buttons[]={L"Dyadic",L"Linear",L"\u00f72",L"\u00d72"};
    for(int n=0;n<KNOBS;++n) {
        int i=order[n],base=ID_BASE+10*i;
        inspector_init(&rails[i],i);
        HWND *c=controls[i];
        c[TRACK]=child(TRACKBAR_CLASSW,names[i],WS_TABSTOP|TBS_HORZ|TBS_NOTICKS,base+TRACK);
        for(int j=DYADIC;j<=TWICE;++j)
            c[j]=child(L"BUTTON",buttons[j-DYADIC],WS_TABSTOP|BS_OWNERDRAW,base+j);
        c[VALUE]=child(L"STATIC",L"",SS_LEFT,base+VALUE);
        c[RANGE]=child(L"STATIC",L"",SS_CENTER,base+RANGE);
        c[LABEL]=child(L"STATIC",names[i],SS_LEFT,base+LABEL);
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
            place(header[g],20,y,111,28);
            place(rules[g],134,y+15,w-154,2);
            y+=34;
        }
        int i=order[n],bx=w-223,rx=182,rw=bx-rx-14,top=y+(pitch-40)/2;
        place(controls[i][LABEL],22,top,153,22);
        place(controls[i][VALUE],22,top+22,158,19);
        place(controls[i][TRACK],rx,top,rw,24);
        place(controls[i][RANGE],rx,top+24,rw,18);
        place(controls[i][DYADIC],bx,top+5,57,29);
        place(controls[i][LINEAR],bx+58,top+5,55,29);
        place(controls[i][HALF],bx+124,top+5,36,29);
        place(controls[i][TWICE],bx+162,top+5,36,29);
        y+=pitch;
    }
}
static void paint_button(const DRAWITEMSTRUCT *d) {
    int i=((int)d->CtlID-ID_BASE)/10,j=((int)d->CtlID-ID_BASE)%10;
    int chosen=(j==DYADIC && rails[i].regime.mode==QFT_DYADIC) ||
               (j==LINEAR && rails[i].regime.mode==QFT_LINEAR);
    int disabled=(d->itemState&ODS_DISABLED)!=0;
    COLORREF bg=disabled?RGB(241,242,239):chosen?RGB(27,91,97):RGB(230,236,234);
    if(d->itemState&ODS_SELECTED) bg=RGB(65,118,123);
    HDC dc=d->hDC;
    int saved=SaveDC(dc);
    SetDCBrushColor(dc,bg); FillRect(dc,&d->rcItem,(HBRUSH)GetStockObject(DC_BRUSH));
    SelectObject(dc,normal_font); SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,disabled?RGB(132,143,142):chosen?RGB(255,255,255):ink);
    wchar_t s[24];GetWindowTextW(d->hwndItem,s,24);
    RECT rect=d->rcItem;DrawTextW(dc,s,-1,&rect,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    if(d->itemState&ODS_FOCUS) {InflateRect(&rect,-3,-3);DrawFocusRect(dc,&rect);}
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
        SetTextColor(dc,id>=ID_BASE && (id-ID_BASE)%10==RANGE?muted:ink);
        SetBkColor(dc,background);return (LRESULT)paper;
    }
    case WM_DRAWITEM:
        if(wp>=ID_BASE) {paint_button((DRAWITEMSTRUCT*)lp);return TRUE;}break;
    case WM_COMMAND:{
        int id=LOWORD(wp)-ID_BASE;
        if(id<0 || id/10>=KNOBS || HIWORD(wp)!=BN_CLICKED) break;
        int i=id/10,j=id%10;
        if(j==DYADIC||j==LINEAR) inspector_set_mode(&rails[i],j==DYADIC?QFT_DYADIC:QFT_LINEAR);
        else if(j==HALF||j==TWICE) inspector_step(&rails[i],j==HALF?-1:1);
        else break;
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
