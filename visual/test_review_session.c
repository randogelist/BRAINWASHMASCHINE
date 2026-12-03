#define WIN32_LEAN_AND_MEAN
#include "review_session.h"
#include "../logic/qft_base.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

static void check(int ok,const char *label) {
    if (!ok) {fprintf(stderr,"FAIL review session: %s\n",label);exit(1);}
}

static void read_record(const wchar_t *path,char *text,size_t cap) {
    FILE *f=_wfopen(path,L"rb");
    check(f!=NULL,"open completed record");
    size_t n=fread(text,1,cap-1,f);
    check(n && feof(f) && !ferror(f) && fclose(f)==0,"read complete record");
    text[n]='\0';
}

int main(void) {
    wchar_t temp[MAX_PATH],root[MAX_PATH],folder[MAX_PATH];
    LARGE_INTEGER tick;
    DWORD len=GetTempPathW(MAX_PATH,temp);
    check(len>0 && len<MAX_PATH && QueryPerformanceCounter(&tick),"temporary test path");
    check(swprintf(root,MAX_PATH,L"%lsqft-review-%lu-%lld",temp,(unsigned long)GetCurrentProcessId(),
                   (long long)tick.QuadPart)>0 && CreateDirectoryW(root,NULL),"create fresh registry");
    check(SetEnvironmentVariableW(L"QFT_REVIEW_DIR",root) && SetEnvironmentVariableW(L"QFT_PREVIEW_METRICS",L"0"),
          "isolated registry with tracing disabled");
    static const struct {
        unsigned id,inputs;
        const char *tag,*revision,*header,*first_view;
        const wchar_t *folder;
    } cases[]={
        {QFT_BASE_PASCAL_CARRY,0,"pascal_carry","pascal-carry-v1","logic/qft_carry.h","carry_lace",L"pascal_carry"},
        {QFT_BASE_FORCED_LOGISTIC,1,"forced_logistic","forced-logistic-v1","logic/qft_logistic.h","logistic_multiplier",L"forced_logistic"},
        {QFT_BASE_LINKED_TWIST,3,"linked_twist","linked-twist-v2","logic/qft_twist.h","twist_winding",L"linked_twist"},
        {QFT_BASE_TALBOT,0,"talbot_diffraction","talbot-diffraction-v1","logic/qft_talbot.h","talbot_intensity",L"talbot_diffraction"},
        {QFT_BASE_GGH_TORUS,1,"ggh_torus","ggh-torus-v1","logic/qft_ggh.h","ggh_critical_density",L"ggh_torus"},
        {QFT_BASE_QQRH_WEDGE,1,"qqrh_wedge","qqrh-wedge-v1","logic/qft_qqrh.h","qqrh_escape",L"qqrh_wedge"},
        {QFT_BASE_WITNESS_RELAY,0,"witness_relay","witness-relay-v1","logic/qft_seeded_orbits.h","relay_margin",L"witness_relay"}
    };
    static ReviewSession sessions[sizeof cases/sizeof cases[0]];
    char text[20000];
    for (unsigned i=0;i<sizeof cases/sizeof cases[0];i++) {
        ReviewSession *s=&sessions[i];
        unsigned candidate=cases[i].id;
        check(review_session_open(s,candidate),"open review");
        if(i<2) {
            snprintf(s->batch_id,sizeof s->batch_id,"%s",sessions[0].id);
            s->batch_index=i+1;s->batch_size=5;
        }
        check(swprintf(folder,MAX_PATH,L"%ls\\%ls\\session-",root,cases[i].folder)>0 && !wcsncmp(s->path,folder,wcslen(folder)),
              "absolute candidate review path");
        check(GetFileAttributesW(s->path)==INVALID_FILE_ATTRIBUTES,"in-progress review has no closed record");
        if (i) check(wcscmp(sessions[i-1].path,s->path)!=0,"independent session paths");
        /* Fixed UTC correlation and artificial 1 kHz monotonic clock. */
        FILETIME ft;
        SYSTEMTIME t={.wYear=2020,.wMonth=2,.wDay=3,.wHour=4,.wMinute=5,.wSecond=6};
        check(SystemTimeToFileTime(&t,&ft),"UTC origin");
        s->opened_utc=((uint64_t)ft.dwHighDateTime<<32)|ft.dwLowDateTime;
        s->origin.QuadPart=40000;
        s->frequency.QuadPart=1000;
        ReviewState state={.visual={.depth=3,.base_fractal=candidate},
                           .width=1080,.height=1080,.fullscreen=1,.has_rails=1};
        check(review_session_present(s,&state),"publish presentation before first input");
        read_record(s->tier_path,text,sizeof text);
        check(strstr(text,"b-Tier presentation\n") && strstr(text,"status=open\n") &&
              strstr(text,"[initial]\n") && strstr(text,"[latest]\n") && strstr(text,"[marks]\ncount=0\n"),
              "b-tier records the open presentation and its initial state");
        if (candidate==QFT_BASE_TALBOT) {
            state.running=1;state.turn=.25;state.visual.time_im_offset=.5;
            review_session_update(s,&state);
        }
        if (candidate==QFT_BASE_WITNESS_RELAY) {
            wchar_t pending[32768];
            check(swprintf(pending,32768,L"%ls.tmp",s->tier_path)>0,"pending tier path");
            HANDLE obstacle=CreateFileW(pending,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
            check(obstacle!=INVALID_HANDLE_VALUE && CloseHandle(obstacle),"block reseed publication");
            state.visual.seed=UINT64_MAX;
            LARGE_INTEGER change={.QuadPart=40250};
            check(!review_session_reseed(s,&state,change) && s->reseed_count==0 && s->current.visual.seed==0,
                  "failed reseed rolls back current seed and history");
            check(DeleteFileW(pending) && review_session_reseed(s,&state,change),"publish maximal seed");
            state.visual.seed=UINT64_C(0x8000000000000001);
            change.QuadPart=40500;
            check(review_session_reseed(s,&state,change),"publish high-bit seed");
            read_record(s->tier_path,text,sizeof text);
            check(strstr(text,"seed=0000000000000000") && strstr(text,"seed=8000000000000001") &&
                  strstr(text,"reseed_count=2\nreseed=ffffffffffffffff\nreseed_utc=\"2020-02-03T04:05:06.2500000Z\"\n"
                              "reseed=8000000000000001\nreseed_utc=\"2020-02-03T04:05:06.5000000Z\""),
                  "open audit preserves ordered 64-bit draws and their timestamps");
        }
        if (cases[i].inputs) review_session_input(s,(LARGE_INTEGER){.QuadPart=40250});
        if (cases[i].inputs==3) {
            review_session_input(s,(LARGE_INTEGER){.QuadPart=41750});
            review_session_input(s,(LARGE_INTEGER){.QuadPart=40700});
            state.visual.view=2;
            state.visual.shear_reversal=.75;
            state.rails[SHEAR_REVERSAL]=(InspectorMarkRail){.value=.75,.unit=.875,.physical=.75,.position=.5,
                .mode=1,.octave=-1,.band_left=.5,.band_right=1.,.zero_band=0};
            review_session_update(s,&state);
            check(review_session_mark(s,"mark-first") && review_session_mark(s,"mark-second") &&
                  review_session_mark(s,"mark-first"),"record unique completed mark ids");
            read_record(s->tier_path,text,sizeof text);
            check(strstr(text,"[latest]\n") && strstr(text,"view_name=twist_return\n") &&
                  strstr(text,"[marks]\ncount=2\nmark=mark-first\nmark=mark-second\n"),"live mark publication");
        }
        if(i==0) review_session_end_as(s,"next");
        else review_session_end(s);
        uint64_t closed=s->closed_utc;
        review_session_input(s,(LARGE_INTEGER){.QuadPart=49999});
        if (cases[i].inputs==3) {
            /* A pre-existing destination must survive a failed publication.
               Once removed, retry the same latched session, without duplicates. */
            HANDLE obstacle=CreateFileW(s->path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
            check(obstacle!=INVALID_HANDLE_VALUE && CloseHandle(obstacle),"reserve destination");
            check(!review_session_close(s) && GetFileAttributesW(s->path)!=INVALID_FILE_ATTRIBUTES,
                  "refuse to overwrite an existing final record");
            check(DeleteFileW(s->path),"release reserved test destination");
        }
        check(review_session_close(s) && review_session_close(s) && s->closed_utc==closed,"atomic idempotent close");
        read_record(s->path,text,sizeof text);
        if (candidate==QFT_BASE_WITNESS_RELAY)
            check(strstr(text,"\"initial_seed\": \"0000000000000000\"") &&
                  strstr(text,"\"final_seed\": \"8000000000000001\"") &&
                  strstr(text,"\"reseed_count\": 2"),"closed session JSON preserves both endpoint seeds");
        if(i<2) check(strstr(text,sessions[0].id) && strstr(text,"\"batch_size\": 5") &&
            strstr(text,i?"\"batch_index\": 2":"\"batch_index\": 1") &&
            strstr(text,i?"\"close_reason\": \"closed\"":"\"close_reason\": \"next\""),"batch membership and departure");
        char identity[120];
        snprintf(identity,sizeof identity,"\"candidate\": \"%s\", \"candidate_id\": %u",cases[i].tag,candidate);
        check(strstr(text,s->id) && strstr(text,identity) &&
              strstr(text,"\"opened_utc\": \"2020-02-03T04:05:06.0000000Z\"") && strstr(text,"\"closed_utc\": \""),
              "candidate, session and UTC metadata");
        if (!cases[i].inputs) {
            check(strstr(text,"\"first_slider_input_utc\": null") && strstr(text,"\"last_slider_input_utc\": null") &&
                  strstr(text,"\"slider_span_ms\": null") && strstr(text,"\"slider_input_count\": 0"),"untouched run");
        } else {
            check(strstr(text,"\"first_slider_input_utc\": \"2020-02-03T04:05:06.2500000Z\"")!=NULL,"first input UTC");
            if (cases[i].inputs==1) check(strstr(text,"\"last_slider_input_utc\": \"2020-02-03T04:05:06.2500000Z\"") &&
                            strstr(text,"\"slider_span_ms\": 0.000000") && strstr(text,"\"slider_input_count\": 1"),
                            "one input has zero span");
            else check(strstr(text,"\"last_slider_input_utc\": \"2020-02-03T04:05:07.7500000Z\"") &&
                       strstr(text,"\"slider_span_ms\": 1500.000000") && strstr(text,"\"slider_input_count\": 3"),
                       "input span includes intervening idle time and excludes closure");
        }
        read_record(s->tier_path,text,sizeof text);
        if(i<2) check(strstr(text,i?"close_reason=closed\n":"close_reason=next\n") &&
            strstr(text,sessions[0].id) && strstr(text,"batch_size=5\n"),"b-tier batch membership");
        check(strstr(text,"status=closed\n") && strstr(text,cases[i].revision) &&
              strstr(text,cases[i].header) && strstr(text,"[initial]\n") && strstr(text,cases[i].first_view) &&
              strstr(text,"[final]\n") && !strstr(text,"[latest]\n"),"closed b-tier retains initial and final states");
        if (candidate!=QFT_BASE_LINKED_TWIST)
            check(strstr(text,"rail.angle.mode=dyadic\n") && !strstr(text,"shear_reversal"),"ten-rail presentation");
        if (candidate==QFT_BASE_TALBOT) check(strstr(text,"time_im_offset=0.5\n") && strstr(text,"turn=0.25\n") &&
              strstr(text,"slider_span_ms=null\n"),"moving presentation without slider input retains its sampled phase");
        if (candidate==QFT_BASE_LINKED_TWIST) check(strstr(text,"rail.shear_reversal.value=0.75\nrail.shear_reversal.unit=0.875\n") &&
              strstr(text,"rail.shear_reversal.mode=linear\nrail.shear_reversal.octave=-1\n") &&
              strstr(text,"[marks]\ncount=2\nmark=mark-first\nmark=mark-second\n"),"closed rails and mark membership");
        check(DeleteFileW(s->path) && DeleteFileW(s->tier_path),"remove private test records");
        check(swprintf(folder,MAX_PATH,L"%ls\\%ls",root,cases[i].folder)>0 && RemoveDirectoryW(folder),
              "candidate directory contains no temporary records");
    }
    check(RemoveDirectoryW(root),"clean isolated registry");
    puts("PASS review sessions: zero, one and several slider inputs, UTC timestamps, independent records and atomic retry");
    return 0;
}
