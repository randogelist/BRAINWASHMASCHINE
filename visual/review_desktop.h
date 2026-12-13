#ifndef QFT_REVIEW_DESKTOP_H
#define QFT_REVIEW_DESKTOP_H
#include <shobjidl.h>
#include <stdio.h>
/* Optional. Only move our own top-level window to a pre-existing requested desktop. */
static void place_review_window(HWND w) {
    wchar_t text[64],filename[96];
    DWORD n=GetEnvironmentVariableW(L"QFT_REVIEW_DESKTOP",text,64);
    if(!n || n>=64)return;
    GUID desktop,actual={0};
    if(FAILED(CLSIDFromString(text,&desktop)))return;
    HRESULT init=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED);
    IVirtualDesktopManager *manager=NULL;
    const CLSID cls={0xaa509086,0x5ca9,0x4c25,{0x8f,0x95,0x58,0x9d,0x3c,0x07,0xb4,0x8a}};
    const IID iid={0xa5cd92ff,0x29be,0x454c,{0x8d,0x04,0xd8,0x28,0x79,0xfb,0x3f,0x1b}};
    HRESULT hr=CoCreateInstance(&cls,NULL,CLSCTX_ALL,&iid,(void **)&manager);
    if(SUCCEEDED(hr)) {
        hr=manager->lpVtbl->MoveWindowToDesktop(manager,w,&desktop);
        if(SUCCEEDED(hr))hr=manager->lpVtbl->GetWindowDesktopId(manager,w,&actual);
        manager->lpVtbl->Release(manager);
    }
    int matched=SUCCEEDED(hr) && IsEqualGUID(&desktop,&actual);
    if(SUCCEEDED(init))CoUninitialize();
    swprintf(filename,96,L"build\\desktop-%lu.txt",(unsigned long)GetCurrentProcessId());
    FILE *f=_wfopen(filename,L"w");
    if(f) {
        fprintf(f,"desktop_verified=%d\nresult=%08lx\n",matched,(unsigned long)hr);
        fclose(f);
    }
}
#endif
