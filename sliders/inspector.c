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
#include "inspector_model.h"
#include "inspector_paint.h"
#include "qft_live_controls.h"

enum { TRACK, TOGGLE, PARTS };
enum { ID_BASE=1000, ID_DIAL=3000, DIAL_COLUMNS=3, DIAL_KEY=40, DIAL_PITCH=44 };
enum { ID_PANEL=2600, FULLSCREEN_COMMAND=0x1f10, HINT_TIMER=73 };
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
static int dial_count,selected_dial;
static HFONT dial_font;
static InspectorRail rails[KNOBS];
static UINT dpi=96;
static void (*fullscreen_changed)(HWND,int);
static struct {
    int active,open,hint;
    HWND panel,prior_focus;
    WINDOWPLACEMENT placement;
    LONG_PTR style,exstyle;
    int panel_left;
    POINT last_pointer;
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
    return dial_count ? ((dial_count+DIAL_COLUMNS-1)/DIAL_COLUMNS)*DIAL_PITCH+8 : 0;
}
static void set_dial_font(void) {
    HFONT font=CreateFontW(-dip(16),0,0,0,FW_SEMIBOLD,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,
                           DEFAULT_PITCH,L"Segoe UI");
    if(dial_font) DeleteObject(dial_font);
    dial_font=font;
}
static void caption_dial(int index) {
    wchar_t caption[48];
    swprintf(caption,sizeof caption/sizeof *caption,
             selected_dial==index?L"Base %u, selected":L"Select base %u",canvas->base_ids[index]);
    HWND key=GetDlgItem(main_window,ID_DIAL+index);
    SetWindowTextW(key,caption);
    InvalidateRect(key,NULL,FALSE);
}
static void select_dial(int index) {
    if(!canvas->select_base(canvas_window,canvas->base_ids[index]) || index==selected_dial) return;
    int old=selected_dial;
    selected_dial=index;
    if(old>=0) caption_dial(old);
    caption_dial(index);
}
static int is_slider_control(int id,int part) {
    int offset=id-ID_BASE;
    return offset>=0 && offset/10<rows && offset%10==part;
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
    if(dial_count) set_dial_font();
    for(int n=0;n<dial_count;++n) {
        if(!child(L"BUTTON",L"",WS_TABSTOP|BS_OWNERDRAW,ID_DIAL+n)) return 0;
        caption_dial(n);
    }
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
    int pad=dial_height();
    int header=screen.active?36:0;
    int pitch=max(1,min(52,(h-header-pad-24-group_gap)/rows));
    int first_center=header+pad+(h-header-pad-group_gap-pitch*(rows-1))/2;
    int controls_left=0;
    if(screen.active) {
        int width=min(w,max(240,min(384,w*2/5)));
        controls_left=w-width;
        screen.panel_left=dip(controls_left);
        if(screen.open)
            SetWindowPos(screen.panel,HWND_BOTTOM,screen.panel_left,0,r.right-screen.panel_left,r.bottom,SWP_NOACTIVATE);
        else
            SetWindowPos(screen.panel,HWND_BOTTOM,r.right-dip(148),dip(14),dip(148),dip(32),SWP_NOACTIVATE);
        /* Physical pixels cover the monitor, including the area beneath the controls. */
        SetWindowPos(canvas_window,HWND_BOTTOM,0,0,r.right,r.bottom,SWP_NOACTIVATE);
    } else if(canvas_window) {
        int side=max(1,min(h-36,w-max(250,w/3)-44));
        place(canvas_window,18,(h-side)/2,side,side);
        controls_left=side+24;
    }
    if(dial_count) {
        int cols=min(DIAL_COLUMNS,dial_count);
        int width=DIAL_KEY+(cols-1)*DIAL_PITCH;
        int x=controls_left+(w-controls_left-width)/2;
        int y=max(0,first_center-pitch/2-pad);
        for(int n=0;n<dial_count;++n)
            place(GetDlgItem(main_window,ID_DIAL+n),x+(n%DIAL_COLUMNS)*DIAL_PITCH,
                  y+(n/DIAL_COLUMNS)*DIAL_PITCH,DIAL_KEY,DIAL_KEY);
    }
    for(int n=0;n<rows;++n) {
        int i=order[n],y=first_center+n*pitch+(n>=FIELD_KNOBS?group_gap:0);
        int toggle_x=w-72;
        place(controls[i][TRACK],controls_left+24,y-16,toggle_x-controls_left-40,32);
        place(controls[i][TOGGLE],toggle_x,y-16,48,32);
    }
}
static void controls_visible(int visible) {
    int show=visible?SW_SHOWNA:SW_HIDE;
    for(int i=0;i<dial_count;++i) ShowWindow(GetDlgItem(main_window,ID_DIAL+i),show);
    for(int i=0;i<rows;++i) for(int j=0;j<PARTS;++j) ShowWindow(controls[order[i]][j],show);
}
static void show_panel(int open,int keyboard) {
    if(!screen.active) return;
    if(!open && GetCapture()) return;
    if(screen.open!=open || screen.hint) {
        KillTimer(main_window,HINT_TIMER);
        screen.open=open;screen.hint=0;
        if(!open && IsChild(main_window,GetFocus()) && GetFocus()!=canvas_window) SetFocus(canvas_window);
        layout();
        controls_visible(open);
        ShowWindow(screen.panel,open?SW_SHOWNA:SW_HIDE);
        InvalidateRect(screen.panel,NULL,TRUE);
    }
    if(open && keyboard)
        SetFocus(dial_count?GetDlgItem(main_window,ID_DIAL):controls[order[0]][TRACK]);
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
        screen.active=1;screen.open=0;screen.hint=1;
        SetWindowLongPtrW(main_window,GWL_STYLE,
            (screen.style & ~(LONG_PTR)(WS_OVERLAPPEDWINDOW|WS_MAXIMIZE|WS_MINIMIZE))|WS_POPUP);
        SetWindowLongPtrW(main_window,GWL_EXSTYLE,
            screen.exstyle & ~(LONG_PTR)(WS_EX_DLGMODALFRAME|WS_EX_WINDOWEDGE|WS_EX_CLIENTEDGE|WS_EX_STATICEDGE));
        SetFocus(canvas_window);
        controls_visible(0);
        fit_monitor(monitor);
        GetCursorPos(&screen.last_pointer);
        ScreenToClient(main_window,&screen.last_pointer);
        layout();
        ShowWindow(screen.panel,SW_SHOWNA);
        SetTimer(main_window,HINT_TIMER,2400,NULL);
    } else {
        KillTimer(main_window,HINT_TIMER);
        screen.active=screen.open=screen.hint=0;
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
static int fullscreen_key(HWND target,WPARAM key,LPARAM flags) {
    if(!fullscreen_changed) return 0;
    int repeated=(flags & ((LPARAM)1<<30))!=0;
    if(key==VK_F11 || (key==VK_ESCAPE && screen.active)) {
        if(!repeated) set_fullscreen(!screen.active);
        return 1;
    }
    if(key!=VK_TAB || !screen.active) return 0;
    int toggle=GetKeyState(VK_CONTROL)<0;
    if(toggle || !screen.open || target==canvas_window) {
        if(!repeated) show_panel(toggle?!screen.open:1,1);
        return 1;
    }
    HWND first=dial_count?GetDlgItem(main_window,ID_DIAL):controls[order[0]][TRACK];
    HWND last=controls[order[rows-1]][TOGGLE];
    if((GetKeyState(VK_SHIFT)<0 && target==first) || (GetKeyState(VK_SHIFT)>=0 && target==last)) {
        if(!repeated) show_panel(0,0);
        return 1;
    }
    return 0;
}
static void fullscreen_pointer(HWND target,WPARAM keys,LPARAM position) {
    if(!screen.active || GetCapture() || (keys&(MK_LBUTTON|MK_MBUTTON|MK_RBUTTON))) return;
    POINT point={GET_X_LPARAM(position),GET_Y_LPARAM(position)};
    MapWindowPoints(target,main_window,&point,1);
    if(point.x==screen.last_pointer.x && point.y==screen.last_pointer.y) return;
    screen.last_pointer=point;
    RECT r;GetClientRect(main_window,&r);
    if(!screen.open && point.x>=r.right-dip(8)) show_panel(1,0);
    else if(screen.open && target==canvas_window && point.x<screen.panel_left-dip(4)) show_panel(0,0);
}
static LRESULT CALLBACK screen_input(HWND w,UINT msg,WPARAM wp,LPARAM lp,UINT_PTR id,DWORD_PTR data) {
    (void)data;
    if(msg==WM_KEYDOWN && fullscreen_key(w,wp,lp)) return 0;
    if(msg==WM_MOUSEMOVE) fullscreen_pointer(w,wp,lp);
    if(w==screen.panel) {
        if(msg==WM_NCHITTEST) return HTCLIENT;
        if(msg==WM_LBUTTONUP && screen.hint) {show_panel(1,0);return 0;}
        if(msg==WM_ERASEBKGND) return 1;
        if(msg==WM_PAINT) {
            PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);
            RECT r;GetClientRect(w,&r);
            SetDCBrushColor(dc,QFT_PANEL_COLOR);FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
            r.bottom=min(r.bottom,dip(32));
            HGDIOBJ old=SelectObject(dc,dial_font?(HGDIOBJ)dial_font:GetStockObject(DEFAULT_GUI_FONT));
            SetTextColor(dc,RGB(187,194,204));SetBkMode(dc,TRANSPARENT);
            DrawTextW(dc,screen.open?L"Ctrl+Tab   Hide controls     Esc   Exit":L"Controls   Tab",-1,&r,
                      DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX);
            SelectObject(dc,old);EndPaint(w,&ps);return 0;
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
                int ok=1;
                EnumChildWindows(w,add_screen_input,(LPARAM)&ok);
                if(!ok) return -1;
                HMENU menu=GetSystemMenu(w,FALSE);
                AppendMenuW(menu,MF_SEPARATOR,0,NULL);
                AppendMenuW(menu,MF_STRING,FULLSCREEN_COMMAND,L"Full screen\tF11");
            }
            if(dial_count) select_dial(0);
            update_canvas(NULL);
        }
        return 0;
    case WM_GETMINMAXINFO:{
        MINMAXINFO *m=(MINMAXINFO*)lp;
        m->ptMinTrackSize=screen.active?(POINT){1,1}:
            (POINT){dip(canvas?640:480),dip(canvas?402+dial_height():318)};
        return 0;
    }
    case WM_DPICHANGED:{
        dpi=HIWORD(wp);RECT *r=(RECT*)lp;
        if(dial_count) set_dial_font();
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
        if(fullscreen_key(w,wp,lp)) return 0;
        break;
    case WM_TIMER:
        if(wp==HINT_TIMER && screen.active && screen.hint) {
            KillTimer(w,HINT_TIMER);
            screen.hint=0;
            ShowWindow(screen.panel,SW_HIDE);
            return 0;
        }
        break;
    case WM_SIZE:
        if(wp!=SIZE_MINIMIZED && controls[order[rows-1]][TOGGLE]) layout();
        if(canvas_window) canvas->visible(canvas_window,wp!=SIZE_MINIMIZED && IsWindowVisible(w));
        return 0;
    case WM_SHOWWINDOW:
        if(canvas_window) canvas->visible(canvas_window,wp && !IsIconic(w));
        break;
    case WM_DRAWITEM:{
        const DRAWITEMSTRUCT *d=(const DRAWITEMSTRUCT*)lp;
        if(!d || d->CtlType!=ODT_BUTTON || d->CtlID!=(UINT)wp) break;
        int id=(int)d->CtlID;
        if(id>=ID_DIAL && id<ID_DIAL+dial_count) {
            int n=id-ID_DIAL;
            int focus=(d->itemState&ODS_FOCUS) && !(d->itemState&ODS_NOFOCUSRECT);
            inspector_paint_base(d->hDC,d->rcItem,dpi,canvas->base_ids[n],dial_font,
                                 selected_dial==n,focus,(d->itemState&ODS_SELECTED)!=0);
            return TRUE;
        }
        if(is_slider_control(id,TOGGLE)) {paint_button(d);return TRUE;}
        break;
    }
    case WM_COMMAND:{
        int id=LOWORD(wp);
        if(HIWORD(wp)!=BN_CLICKED || !lp || (HWND)lp!=GetDlgItem(w,id)) break;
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
        if(dial_font) {DeleteObject(dial_font);dial_font=NULL;}
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(w,msg,wp,lp);
}
int qft_inspector_run_ex(HINSTANCE inst,int show,const wchar_t *title,const InspectorCanvas *content,
                         int start_fullscreen,void (*on_fullscreen)(HWND,int)) {
    canvas=content;
    fullscreen_changed=content?on_fullscreen:NULL;
    screen.active=screen.open=screen.hint=0;
    screen.panel=NULL;
    if(canvas && canvas->base_count &&
       (!canvas->base_ids || !canvas->select_base || canvas->base_count>65536u-ID_DIAL)) return 1;
    dial_count=canvas?(int)canvas->base_count:0;
    selected_dial=-1;
    canvas_window=NULL;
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
        RECT size={0,0,dip(1040),dip(max(548,380+dial_height()))};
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
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0) {
        if(m.message==WM_KEYDOWN && (m.hwnd==w || IsChild(w,m.hwnd)) &&
           fullscreen_key(m.hwnd,m.wParam,m.lParam)) continue;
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

int qft_inspector_run(HINSTANCE inst,int show,const wchar_t *title,const InspectorCanvas *content) {
    return qft_inspector_run_ex(inst,show,title,content,0,NULL);
}
