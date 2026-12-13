#ifndef QFT_INSPECTOR_H
#define QFT_INSPECTOR_H

#include <windows.h>
#include <stdint.h>
#include "qft_live_controls.h"

typedef struct {
    const char *source, *gesture;
    int before_linear, after_linear;
    double before_unit, after_unit, before_physical, after_physical;
    LARGE_INTEGER entered;
} InspectorEdit;

typedef struct {
    double value,unit,physical,position,band_left,band_right;
    int mode,octave,zero_band;
} InspectorMarkRail;
typedef struct {
    LARGE_INTEGER entered;
    const char *source;
    InspectorMarkRail rails[KNOBS];
} InspectorMark;
void qft_inspector_read_rails(InspectorMarkRail output[KNOBS]);
void qft_inspector_reset_rails(void);
void qft_inspector_generator_frame(unsigned id,double phase,double ratio,double shape,double extent,double u,double v);
enum { INSPECTOR_MARK_RESULT = WM_APP + 45 };
/* NULL reads the confirmed count. A non-NULL mark queues one record and returns
   the count already confirmed, or a negative value on failure. After writing,
   post INSPECTOR_MARK_RESULT with wParam=success and lParam=candidate ID. */
typedef int64_t (*InspectorMarkCallback)(HWND preview,const InspectorMark *mark);

typedef struct {
    HWND (*create)(HWND parent);
    void (*update)(HWND child,const double values[KNOBS],const InspectorEdit *edit);
    void (*transport)(HWND child,int restart);
    void (*visible)(HWND child,int visible);
    const unsigned *base_ids;
    unsigned base_count;
    int (*select_base)(HWND child,unsigned id);
    const unsigned *dial_ids;
    unsigned dial_count;
    void (*ready)(HWND child);
    void (*closing)(HWND child);
    unsigned batch_size;
    int (*advance)(HWND child,unsigned next_index);
    void (*reseed)(HWND child);
    /* Optional direct navigation by zero-based slot, independent of the model ID. */
    int (*jump)(HWND child,unsigned index);
    const wchar_t *(*item_name)(unsigned model_id);
} InspectorCanvas;

int qft_inspector_run(HINSTANCE instance,int show,const wchar_t *title,const InspectorCanvas *canvas);
int qft_inspector_run_ex(HINSTANCE instance,int show,const wchar_t *title,const InspectorCanvas *canvas,
                         int start_fullscreen,void (*fullscreen_changed)(HWND preview,int enabled));
int qft_inspector_run_marking(HINSTANCE instance,int show,const wchar_t *title,const InspectorCanvas *canvas,
                              int start_fullscreen,void (*fullscreen_changed)(HWND preview,int enabled),
                              InspectorMarkCallback mark);

#endif
