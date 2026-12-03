#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "../sliders/inspector.h"
#include "live_preview.h"
#include "model_catalogue.h"

static void apply_controls(HWND preview,const double values[KNOBS],const InspectorEdit *edit) {
    QftVisualSettings state={
        .depth=(unsigned)values[DEPTH],
        .phase=values[PHASE],
        .linear_gain=values[LINEAR_GAIN],
        .quadratic_gain=values[QUADRATIC_GAIN],
        .dual_gain=values[DUAL_GAIN],
        .hue=values[HUE],
        .exposure=values[EXPOSURE],
        .shear_reversal=values[SHEAR_REVERSAL]
    };
    qft_preview_controls(preview,&state,values[TIME_FREQUENCY],values[TIME_RADIUS],values[TIME_ANGLE],edit);
}

/* The HIP compiler reads the device source and the shared orbit headers from
   the checkout. Explorer shortcuts and direct launches can have any cwd. */
static int enter_project_directory(void) {
    wchar_t path[32768];
    DWORD count=GetModuleFileNameW(NULL,path,32768);
    if(!count || count>=32768) return 0;
    wchar_t *filename=wcsrchr(path,L'\\');
    if(!filename) return 0;
    *filename=0;
    wchar_t *build_directory=wcsrchr(path,L'\\');
    if(!build_directory) return 0;
    build_directory[1]=0;
    return SetCurrentDirectoryW(path) && GetFileAttributesW(L"visual\\bench_qft.hip")!=INVALID_FILE_ATTRIBUTES;
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE previous,PWSTR command,int show) {
    (void)previous;
    int start_fullscreen=1;
    while(command && *command) {
        command+=wcsspn(command,L" \t");
        size_t token=wcscspn(command,L" \t"),length=token;
        const wchar_t *arg=command;
        if(length>=2 && arg[0]==L'"' && arg[length-1]==L'"') {++arg;length-=2;}
        if(length==6 && !wcsncmp(arg,L"--loop",length)) knobs[TIME_RADIUS].value=.5;
        if(length==12 && !wcsncmp(arg,L"--fullscreen",length)) start_fullscreen=1;
        if(length==10 && !wcsncmp(arg,L"--windowed",length)) start_fullscreen=0;
        command+=token;
    }
    if(!enter_project_directory()) {
        MessageBoxW(NULL,L"Open the explorer from the project's build folder so it can load the GPU source.",
                    L"QFT explorer",MB_OK|MB_ICONERROR);
        return 1;
    }
    const InspectorCanvas canvas={
        .create=qft_preview_create,.update=apply_controls,
        .transport=qft_preview_transport,.visible=qft_preview_visible,
        .base_ids=qft_preview_base_ids,.base_count=qft_preview_base_count,.select_base=qft_preview_select_base
    };
    return qft_inspector_run_marking(instance,show,qft_model_info(qft_preview_base_ids[0])->views[0].title,&canvas,
                                     start_fullscreen,qft_preview_fullscreen,qft_preview_mark);
}
