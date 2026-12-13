/* Build as a standalone C17 -municode test from the project root.
   Reuse the private-desktop controls and text/snapshot readers. */
#define wmain qft_other_batch_tests
#include "test_batch_gui.c"
#undef wmain
#include "../logic/zg_parameters.h"
#include "zg_gallery.h"

_Static_assert(ZG_GALLERY_COUNT==100 && QFT_REVIEW_MAX_ITEMS>=100,"100 gallery slots");
static wchar_t gallery_reviews[PATH_CAP],gallery_marks[PATH_CAP];
static const unsigned slots[]={0,1,0,72,99};
enum { VISITS=sizeof slots/sizeof slots[0], EDITED=1 };
static char sessions[VISITS][96];
static const char *const keys[]={"phase","linear_gain","quadratic_gain","dual_gain"};

static ZgParameters visit_controls(unsigned visit,int after_edit) {
    ZgParameters p=zg_gallery_parameters(slots[visit]);
    if (after_edit && visit==EDITED) {
        ZgRange shape=zg_limits(zg_gallery_id(slots[visit])).shape;
        p.shape=p.shape==shape.lo ? shape.hi : shape.lo;
    }
    return p;
}

/* Model tags repeat in this gallery. A revisit must create a new open
   session, even when the previous PNG writer has not yet finished. */
static int await_gallery(unsigned visit,HANDLE process) {
    unsigned index=slots[visit],model=zg_gallery_id(index);
    wchar_t glob[PATH_CAP],path[PATH_CAP];
    const char *tag=qft_model_info(model)->operator_tag;
    char record[RECORD_CAP],ordinal[16];
    snprintf(ordinal,sizeof ordinal,"%u",index+1);
    swprintf(glob,PATH_CAP,L"%ls\\%hs\\session-*.b-tier.txt",gallery_reviews,tag);
    ULONGLONG until=GetTickCount64()+15000;
    do {
        WIN32_FIND_DATAW entry;
        HANDLE search=FindFirstFileW(glob,&entry);
        if (search!=INVALID_HANDLE_VALUE) {
            do {
                swprintf(path,PATH_CAP,L"%ls\\%hs\\%ls",gallery_reviews,tag,entry.cFileName);
                if (!read_record(path,record) || !equals_field(record,"status","open") ||
                    !equals_field(record,"batch_index",ordinal) || !strstr(record,"[initial]")) continue;
                if (!read_field(record,"presentation_id",sessions[visit],sizeof sessions[visit])) continue;
                int fresh=1;
                for (unsigned j=0;j<visit;++j)
                    if (!strcmp(sessions[j],sessions[visit])) fresh=0;
                if (!fresh) continue;
                FindClose(search);
                return equals_field(record,"batch_size","100") && equals_field(record,"batch_id",sessions[0]) &&
                       equals_field(record,"candidate",tag) &&
                       equals_field(record,"operator_revision",qft_candidate_revision(model));
            } while (FindNextFileW(search,&entry));
            FindClose(search);
        }
    } while (GetTickCount64()<until && WaitForSingleObject(process,25)==WAIT_TIMEOUT);
    fprintf(stderr,"No new session for %u/100\n",index+1);
    return 0;
}

static void gallery_controls(unsigned visit,int edited,HWND w,const char *state,const char *json) {
    ZgLimits l=zg_limits(zg_gallery_id(slots[visit]));
    ZgParameters p=visit_controls(visit,edited);
    const int knob[]={PHASE,LINEAR_GAIN,QUADRATIC_GAIN,DUAL_GAIN};
    const ZgRange ranges[]={l.phase,l.ratio,l.shape,l.extent};
    const double values[]={p.phase,p.ratio,p.shape,p.extent};
    if (w) check(caption_has(GetDlgItem(w,2800+DEPTH),L"Depth  16"),"gallery depth");
    for (unsigned i=0;i<4;++i) {
        if (w) {
            wchar_t name[64],text[96];
            swprintf(name,64,L"%hs",ranges[i].name);
            swprintf(text,96,L"%ls  %.5g",name,values[i]);
            HWND caption=GetDlgItem(w,2800+knob[i]);
            if (!check(IsWindowVisible(caption) && caption_has(caption,text) &&
                       caption_has(GetDlgItem(w,1000+10*knob[i]),name),"gallery rail label and physical value"))
                fprintf(stderr,"Expected %ls at %u/100\n",text,slots[visit]+1);
        }
        if (state) {
            char label[64],object[64],rail[64],value[64];
            snprintf(label,sizeof label,"object.%s.name",keys[i]);
            snprintf(object,sizeof object,"object.%s.physical",keys[i]);
            snprintf(rail,sizeof rail,"rail.%s.physical",keys[i]);
            snprintf(value,sizeof value,"%.17g",values[i]);
            if (!check(equals_field(state,label,ranges[i].name) && equals_field(state,object,value) &&
                       equals_field(state,rail,value) && equals_field(state,keys[i],value),
                       "recorded gallery name, model value and rail value"))
                fprintf(stderr,"Expected %s=%s at %u/100\n",keys[i],value,slots[visit]+1);
        }
        if (json) {
            char object[192];
            snprintf(object,sizeof object,"\"%s\": {\"name\": \"%s\", \"physical\": %.17g}",
                     keys[i],ranges[i].name,values[i]);
            check(marked_value(json,keys[i],values[i]) && strstr(json,object),
                  "saved snapshot preserves edited physical values and control names");
        }
    }
}

