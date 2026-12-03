#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "../sliders/inspector.h"
#include "live_preview.h"

static void apply_controls(HWND preview,const double values[KNOBS],const InspectorEdit *edit) {
    QftVisualSettings state={
        .depth=(unsigned)values[DEPTH],
        .phase=values[PHASE],
        .linear_gain=values[LINEAR_GAIN],
        .quadratic_gain=values[QUADRATIC_GAIN],
        .dual_gain=values[DUAL_GAIN],
        .hue=values[HUE],
        .exposure=values[EXPOSURE]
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
    if(command) {
        command+=wcsspn(command,L" \t");
        size_t length=wcslen(command);
        while(length && (command[length-1]==L' ' || command[length-1]==L'\t')) --length;
        if(length==wcslen(L"--loop") && wcsncmp(command,L"--loop",length)==0)
            knobs[TIME_RADIUS].value=.5;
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
    return qft_inspector_run(instance,show,L"QFT explorer \u00b7 Contours",&canvas);
}
