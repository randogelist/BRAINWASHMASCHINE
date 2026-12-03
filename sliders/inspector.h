#ifndef QFT_INSPECTOR_H
#define QFT_INSPECTOR_H

#include <windows.h>
#include "qft_live_controls.h"

typedef struct {
    const char *source, *gesture;
    int before_linear, after_linear;
    double before_unit, after_unit, before_physical, after_physical;
    LARGE_INTEGER entered;
} InspectorEdit;

typedef struct {
    HWND (*create)(HWND parent);
    void (*update)(HWND child,const double values[KNOBS],const InspectorEdit *edit);
    void (*transport)(HWND child,int restart);
    void (*visible)(HWND child,int visible);
    const unsigned *base_ids;
    unsigned base_count;
    int (*select_base)(HWND child,unsigned id);
} InspectorCanvas;

int qft_inspector_run(HINSTANCE instance,int show,const wchar_t *title,const InspectorCanvas *canvas);
int qft_inspector_run_ex(HINSTANCE instance,int show,const wchar_t *title,const InspectorCanvas *canvas,
                         int start_fullscreen,void (*fullscreen_changed)(HWND preview,int enabled));

#endif
