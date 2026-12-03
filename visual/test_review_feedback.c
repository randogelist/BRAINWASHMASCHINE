#define WIN32_LEAN_AND_MEAN
#include "review_feedback.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { SAVE, SKIP, CLOSE, NO_STORE };
static int action,seen;

static void check(int ok,const char *label) {
    if (!ok) {fprintf(stderr,"FAIL feedback: %s\n",label);exit(1);}
}

static VOID CALLBACK respond(HWND window,UINT message,UINT_PTR timer,DWORD now) {
    (void)window;(void)message;(void)now;
    HWND dialog=FindWindowW(L"#32770",L"Fractal feedback");
    HWND edit=dialog?GetDlgItem(dialog,1001):NULL;
    if (!edit) return;
    KillTimer(NULL,timer);
    check(FindWindowExW(dialog,NULL,L"Static",L"What stood out to you about Linked Twist?")!=NULL,
          "candidate-specific question");
    HWND save=GetDlgItem(dialog,IDOK);
    check(!IsWindowEnabled(save),"empty answer");
    SendMessageW(edit,EM_REPLACESEL,TRUE,(LPARAM)L" \t\r\n\x2003");
    check(!IsWindowEnabled(save),"Unicode whitespace");
    SendMessageW(edit,EM_SETSEL,0,-1);
    SendMessageW(edit,EM_REPLACESEL,TRUE,(LPARAM)L"  Fraktal \x03bb\r\n\xd83c\xdf00");
    check((IsWindowEnabled(save)!=0)==(action!=NO_STORE),"save availability");
    seen++;
    if (action==SAVE) SendMessageW(save,BM_CLICK,0,0);
    else if (action==CLOSE) SendMessageW(dialog,WM_CLOSE,0,0);
    else SendMessageW(GetDlgItem(dialog,IDCANCEL),BM_CLICK,0,0);
}

int main(void) {
    wchar_t original[MAX_PATH],temp[MAX_PATH],root[MAX_PATH],desktop_name[64];
    check(GetCurrentDirectoryW(MAX_PATH,original)>0 && GetTempPathW(MAX_PATH,temp)>0,"temp path");
    swprintf(desktop_name,64,L"qft-feedback-%lu-%llu",(unsigned long)GetCurrentProcessId(),
             (unsigned long long)GetTickCount64());
    check(swprintf(root,MAX_PATH,L"%ls%ls",temp,desktop_name)>0 &&
          CreateDirectoryW(root,NULL) && SetCurrentDirectoryW(root),"private working directory");
    HDESK prior=GetThreadDesktop(GetCurrentThreadId());
    HDESK hidden=CreateDesktopW(desktop_name,NULL,NULL,0,GENERIC_ALL,NULL);
    check(hidden && SetThreadDesktop(hidden),"private desktop");
    FILE *f=fopen("session-a.json","wb");
    check(f && fclose(f)==0,"session record");
    f=fopen("session-b.json","wb");
    check(f && fclose(f)==0,"second session");
    HINSTANCE instance=GetModuleHandleW(NULL);
    SetEnvironmentVariableW(L"QFT_REVIEW_PROMPT",L"0");
    qft_review_feedback(instance,L"Linked Twist",L"session-a.json");
    SetEnvironmentVariableW(L"QFT_REVIEW_PROMPT",NULL);
    for (action=SAVE;action<=NO_STORE;++action) {
        int before=seen;
        UINT_PTR timer=SetTimer(NULL,0,25,respond);
        check(timer!=0,"dialog response timer");
        qft_review_feedback(instance,L"Linked Twist",
                            action==NO_STORE?NULL:action==SAVE?L"session-a.json":L"session-b.json");
        KillTimer(NULL,timer);
        check(seen==before+1,"native dialog shown");
    }
    const char expected[]="  Fraktal \xce\xbb\r\n\xf0\x9f\x8c\x80";
    char content[sizeof expected];
    f=fopen("session-a.feedback.txt","rb");
    check(f && fread(content,1,sizeof content,f)==sizeof expected-1 && !ferror(f) &&
          !memcmp(content,expected,sizeof expected-1) && fclose(f)==0,"exact multiline UTF-8 reply");
    check(GetFileAttributesW(L"session-b.feedback.txt")==INVALID_FILE_ATTRIBUTES,"skip and close save nothing");
    check(DeleteFileW(L"session-a.feedback.txt") && DeleteFileW(L"session-a.json") &&
          DeleteFileW(L"session-b.json") && SetCurrentDirectoryW(original) &&
          RemoveDirectoryW(root),"no uncommitted reply files");
    check(SetThreadDesktop(prior) && CloseDesktop(hidden),"release private desktop");
    puts("PASS native review dialog: Unicode reply, session isolation, optional skip, close, missing store");
    return 0;
}