static void gallery_files(unsigned visit) {
    unsigned index=slots[visit],model=zg_gallery_id(index);
    const char *tag=qft_model_info(model)->operator_tag,*id=sessions[visit];
    wchar_t file[PATH_CAP];
    char record[RECORD_CAP],json[RECORD_CAP],mark[96],ordinal[16];
    swprintf(file,PATH_CAP,L"%ls\\%hs\\%hs.b-tier.txt",gallery_reviews,tag,id);
    if (!check(read_record(file,record),"B-Tier file per visit")) return;
    snprintf(ordinal,sizeof ordinal,"%u",index+1);
    check(equals_field(record,"status","closed") && equals_field(record,"presentation_id",id) &&
          equals_field(record,"batch_id",sessions[0]) && equals_field(record,"batch_index",ordinal) &&
          equals_field(record,"batch_size","100") && equals_field(record,"count",visit==EDITED?"1":"0"),
          "closed presentation, gallery slot and correct mark count");
    const char *reasons[VISITS]={"next","previous","jump","jump","finish"};
    check(equals_field(record,"close_reason",reasons[visit]),"gallery close reason");
    swprintf(file,PATH_CAP,L"%ls\\%hs\\%hs.json",gallery_reviews,tag,id);
    check(read_record(file,json) && strstr(json,id) && strstr(json,tag),"JSON accompanies each presentation");
    if (visit==EDITED) {
        verify_marks(gallery_marks,model,record,id,1,0,0,0);
        if (!check(read_field(record,"mark",mark,sizeof mark),"mark in edited visit")) return;
        swprintf(file,PATH_CAP,L"%ls\\%hs\\%hs\\snapshot.json",gallery_marks,tag,mark);
        if (check(read_record(file,json),"snapshot JSON")) {
            gallery_controls(visit,1,NULL,NULL,json);
            check(marked_value(json,"depth",16.) && strstr(json,"\"evolved_parameters\""),"animated maximum depth mark");
        }
    }
    char *initial=strstr(record,"[initial]"),*final=strstr(record,"[final]");
    if (check(initial && final && final>initial,"initial and final physical states")) {
        gallery_controls(visit,visit==EDITED,NULL,final,NULL);
        *final=0;
        gallery_controls(visit,0,NULL,initial,NULL);
    }
}

enum { G_PREVIOUS=2706, G_GO=2707, G_TITLE=2708 };

static int gallery_jump_to(HWND w,unsigned number,int button) {
    if (!(button?send_control(GetDlgItem(w,G_GO),BM_CLICK,0,0):send_control(w,WM_KEYDOWN,'G',0))) return 0;
    char digits[16];
    snprintf(digits,sizeof digits,"%u",number);
    for (const char *p=digits;*p;++p)
        if (!send_control(w,WM_KEYDOWN,(WPARAM)*p,0)) return 0;
    return send_control(w,WM_KEYDOWN,VK_RETURN,0);
}

