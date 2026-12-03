/* Exercise actual Next/Finish button clicks and snapshot writes on a private
   Win32 desktop. Run from the project root after building the explorer. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "model_catalogue.h"
#include "review_batch.h"

enum { PATH_CAP=2048, RECORD_CAP=32768, MARK_ID=2700, NEXT_ID=2702, RESEED_ID=2703 };
static wchar_t explorer[PATH_CAP],desktop_name[64],run_dir[PATH_CAP];
static HDESK desktop;
static unsigned failures;

static int check(int ok,const char *label) {
    if (!ok) {
        ++failures;
        fprintf(stderr,"FAIL %s\n",label);
    }
    return ok;
}

static int read_record(const wchar_t *path,char text[RECORD_CAP]) {
    FILE *f=_wfopen(path,L"rb");
    if (!f) return 0;
    size_t n=fread(text,1,RECORD_CAP-1,f);
    int ok=!ferror(f) && n<RECORD_CAP-1;
    fclose(f);
    text[n]=0;
    return ok;
}

static int read_field(const char *record,const char *key,char *value,size_t capacity) {
    size_t len=strlen(key);
    for (const char *p=record;*p;) {
        size_t width=strcspn(p,"\r\n");
        if (width>len && !strncmp(p,key,len) && p[len]=='=') {
            size_t size=width-len-1;
            if (size>=capacity) return 0;
            memcpy(value,p+len+1,size);
            value[size]=0;
            return 1;
        }
        p+=width;
        p+=strspn(p,"\r\n");
    }
    return 0;
}

static int equals_field(const char *record,const char *key,const char *expected) {
    char value[192];
    return expected && read_field(record,key,value,sizeof value) && !strcmp(value,expected);
}

typedef struct { DWORD pid; HWND window; } SearchWindow;

static BOOL CALLBACK find_window(HWND window,LPARAM data) {
    SearchWindow *search=(SearchWindow *)data;
    DWORD pid;
    GetWindowThreadProcessId(window,&pid);
    if (pid==search->pid && GetDlgItem(window,MARK_ID) && GetDlgItem(window,2000)) {
        search->window=window;
        return FALSE;
    }
    return TRUE;
}

static int send_control(HWND w,UINT msg,WPARAM wp,LPARAM lp) {
    DWORD_PTR result;
    return w && SendMessageTimeoutW(w,msg,wp,lp,SMTO_BLOCK|SMTO_ABORTIFHUNG,15000,&result);
}

static int caption_has(HWND w,const wchar_t *fragment) {
    wchar_t text[192]={0};
    return send_control(w,WM_GETTEXT,192,(LPARAM)text) && wcsstr(text,fragment)!=NULL;
}

static int locate_tier(const wchar_t *reviews,unsigned model,wchar_t path[PATH_CAP]) {
    const char *tag=qft_model_info(model)->operator_tag;
    wchar_t pattern[PATH_CAP];
    swprintf(pattern,PATH_CAP,L"%ls\\%hs\\session-*.b-tier.txt",reviews,tag);
    WIN32_FIND_DATAW entry;
    HANDLE search=FindFirstFileW(pattern,&entry);
    if (search==INVALID_HANDLE_VALUE) return 0;
    swprintf(path,PATH_CAP,L"%ls\\%hs\\%ls",reviews,tag,entry.cFileName);
    int unique=!FindNextFileW(search,&entry);
    FindClose(search);
    return unique;
}

static int await_item(const wchar_t *reviews,unsigned model,wchar_t path[PATH_CAP]) {
    ULONGLONG until=GetTickCount64()+15000;
    char record[RECORD_CAP];
    do {
        if (locate_tier(reviews,model,path) && read_record(path,record) &&
            equals_field(record,"status","open") && strstr(record,"[initial]")) return 1;
        Sleep(20);
    } while (GetTickCount64()<until);
    return 0;
}

static int edit_twice(HWND parent) {
    HWND rail=GetDlgItem(parent,1040);
    RECT r;
    if (!GetClientRect(rail,&r) || r.right<20) return 0;
    for (unsigned i=0;i<2;++i) {
        LPARAM at=MAKELPARAM((i?3:1)*r.right/4,r.bottom/2);
        if (!send_control(rail,WM_LBUTTONDOWN,MK_LBUTTON,at) || !send_control(rail,WM_LBUTTONUP,0,at)) return 0;
        if (!i) Sleep(100);
    }
    return 1;
}

static void verify_marks(const wchar_t *marks,const char *tag,const char *record,const char *session,unsigned expected,int seeded) {
    wchar_t pattern[PATH_CAP],path[PATH_CAP];
    swprintf(pattern,PATH_CAP,L"%ls\\%hs\\mark-*",marks,tag);
    WIN32_FIND_DATAW entry;
    HANDLE search=FindFirstFileW(pattern,&entry);
    unsigned found=0,before_count=0,after_count=0;
    char first[17]="",last[17]="",history[17]="",before[40],after[40],settings[RECORD_CAP]="";
    if (seeded) {
        const char *initial=strstr(record,"[initial]"),*final=strstr(record,"[final]"),*events=strstr(record,"[reseeds]");
        check(initial && final && events && read_field(initial,"seed",first,sizeof first) &&
              read_field(final,"seed",last,sizeof last) && read_field(events,"reseed",history,sizeof history) &&
              strlen(first)==16 && strlen(last)==16 && strspn(first,"0123456789abcdef")==16 &&
              strspn(last,"0123456789abcdef")==16 && strcmp(first,last) && !strcmp(history,last) &&
              equals_field(events,"reseed_count","1") && strstr(events,"reseed_utc=\"") &&
              equals_field(final,"paused","1"),"initial, final, and timestamped reseed records");
        snprintf(before,sizeof before,"\"seed\": \"%s\"",first);
        snprintf(after,sizeof after,"\"seed\": \"%s\"",last);
    }
    if (search!=INVALID_HANDLE_VALUE) {
        do {
            if (!(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)) continue;
            char mark[224],id[192],json[RECORD_CAP];
            snprintf(mark,sizeof mark,"\nmark=%.160ls\n",entry.cFileName);
            snprintf(id,sizeof id,"\"presentation_id\": \"%s\"",session);
            swprintf(path,PATH_CAP,L"%ls\\%hs\\%ls\\snapshot.json",marks,tag,entry.cFileName);
            int matched=strstr(record,mark) && read_record(path,json) && strstr(json,id);
            check(matched,"mark and manifest refer to the same presentation");
            if (matched && seeded) {
                before_count+=strstr(json,before)!=NULL;
                after_count+=strstr(json,after)!=NULL;
                const char *state=strstr(json,"\"width\":");
                check(state && strstr(state,"\"paused\": true, \"running\": false"),"paused mark");
                if (state) {
                    if (*settings) check(!strcmp(state,settings),"reseed preserves viewport, view, loop phase and all slider fields");
                    else strcpy(settings,state);
                }
            }
            swprintf(path,PATH_CAP,L"%ls\\%hs\\%ls\\preview.png",marks,tag,entry.cFileName);
            check(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES,"snapshot image committed with metadata");
            ++found;
        } while (FindNextFileW(search,&entry));
        FindClose(search);
    }
    check(found==expected,"number of marks in candidate registry");
    if (seeded) check(before_count==1 && after_count==1,"immediate pre- and post-reseed marks use independent seeds");
}

static void verify_session(const wchar_t *reviews,const wchar_t *marks,const QftReviewBatch *batch,unsigned index,unsigned expected_marks,
                           int edited,const char *reason,char batch_id[96]) {
    char record[RECORD_CAP],id[96],number[48],span[64];
    wchar_t path[PATH_CAP];
    unsigned model=batch->ids[index];
    if (!check(locate_tier(reviews,model,path) && read_record(path,record) &&
               read_field(record,"presentation_id",id,sizeof id),"final presentation record")) return;
    if (!index) strcpy(batch_id,id);
    const char *tag=qft_model_info(model)->operator_tag;
    check(equals_field(record,"status","closed") && equals_field(record,"candidate",tag) &&
          equals_field(record,"operator_revision",qft_candidate_revision(model)) &&
          equals_field(record,"batch_id",batch_id) && equals_field(record,"close_reason",reason),"batch and close identity");
    snprintf(number,sizeof number,"%u",index+1);
    char size[16];
    snprintf(size,sizeof size,"%u",batch->size);
    check(equals_field(record,"batch_index",number) && equals_field(record,"batch_size",size),"batch position");
    snprintf(number,sizeof number,"%u",expected_marks);
    check(equals_field(record,"count",number),"per-presentation mark count");
    check(read_field(record,"slider_input_count",number,sizeof number) &&
          read_field(record,"slider_span_ms",span,sizeof span) &&
          (edited ? atoi(number)>=2 && atof(span)>=90. : !strcmp(number,"0") && !strcmp(span,"null")),
          "per-presentation slider timing");
    const char *initial=strstr(record,"[initial]");
    check(initial && equals_field(initial,"view","0") && equals_field(initial,"depth","16") &&
          equals_field(initial,"quadratic_gain","1") && equals_field(initial,"paused","0"),"fresh initial view, depth, transport and slider");
    verify_marks(marks,tag,record,id,expected_marks,qft_base_is_seeded(model));
    swprintf(path,PATH_CAP,L"%ls\\%hs\\%hs.json",reviews,tag,id);
    check(read_record(path,record) && strstr(record,id) && strstr(record,reason),"closed JSON accompanies text record");
}

static void run_review(const wchar_t *trial,const QftReviewBatch *batch,const wchar_t *option,int early) {
    wchar_t root[PATH_CAP],reviews[PATH_CAP],marks[PATH_CAP];
    swprintf(root,PATH_CAP,L"%ls\\%ls",run_dir,trial);
    if (!check(CreateDirectoryW(root,NULL),"fresh isolated review directory")) return;
    swprintf(reviews,PATH_CAP,L"%ls\\reviews",root);
    swprintf(marks,PATH_CAP,L"%ls\\marks",root);
    if (!check(SetEnvironmentVariableW(L"QFT_REVIEW_DIR",reviews) &&
               SetEnvironmentVariableW(L"QFT_SNAPSHOT_DIR",marks),"isolated registries")) return;
    STARTUPINFOW startup={.cb=sizeof startup,.lpDesktop=desktop_name};
    PROCESS_INFORMATION process={0};
    wchar_t cmd[PATH_CAP+32];
    swprintf(cmd,PATH_CAP+32,L"\"%ls\" %ls",explorer,option);
    if (!check(CreateProcessW(explorer,cmd,NULL,NULL,FALSE,0,NULL,NULL,&startup,&process),"start native explorer")) return;
    SearchWindow search={.pid=process.dwProcessId};
    ULONGLONG until=GetTickCount64()+12000;
    while (!search.window && GetTickCount64()<until && WaitForSingleObject(process.hProcess,0)==WAIT_TIMEOUT) {
        EnumDesktopWindows(desktop,find_window,(LPARAM)&search);
        if (!search.window) Sleep(25);
    }
    HWND w=search.window;
    const unsigned items=early?1:batch->size;
    const unsigned edit_index=batch->size>1?1:0;
    unsigned expected[QFT_REVIEW_MAX_ITEMS]={0,2,1,1,1};
    char item_seeds[QFT_REVIEW_MAX_ITEMS][17]={{0}};
    if (early) expected[0]=1;
    else expected[edit_index]=2;
    for (unsigned index=0;w && index<items;++index) {
        wchar_t tier[PATH_CAP],position[24];
        unsigned model=batch->ids[index];
        if (!check(await_item(reviews,model,tier),"new candidate presented before action")) break;
        swprintf(position,24,L"%u/%u",index+1,batch->size);
        HWND next=GetDlgItem(w,NEXT_ID),mark=GetDlgItem(w,MARK_ID);
        HWND reseed=GetDlgItem(w,RESEED_ID);
        int seeded=qft_base_is_seeded(model);
        check(seeded?(IsWindowVisible(reseed) && IsWindowEnabled(reseed) && caption_has(reseed,L"Reseed")):!reseed,
              "Reseed is exclusive to seeded candidates");
        if (seeded) {
            char record[RECORD_CAP];
            check(read_record(tier,record) && read_field(record,"seed",item_seeds[index],sizeof item_seeds[index]),
                  "fresh seed published at presentation");
            for (unsigned j=0;j<index;++j) check(strcmp(item_seeds[j],item_seeds[index])!=0,"each presentation draws a fresh seed");
        }
        check(IsWindowVisible(next) && IsWindowEnabled(next) && caption_has(next,position) &&
              caption_has(next,index+1==batch->size?L"Finish":L"Next") && caption_has(mark,L"0"),"visible Next/Finish and fresh score");
        check(caption_has(w,qft_model_info(model)->views[0].title),"title identifies current candidate and starting view");
        if (!early) {
            HWND canvas=GetDlgItem(w,2000);
            unsigned clicks=index==edit_index?4:3;
            for (unsigned view=1;view<=clicks;++view) {
                check(send_control(canvas,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(100,100)) &&
                      send_control(canvas,WM_LBUTTONUP,0,MAKELPARAM(100,100)) &&
                      caption_has(w,qft_model_info(model)->views[view%3].title),"click image cycles current candidate views");
            }
            if (index==edit_index) check(edit_twice(w),"apply two real slider inputs");
        }
        if (seeded) {
            expected[index]=2;
            check(send_control(GetDlgItem(w,2000),WM_KEYDOWN,VK_SPACE,0),"pause before reseed");
            check(send_control(mark,BM_CLICK,0,0),"mark previous seed");
            check(index==1?send_control(w,WM_KEYDOWN,'R',0):send_control(reseed,BM_CLICK,0,0),"apply new seed");
            check(send_control(mark,BM_CLICK,0,0),"mark new seed before advancing");
        } else for (unsigned i=0;i<expected[index];++i) check(send_control(mark,BM_CLICK,0,0),"press Mark");
        /* Advance immediately, before the asynchronously encoded marks finish. */
        if (early && index+1==items) PostMessageW(w,WM_CLOSE,0,0);
        else if (!check(send_control(next,BM_CLICK,0,0),"press Next or Finish")) break;
    }
    if (!check(w!=NULL,"isolated inspector window") ||
        !check(WaitForSingleObject(process.hProcess,12000)==WAIT_OBJECT_0,"native renderer finished")) {
        TerminateProcess(process.hProcess,1);
        WaitForSingleObject(process.hProcess,2000);
    }
    DWORD exit_code=1;
    GetExitCodeProcess(process.hProcess,&exit_code);
    if (exit_code) fprintf(stderr,"Batch %ls PID %lu exit code 0x%08lx\n",trial,(unsigned long)process.dwProcessId,(unsigned long)exit_code);
    check(exit_code==0,"normal process exit");
    CloseHandle(process.hThread);CloseHandle(process.hProcess);
    char batch_id[96]={0};
    for (unsigned i=0;i<items;++i) {
        const char *reason=i+1<items?"next":early?"closed":"finish";
        verify_session(reviews,marks,batch,i,expected[i],!early && i==edit_index,reason,batch_id);
    }
    for (unsigned i=items;i<batch->size;++i) {
        wchar_t path[PATH_CAP];
        check(!locate_tier(reviews,batch->ids[i],path),"early close leaves unseen candidates unpresented");
    }
}

