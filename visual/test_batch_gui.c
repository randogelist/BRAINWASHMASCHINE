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
#include "../sliders/qft_live_controls.h"
#include "../logic/zg_parameters.h"

enum { PATH_CAP=2048, RECORD_CAP=32768, MARK_ID=2700, NEXT_ID=2702, RESEED_ID=2703, RESTART_ID=2704, RESET_ID=2705 };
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
    if (pid==search->pid && GetDlgItem(window,2000)) {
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

static void generator_labels(HWND w,unsigned model) {
    ZgLimits limits=zg_limits(model);
    const int indices[]={PHASE,LINEAR_GAIN,QUADRATIC_GAIN,DUAL_GAIN};
    const ZgRange ranges[]={limits.phase,limits.ratio,limits.shape,limits.extent};
    check(qft_base_view_count(model)==3 && caption_has(GetDlgItem(w,2800+DEPTH),L"Depth  9") &&
          IsWindowVisible(GetDlgItem(w,RESET_ID)) && caption_has(GetDlgItem(w,RESET_ID),L"Reset (R)"),
          "generator views, depth and reset");
    for(unsigned i=0;i<sizeof indices/sizeof indices[0];++i) {
        wchar_t name[64],label[96];
        HWND caption=GetDlgItem(w,2800+indices[i]);
        swprintf(name,64,L"%hs",ranges[i].name);
        swprintf(label,96,L"%ls  %.5g",name,ranges[i].initial);
        check(IsWindowVisible(caption) && caption_has(caption,label) &&
              caption_has(GetDlgItem(w,1000+10*indices[i]),name),"generator name and displayed value");
    }
    check(caption_has(GetDlgItem(w,2800+HUE),L"Hue") && caption_has(GetDlgItem(w,2800+EXPOSURE),L"Exposure") &&
          caption_has(GetDlgItem(w,2800+TIME_FREQUENCY),L"Loop frequency") &&
          caption_has(GetDlgItem(w,2800+TIME_RADIUS),L"Loop radius") &&
          caption_has(GetDlgItem(w,2800+TIME_ANGLE),L"Loop angle"),"colour and transport labels");
}

static int rail_endpoint(HWND w,int index,int high) {
    HWND rail=GetDlgItem(w,1000+10*index);
    RECT r;
    if(!GetClientRect(rail,&r) || r.right<20) return 0;
    LPARAM at=MAKELPARAM(high?r.right-1:0,r.bottom/2);
    return send_control(rail,WM_LBUTTONDOWN,MK_LBUTTON,at) && send_control(rail,WM_LBUTTONUP,0,at);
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

static int edit_twice(HWND parent,int knob) {
    HWND rail=GetDlgItem(parent,1000+10*knob);
    RECT r;
    if (!GetClientRect(rail,&r) || r.right<20) return 0;
    for (unsigned i=0;i<2;++i) {
        LPARAM at=MAKELPARAM((i?3:1)*r.right/4,r.bottom/2);
        if (!send_control(rail,WM_LBUTTONDOWN,MK_LBUTTON,at) || !send_control(rail,WM_LBUTTONUP,0,at)) return 0;
        if (!i) Sleep(100);
    }
    return 1;
}

static int edit_runner_rails(HWND w) {
    const int knobs[]={DRIVER_LAG,KICK_SEPARATION,KICK_BALANCE};
    for (unsigned i=0;i<sizeof knobs/sizeof knobs[0];++i) {
        HWND rail=GetDlgItem(w,1000+10*knobs[i]);
        RECT r;
        if (!GetClientRect(rail,&r) || r.right<20) return 0;
        LPARAM at=MAKELPARAM(3*r.right/4,r.bottom/2);
        if (!send_control(rail,WM_LBUTTONDOWN,MK_LBUTTON,at) ||
            !send_control(rail,WM_LBUTTONUP,0,at)) return 0;
        Sleep(50);
    }
    return 1;
}

static int marked_value(const char *json,const char *name,double expected) {
    char field[64],value[64];
    snprintf(field,sizeof field,"\"%s\": {",name);
    snprintf(value,sizeof value,"\"physical\": %.17g,",expected);
    const char *sliders=strstr(json,"\"sliders\": {");
    const char *start=sliders?strstr(sliders,field):NULL;
    const char *end=start?strchr(start,'}'):NULL;
    const char *found=start?strstr(start,value):NULL;
    return found && end && found<end;
}

static void verify_marks(const wchar_t *marks,unsigned model,const char *record,const char *session,unsigned expected,int seeded,int linear_time,int compare_twist) {
    const char *tag=qft_model_info(model)->operator_tag;
    int compare_geometry=qft_base_is_zeta_generator(model) && expected==2;
    unsigned adjusted=0,restored=0;
    wchar_t pattern[PATH_CAP],path[PATH_CAP];
    swprintf(pattern,PATH_CAP,L"%ls\\%hs\\mark-*",marks,tag);
    WIN32_FIND_DATAW entry;
    HANDLE search=FindFirstFileW(pattern,&entry);
    unsigned found=0,before_count=0,after_count=0,zero_twists=0,default_twists=0,zero_bends=0,default_bends=0,zero_squeezes=0,default_squeezes=0;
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
            if (matched && compare_geometry) {
                ZgLimits limits=zg_limits(model);
                adjusted+=marked_value(json,"quadratic_gain",limits.shape.lo) && marked_value(json,"depth",1.);
                restored+=marked_value(json,"quadratic_gain",limits.shape.initial) && marked_value(json,"depth",9.);
                check(marked_value(json,"exposure",2.) && marked_value(json,"radius",1.) &&
                      strstr(json,"\"paused\": true") && strstr(json,"\"view\": 1,"),
                      "reset preserves exposure, radius, pause and selected view");
            }
            if (matched && compare_twist) {
                const char prefix[]="\"phase_twist\": {\"value\": ";
                const char *phase_twist=strstr(json,prefix);
                check(phase_twist!=NULL,"quantum snapshot includes its phase twist");
                if (phase_twist) {
                    double value=strtod(phase_twist+sizeof prefix-1,NULL);
                    zero_twists+=value==0.;
                    default_twists+=value==QFT_QG_PHASE_TWIST_DEFAULT;
                }
            }
            if (matched && compare_twist) {
                const char prefix[]="\"seed_bend\": {\"value\": ";
                const char *bend=strstr(json,prefix);
                check(bend!=NULL,"quantum snapshot includes its seed bend");
                if (bend) {
                    double value=strtod(bend+sizeof prefix-1,NULL);
                    zero_bends+=value==0.;
                    default_bends+=value==QFT_QG_SEED_BEND_DEFAULT;
                }
                int pulse=!strncmp(tag,"qg_pulse_",9);
                const char *operator_prefix=pulse?"\"pulse_strength\": {\"value\": ":"\"squeeze\": {\"value\": ";
                const char *squeeze=strstr(json,operator_prefix);
                check(squeeze!=NULL,"quantum snapshot includes its pulse or squeeze");
                if (squeeze) {
                    double value=strtod(squeeze+strlen(operator_prefix),NULL);
                    zero_squeezes+=value==0.;
                    default_squeezes+=value==(pulse?QFT_QG_PULSE_DEFAULT:QFT_QG_SQUEEZE_DEFAULT);
                }
            }
            if (matched && linear_time) {
                const char prefix[]="\"simulation_time\": ";
                const char *time=strstr(json,prefix),*sliders=strstr(json,"\"sliders\":");
                int bodies=!strcmp(tag,"n_body_gravity");
                double model_time=time?strtod(time+sizeof prefix-1,NULL):-1.;
                check(time && sliders && time<sliders && (bodies?model_time==0.:model_time>0.),
                      "continuous snapshot stores model time beside the loop");
                if (bodies) check(strstr(sliders,"\"body_count\": {")!=NULL,"N-body snapshot includes the count rail");
            }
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
    if(compare_geometry) check(adjusted==1 && restored==1,"one edited and one restored generator snapshot");
    if (compare_twist) {
        check(zero_twists==1 && default_twists==1,"T saves one twisted and one exact-zero mark");
        check(zero_bends==1 && default_bends==1,"A saves one bent and one exact-zero mark");
        check(zero_squeezes==1 && default_squeezes==1,"operator comparison saves one perturbed and one exact-zero mark");
    }
    if (seeded) check(before_count==1 && after_count==1,"immediate pre- and post-reseed marks use independent seeds");
}

static void verify_generator_initial(const char *initial,unsigned model) {
    ZgLimits limits=zg_limits(model);
    const ZgRange ranges[]={limits.phase,limits.ratio,limits.shape,limits.extent};
    const char *fields[]={"phase","linear_gain","quadratic_gain","dual_gain"};
    for (unsigned i=0;i<sizeof ranges/sizeof ranges[0];++i) {
        char value[64],lo[64],hi[64],left[64],right[64];
        snprintf(value,sizeof value,"%.17g",ranges[i].initial);
        snprintf(lo,sizeof lo,"%.17g",ranges[i].lo);
        snprintf(hi,sizeof hi,"%.17g",ranges[i].hi);
        snprintf(left,sizeof left,"rail.%s.band_left",fields[i]);
        snprintf(right,sizeof right,"rail.%s.band_right",fields[i]);
        check(equals_field(initial,fields[i],value) && equals_field(initial,left,lo) && equals_field(initial,right,hi),
              "candidate-specific geometry defaults and bounds");
    }
}

static void verify_session(const wchar_t *reviews,const wchar_t *marks,const QftReviewBatch *batch,unsigned index,unsigned expected_marks,
                           int edited,int runner,const char *reason,char batch_id[96]) {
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
    int rho=model==QFT_BASE_RHO_DYADIC;
    const char *depth=qft_base_is_zeta_generator(model)?"9":rho || model==QFT_BASE_N_BODY?"8":
                      qft_base_has_runner_controls(model)?"4":"16";
    check(initial && equals_field(initial,"depth",depth) &&
          (runner ? equals_field(initial,"paused",index?"1":"0") :
           equals_field(initial,"view",rho?"1":"0") &&
           (qft_base_is_zeta_generator(model) || equals_field(initial,"quadratic_gain","1")) &&
           equals_field(initial,"paused","0")),"initial depth, transport and sliders");
    if (initial && qft_base_is_zeta_generator(model)) verify_generator_initial(initial,model);
    if (qft_base_has_runner_controls(model))
        check(initial && equals_field(initial,"exposure","1") && equals_field(initial,"linear_gain","1") &&
              equals_field(initial,"dual_gain","1"),"hidden image controls use the recorded defaults");
    if (model==QFT_BASE_DENSITY_CLOUD_LIVE) {
        const char *final=strstr(record,"[final]");
        char time[64],before[64];
        check(initial && read_field(initial,"simulation_time",before,sizeof before) &&
              final && read_field(final,"simulation_time",time,sizeof time) && atof(time)==0. &&
              equals_field(final,"paused","1"),"restart publishes time zero and keeps pause state");
    }
    if (model==QFT_BASE_N_BODY) {
        const char *final=strstr(record,"[final]");
        char start_count[16],end_count[16],time[32];
        check(initial && final && read_field(initial,"body_count",start_count,sizeof start_count) &&
              atoi(start_count)==QFT_N_BODY_DEFAULT_COUNT && read_field(final,"body_count",end_count,sizeof end_count) &&
              strcmp(start_count,end_count) && atoi(end_count)>0 && atoi(end_count)<=QFT_N_BODY_MAX_COUNT &&
              read_field(final,"simulation_time",time,sizeof time) && atof(time)==0. &&
              equals_field(final,"paused","1") && strstr(final,"rail.body_count.physical="),
              "body count updates the labeled rail, restarts time and persists in the review");
    }
    verify_marks(marks,model,record,id,expected_marks,qft_base_is_seeded(model),qft_base_has_linear_time(model),
                 edited && qft_base_is_quantum_geometry(model));
    swprintf(path,PATH_CAP,L"%ls\\%hs\\%hs.json",reviews,tag,id);
    check(read_record(path,record) && strstr(record,id) && strstr(record,reason),"closed JSON accompanies text record");
}

static void verify_runner_transfer(const wchar_t *reviews,const QftReviewBatch *batch) {
    wchar_t path[PATH_CAP];
    char first[RECORD_CAP],second[RECORD_CAP];
    if (!check(locate_tier(reviews,batch->ids[0],path) && read_record(path,first) &&
               locate_tier(reviews,batch->ids[1],path) && read_record(path,second),"records for dial transfer")) return;
    const char *from=strstr(first,"[final]"),*to=strstr(second,"[initial]");
    if (!check(from && to,"dial outgoing and incoming states")) return;
    const char *fields[]={"driver_lag","kick_separation","kick_balance","simulation_time"};
    for (unsigned i=0;i<sizeof fields/sizeof fields[0];++i) {
        char value[64];
        check(read_field(from,fields[i],value,sizeof value) && atof(value)!=0. && equals_field(to,fields[i],value),
              "dial preserves operator rails and model time exactly");
    }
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
    int runner=!wcscmp(option,L"--orbit-runner") || !wcscmp(option,L"--map-runner") ||
               !wcscmp(option,L"--map-runner-02") || !wcscmp(option,L"--map-runner-03") ||
               !wcscmp(option,L"--map-runner-04") || !wcscmp(option,L"--map-runner-05");
    unsigned selected_view=0;
    const unsigned items=early?1:batch->size;
    const unsigned edit_index=batch->size>1?1:0;
    /* The three-item generator batch expects 0, 2, 1 marks. Only visited slots count. */
    unsigned expected[QFT_REVIEW_MAX_ITEMS]={0};
    char item_seeds[QFT_REVIEW_MAX_ITEMS][17]={{0}};
    for (unsigned i=1;i<items;++i) expected[i]=1;
    if (early || runner) expected[0]=1;
    if (!early) expected[edit_index]=2;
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
        if (runner) check(!next && !mark && !GetDlgItem(w,RESTART_ID),"frozen panel omits the review toolbar");
        else check(IsWindowVisible(next) && IsWindowEnabled(next) && caption_has(next,position) &&
                   caption_has(next,index+1==batch->size?L"Finish":L"Next") && caption_has(mark,L"0"),"visible Next/Finish and fresh score");
        unsigned start_view=runner?selected_view:model==QFT_BASE_RHO_DYADIC?1u:0u;
        check(caption_has(w,qft_model_info(model)->views[start_view].title),"title identifies current candidate and starting view");
        if (qft_base_is_zeta_generator(model)) {
            generator_labels(w,model);
            if (index==edit_index) {
                check(rail_endpoint(w,DEPTH,0) && caption_has(GetDlgItem(w,2800+DEPTH),L"Depth  1") &&
                      rail_endpoint(w,DEPTH,1) && caption_has(GetDlgItem(w,2800+DEPTH),L"Depth  16") &&
                      send_control(w,WM_KEYDOWN,'D',0) && caption_has(GetDlgItem(w,2800+DEPTH),L"Depth  9"),
                      "generator depth range");
                check(send_control(GetDlgItem(w,1001+10*PHASE),BM_CLICK,0,0),"switch generator phase to linear");
                generator_labels(w,model);
            }
        } else check(!GetDlgItem(w,RESET_ID),"geometry reset is exclusive to generators");
        if (qft_base_has_runner_controls(model)) {
            for (int i=0;i<KNOBS;++i) {
                int visible=i==DEPTH || i==QUADRATIC_GAIN || i==TIME_FREQUENCY || (runner && i>=DRIVER_LAG && i<=KICK_BALANCE);
                check(!!IsWindowVisible(GetDlgItem(w,1000+10*i))==visible,"operator and transport rail set");
            }
            if (runner) {
                for (int i=0;i<KNOBS;++i) check(!GetDlgItem(w,2800+i),"frozen rails have no visible labels");
            } else check(caption_has(GetDlgItem(w,2800+DEPTH),L"Iterations") &&
                         caption_has(GetDlgItem(w,2800+QUADRATIC_GAIN),L"Coupling") &&
                         caption_has(GetDlgItem(w,2800+TIME_FREQUENCY),L"Playback speed"),"visible orbit rail labels");
        }
        if (runner && index==0) {
            for (unsigned i=0;i<batch->size;++i) check(IsWindowVisible(GetDlgItem(w,3000+(int)i)),"frozen runner dial is visible");
            check(caption_has(GetDlgItem(w,1000+10*DRIVER_LAG),L"Driver lag") &&
                  caption_has(GetDlgItem(w,1000+10*KICK_SEPARATION),L"Kick separation") &&
                  caption_has(GetDlgItem(w,1000+10*KICK_BALANCE),L"Kick balance"),"logical rail names remain accessible");
            check(send_control(GetDlgItem(w,2000),WM_KEYDOWN,VK_SPACE,0) && edit_runner_rails(w),"pause and edit operator rails");
        }
        if (!early) {
            HWND canvas=GetDlgItem(w,2000);
            unsigned view_count=qft_base_view_count(model);
            unsigned clicks=model==QFT_BASE_N_BODY?2*view_count-1:view_count+(index==edit_index?1:0);
            for (unsigned view=1;view<=clicks;++view) {
                check(send_control(canvas,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(100,100)) &&
                      send_control(canvas,WM_LBUTTONUP,0,MAKELPARAM(100,100)) &&
                      caption_has(w,qft_model_info(model)->views[(start_view+view)%view_count].title),"click image cycles current candidate views");
            }
            selected_view=(start_view+clicks)%view_count;
            if (model==QFT_BASE_N_BODY) {
                check(caption_has(GetDlgItem(w,2800+BODY_COUNT),L"Body count") &&
                      send_control(canvas,WM_KEYDOWN,VK_SPACE,0),"visible body count and pause before editing");
            }
            if (index==edit_index) check(edit_twice(w,model==QFT_BASE_N_BODY?BODY_COUNT:QUADRATIC_GAIN),"apply two real slider inputs");
        }
        if (seeded) {
            expected[index]=2;
            if (model!=QFT_BASE_N_BODY)
                check(send_control(GetDlgItem(w,2000),WM_KEYDOWN,VK_SPACE,0),"pause before reseed");
            check(send_control(mark,BM_CLICK,0,0),"mark previous seed");
            check(index==1?send_control(w,WM_KEYDOWN,'R',0):send_control(reseed,BM_CLICK,0,0),"apply new seed");
            check(send_control(mark,BM_CLICK,0,0),"mark new seed before advancing");
            if (model==QFT_BASE_DENSITY_CLOUD_LIVE || model==QFT_BASE_N_BODY) {
                HWND restart=GetDlgItem(w,RESTART_ID);
                check(IsWindowVisible(restart) && caption_has(restart,L"Restart") &&
                      send_control(restart,BM_CLICK,0,0),"explicit restart is available and responds");
            }
        } else if (qft_base_is_zeta_generator(model) && index==edit_index && !early) {
            check(send_control(GetDlgItem(w,2000),WM_KEYDOWN,VK_SPACE,0) &&
                  rail_endpoint(w,EXPOSURE,1) && rail_endpoint(w,TIME_RADIUS,1) &&
                  rail_endpoint(w,QUADRATIC_GAIN,0) && rail_endpoint(w,DEPTH,0),
                  "pause, adjust exposure and radius, then edit shape and depth");
            check(send_control(mark,BM_CLICK,0,0),"mark edited generator");
            check(send_control(w,WM_KEYDOWN,'R',0),"reset geometry from keyboard");
            generator_labels(w,model);
            check(send_control(mark,BM_CLICK,0,0),"mark reset generator");
            check(rail_endpoint(w,LINEAR_GAIN,0) && send_control(GetDlgItem(w,RESET_ID),BM_CLICK,0,0),
                  "reset geometry from button");
            generator_labels(w,model);
        } else for (unsigned i=0;i<expected[index];++i) {
            if (!early && index==edit_index && qft_base_is_quantum_geometry(model)) {
                check(send_control(w,WM_KEYDOWN,'T',0),"switch the phase twist for a comparison mark");
                check(send_control(w,WM_KEYDOWN,'A',0),"switch the seed bend for a comparison mark");
                check(send_control(w,WM_KEYDOWN,qft_base_is_quantum_pulse(model)?'P':'S',0),
                      "switch the pulse or squeeze for a comparison mark");
            }
            check(runner?send_control(w,WM_KEYDOWN,'M',0):send_control(mark,BM_CLICK,0,0),"mark the field");
        }
        /* Advance immediately, before the asynchronously encoded marks finish. */
        if (early && index+1==items) PostMessageW(w,WM_CLOSE,0,0);
        else if (runner && index==0) {
            if (!check(send_control(GetDlgItem(w,3001),BM_CLICK,0,0),"select second field directly")) break;
        } else if (!check(runner?send_control(w,WM_KEYDOWN,'N',0):send_control(next,BM_CLICK,0,0),
                          "advance or finish the review")) break;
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
        const char *reason=runner && !i?"dial":i+1<items?"next":early?"closed":"finish";
        verify_session(reviews,marks,batch,i,expected[i],(!early && i==edit_index) || (runner && !i),
                       runner,reason,batch_id);
    }
    if(runner) verify_runner_transfer(reviews,batch);
    for (unsigned i=items;i<batch->size;++i) {
        wchar_t path[PATH_CAP];
        check(!locate_tier(reviews,batch->ids[i],path),"early close leaves unseen candidates unpresented");
    }
}

static void run_generators(unsigned selection) {
    static const struct {
        const wchar_t *trial,*option;
        const QftReviewBatch *batch;
        unsigned first,size;
    } tests[]={
        {L"zeta-generators",L"--zeta-generators",&qft_review_zeta_generators,QFT_BASE_ZG_TREE,5},
        {L"zeta-generators-2",L"--zeta-generators-2",&qft_review_zeta_generators_2,QFT_BASE_ZG_SPIRAL,5},
        {L"zeta-generators-3",L"--zeta-generators-3",&qft_review_zeta_generators_3,QFT_BASE_ZG_CRYSTAL,3}
    };
    for (unsigned i=0;i<sizeof tests/sizeof tests[0];++i) {
        if (selection && selection!=i+1) continue;
        const QftReviewBatch *batch=tests[i].batch;
        if (!check(batch->size==tests[i].size,"generator batch length")) continue;
        for (unsigned j=0;j<batch->size;++j)
            check(batch->ids[j]==tests[i].first+j,"generator candidate order");
        run_review(tests[i].trial,batch,tests[i].option,0);
    }
}

int wmain(void) {
    wchar_t selector[2];
    DWORD length=GetEnvironmentVariableW(L"QFT_TEST_ZG_ONLY",selector,2);
    if (length && (length!=1 || selector[0]<L'1' || selector[0]>L'3')) {
        fputs("QFT_TEST_ZG_ONLY must be 1, 2 or 3.\n",stderr);
        return 1;
    }
    /* The test owns a private Win32 desktop and must stay there. */
    SetEnvironmentVariableW(L"QFT_REVIEW_DESKTOP",NULL);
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
    if(length) {
        run_generators((unsigned)(selector[0]-L'0'));
        SetThreadDesktop(original);CloseDesktop(desktop);
        printf("%s generator GUI, isolated records in %ls\n",failures?"FAIL":"PASS",run_dir);
        return failures?1:0;
    }
    run_review(L"complete",&qft_review_seeded,L"",0);
    run_review(L"early",&qft_review_seeded,L"",1);
    run_generators(0);
    run_review(L"archive-04",&qft_review_dynamics,L"--batch-04",0);
    run_review(L"archive-03",&qft_review_admission,L"--batch-03",0);
    run_review(L"archive-02",&qft_review_structures,L"--batch-02",0);
    run_review(L"rho",&qft_review_rho,L"--rho",0);
    run_review(L"quantum",&qft_review_quantum,L"--quantum",0);
    run_review(L"quantum-pulses",&qft_review_quantum_pulses,L"--quantum-pulses",0);
    run_review(L"five-body",&qft_review_five_body,L"--five-body",0);
    run_review(L"n-body",&qft_review_n_body,L"--n-body",0);
    run_review(L"density-cloud",&qft_review_density_cloud,L"--density-cloud",0);
    run_review(L"moving-fields",&qft_review_moving_fields,L"--moving-fields",0);
    run_review(L"layered-fields",&qft_review_layered_fields,L"--layered-fields",0);
    run_review(L"field-orbits",&qft_review_orbit_fields,L"--field-orbits",0);
    run_review(L"orbit-runner",&qft_review_orbit_fields,L"--orbit-runner",0);
    run_review(L"map-runner",&qft_review_runner_maps,L"--map-runner",0);
    run_review(L"map-runner-02",&qft_review_runner_maps_02,L"--map-runner-02",0);
    run_review(L"map-runner-03",&qft_review_runner_maps_03,L"--map-runner-03",0);
    run_review(L"map-runner-04",&qft_review_runner_maps_04,L"--map-runner-04",0);
    run_review(L"map-runner-05",&qft_review_runner_maps_05,L"--map-runner-05",0);
    SetThreadDesktop(original);CloseDesktop(desktop);
    printf("%s batch GUI, isolated records in %ls\n",failures?"FAIL":"PASS",run_dir);
    return failures?1:0;
}