static int exercise_gallery(HWND w,HANDLE process) {
    for (unsigned visit=0;visit<VISITS;++visit) {
        unsigned index=slots[visit],model=zg_gallery_id(index);
        if (!check(await_gallery(visit,process),"fresh gallery visit")) return 0;
        HWND next=GetDlgItem(w,NEXT_ID),back=GetDlgItem(w,G_PREVIOUS),title=GetDlgItem(w,G_TITLE);
        wchar_t position[24];
        swprintf(position,24,L"%u/100",index+1);
        check(IsWindowVisible(title) && caption_has(title,position) && caption_has(title,qft_candidate_name(model)),
              "gallery title identifies number and candidate");
        check(IsWindowVisible(next) && IsWindowEnabled(next) && caption_has(next,position) &&
              caption_has(next,index==99?L"Finish":L"Next"),"numbered Next or Finish button");
        check(IsWindowVisible(back) && !!IsWindowEnabled(back)==(index!=0) &&
              IsWindowVisible(GetDlgItem(w,G_GO)),"previous and jump availability");
        gallery_controls(visit,0,w,NULL,NULL);
        if (visit==0) {
            check(send_control(w,WM_KEYDOWN,'D',0) && caption_has(GetDlgItem(w,2800+DEPTH),L"Depth  9") &&
                  send_control(w,WM_KEYDOWN,'D',0) && caption_has(GetDlgItem(w,2800+DEPTH),L"Depth  16"),"toggle preset and maximum depth");
            if (!send_control(next,BM_CLICK,0,0)) return 0;
        } else if (visit==EDITED) {
            int high=visit_controls(visit,0).shape==zg_limits(model).shape.lo;
            if (!rail_endpoint(w,QUADRATIC_GAIN,high)) return 0;
            gallery_controls(visit,1,w,NULL,NULL);
            /* Changing slots while the PNG is pending exercises writer isolation. */
            if (!send_control(GetDlgItem(w,MARK_ID),BM_CLICK,0,0) || !send_control(back,BM_CLICK,0,0)) return 0;
        } else if (index==99) {
            if (!send_control(w,WM_KEYDOWN,VK_NEXT,0) || !caption_has(next,L"Finish")) return 0;
            return send_control(next,BM_CLICK,0,0);
        } else {
            if (visit==3) {
                if (!rail_endpoint(w,LINEAR_GAIN,1) || !send_control(w,WM_KEYDOWN,'R',0)) return 0;
                gallery_controls(visit,0,w,NULL,NULL);
            }
            if (!gallery_jump_to(w,slots[visit+1]+1,visit==3)) return 0;
        }
    }
    return 0;
}

static void launch_gallery(void) {
    STARTUPINFOW startup={.cb=sizeof startup,.lpDesktop=desktop_name};
    PROCESS_INFORMATION process={0};
    wchar_t cmd[PATH_CAP+32];
    swprintf(cmd,PATH_CAP+32,L"\"%ls\" --zeta-gallery",explorer);
    if (!check(CreateProcessW(explorer,cmd,NULL,NULL,FALSE,0,NULL,NULL,&startup,&process),"start gallery")) return;
    SearchWindow search={.pid=process.dwProcessId};
    ULONGLONG until=GetTickCount64()+20000;
    while (!search.window && GetTickCount64()<until && WaitForSingleObject(process.hProcess,0)==WAIT_TIMEOUT) {
        EnumDesktopWindows(desktop,find_window,(LPARAM)&search);
        if (!search.window) Sleep(25);
    }
    int done=check(search.window && exercise_gallery(search.window,process.hProcess),"gallery navigation and mark");
    if (!done && search.window) PostMessageW(search.window,WM_CLOSE,0,0);
    if (!check(WaitForSingleObject(process.hProcess,20000)==WAIT_OBJECT_0,"gallery drains and exits")) {
        TerminateProcess(process.hProcess,1);
        WaitForSingleObject(process.hProcess,2000);
    }
    DWORD code=1;
    check(GetExitCodeProcess(process.hProcess,&code) && code==0,"normal process exit");
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    if (done) for (unsigned i=0;i<VISITS;++i) gallery_files(i);
}

int wmain(void) {
    wchar_t root[PATH_CAP];
    DWORD n=GetFullPathNameW(L"build",PATH_CAP,root,NULL);
    if (!n || n>=PATH_CAP-256) return 1;
    swprintf(explorer,PATH_CAP,L"%ls\\qft_explorer.exe",root);
    swprintf(run_dir,PATH_CAP,L"%ls\\gallery-test-%lu-%llu",root,(unsigned long)GetCurrentProcessId(),
             (unsigned long long)GetTickCount64());
    swprintf(gallery_reviews,PATH_CAP,L"%ls\\reviews",run_dir);
    swprintf(gallery_marks,PATH_CAP,L"%ls\\marks",run_dir);
    swprintf(desktop_name,64,L"QftGalleryTest%lu",(unsigned long)GetCurrentProcessId());
    if (!CreateDirectoryW(run_dir,NULL) || !SetEnvironmentVariableW(L"QFT_REVIEW_DESKTOP",L"") ||
        !SetEnvironmentVariableW(L"QFT_REVIEW_PROMPT",L"0") ||
        !SetEnvironmentVariableW(L"QFT_REVIEW_DIR",gallery_reviews) ||
        !SetEnvironmentVariableW(L"QFT_SNAPSHOT_DIR",gallery_marks) ||
        !SetEnvironmentVariableW(L"QFT_PREVIEW_METRICS",L"0")) return 1;
    HDESK original=GetThreadDesktop(GetCurrentThreadId());
    desktop=CreateDesktopW(desktop_name,NULL,NULL,0,GENERIC_ALL,NULL);
    if (!desktop || !SetThreadDesktop(desktop)) return 1;
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    launch_gallery();
    SetThreadDesktop(original);
    CloseDesktop(desktop);
    printf("%s gallery 1 -> 2 (edit + mark) -> 1 -> 73 -> 100 -> Finish, records in %ls\n",
           failures?"FAIL":"PASS",run_dir);
    return failures?1:0;
}