int wmain(void) {
    wchar_t root[PATH_CAP];
    DWORD n=GetFullPathNameW(L"build",PATH_CAP,root,NULL);
    if (!n || n>=PATH_CAP-120) return 1;
    swprintf(explorer,PATH_CAP,L"%ls\\qft_explorer.exe",root);
    swprintf(run_dir,PATH_CAP,L"%ls\\batch-review-test-%lu-%llu",root,(unsigned long)GetCurrentProcessId(),
             (unsigned long long)GetTickCount64());
    swprintf(desktop_name,64,L"QftBatchTest%lu",(unsigned long)GetCurrentProcessId());
    if (!CreateDirectoryW(run_dir,NULL) || !SetEnvironmentVariableW(L"QFT_REVIEW_PROMPT",L"0") ||
        !SetEnvironmentVariableW(L"QFT_PREVIEW_METRICS",L"0")) return 1;
    HDESK original=GetThreadDesktop(GetCurrentThreadId());
    desktop=CreateDesktopW(desktop_name,NULL,NULL,0,GENERIC_ALL,NULL);
    if (!desktop || !SetThreadDesktop(desktop)) return 1;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    run_review(L"complete",&qft_review_seeded,L"",0);
    run_review(L"early",&qft_review_seeded,L"",1);
    run_review(L"archive-04",&qft_review_dynamics,L"--batch-04",0);
    run_review(L"archive-03",&qft_review_admission,L"--batch-03",0);
    run_review(L"archive-02",&qft_review_structures,L"--batch-02",0);
    SetThreadDesktop(original);CloseDesktop(desktop);
    printf("%s batch GUI, isolated records in %ls\n",failures?"FAIL":"PASS",run_dir);
    return failures?1:0;
}
