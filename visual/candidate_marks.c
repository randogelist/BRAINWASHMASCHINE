#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include "candidate_marks.h"
#include "model_catalogue.h"
#include "../logic/zg_parameters.h"
#include <wincodec.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

enum { PATH_CAP=32768 };
typedef struct MarkJob {
    CandidateMark mark;
    CandidateMarkSaved saved;
    void *context;
    struct MarkJob *next;
} MarkJob;

struct CandidateMarks {
    HWND notify;
    unsigned candidate_id;
    SRWLOCK lock;
    CONDITION_VARIABLE work;
    HANDLE writer;
    int closing;
    CandidateMarkSaved saved;
    void *context;
    MarkJob *head,*tail;
    wchar_t root[PATH_CAP],folder[PATH_CAP];
};

static int join(wchar_t *out,const wchar_t *dir,const wchar_t *name) {
    return swprintf(out,PATH_CAP,L"%ls\\%ls",dir,name)>0;
}

static int ensure_directory(const wchar_t *path) {
    if (CreateDirectoryW(path,NULL)) return 1;
    if (GetLastError()!=ERROR_ALREADY_EXISTS) return 0;
    DWORD attrs=GetFileAttributesW(path);
    return attrs!=INVALID_FILE_ATTRIBUTES && (attrs&FILE_ATTRIBUTE_DIRECTORY)!=0;
}

CandidateMarks *candidate_marks_open(HWND notify,unsigned candidate_id) {
    if (!qft_candidate_revision(candidate_id)) return NULL;
    wchar_t folder[64];
    if (!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,qft_model_info(candidate_id)->operator_tag,-1,folder,64))
        return NULL;
    CandidateMarks *s=calloc(1,sizeof *s);
    if (!s) return NULL;
    DWORD n=GetEnvironmentVariableW(L"QFT_SNAPSHOT_DIR",s->root,PATH_CAP);
    if (!n) wcscpy(s->root,L"snapshots");
    if (n>=PATH_CAP || !join(s->folder,s->root,folder)) {free(s);return NULL;}
    s->candidate_id=candidate_id;
    s->notify=notify;
    InitializeSRWLock(&s->lock);
    InitializeConditionVariable(&s->work);
    return s;
}

void candidate_marks_set_observer(CandidateMarks *s,CandidateMarkSaved saved,void *context) {
    if (!s) return;
    AcquireSRWLockExclusive(&s->lock);
    s->saved=saved;
    s->context=context;
    ReleaseSRWLockExclusive(&s->lock);
}

int64_t candidate_marks_count(const CandidateMarks *s) {
    wchar_t pattern[PATH_CAP];
    if (!s || !join(pattern,s->folder,L"mark-*")) return -1;
    WIN32_FIND_DATAW entry;
    HANDLE find=FindFirstFileW(pattern,&entry);
    if (find==INVALID_HANDLE_VALUE) {
        DWORD why=GetLastError();
        return why==ERROR_FILE_NOT_FOUND || why==ERROR_PATH_NOT_FOUND ? 0 : -1;
    }
    int64_t n=0;
    wchar_t entry_path[PATH_CAP],file[PATH_CAP];
    do {
        if (!(entry.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) ||
            (entry.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)) continue;
        if (!join(entry_path,s->folder,entry.cFileName) || !join(file,entry_path,L"snapshot.json")) continue;
        DWORD metadata=GetFileAttributesW(file);
        if (metadata==INVALID_FILE_ATTRIBUTES || (metadata&FILE_ATTRIBUTE_DIRECTORY)) continue;
        if (!join(file,entry_path,L"preview.png")) continue;
        DWORD image=GetFileAttributesW(file);
        if (image!=INVALID_FILE_ATTRIBUTES && !(image&FILE_ATTRIBUTE_DIRECTORY)) ++n;
    } while (FindNextFileW(find,&entry));
    DWORD why=GetLastError();
    FindClose(find);
    return why==ERROR_NO_MORE_FILES?n:-1;
}

static int write_png(IWICImagingFactory *factory,const wchar_t *path,
                     const uint32_t *pixels,unsigned width,unsigned height) {
    IWICStream *stream=NULL;
    IWICBitmapEncoder *encoder=NULL;
    IWICBitmapFrameEncode *frame=NULL;
    WICPixelFormatGUID format=GUID_WICPixelFormat24bppBGR;
    UINT stride=3u*width;
    BYTE *row=malloc(stride);
    int ok=row && SUCCEEDED(IWICImagingFactory_CreateStream(factory,&stream)) &&
        SUCCEEDED(IWICStream_InitializeFromFilename(stream,path,GENERIC_WRITE)) &&
        SUCCEEDED(IWICImagingFactory_CreateEncoder(factory,&GUID_ContainerFormatPng,NULL,&encoder)) &&
        SUCCEEDED(IWICBitmapEncoder_Initialize(encoder,(IStream *)stream,WICBitmapEncoderNoCache)) &&
        SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(encoder,&frame,NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_Initialize(frame,NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_SetSize(frame,width,height)) &&
        SUCCEEDED(IWICBitmapFrameEncode_SetPixelFormat(frame,&format)) &&
        IsEqualGUID(&format,&GUID_WICPixelFormat24bppBGR);
    for (unsigned y=0;ok && y<height;++y) {
        for (unsigned x=0;x<width;++x) {
            uint32_t color=pixels[(size_t)y*width+x];
            row[3*x]=(BYTE)color;
            row[3*x+1]=(BYTE)(color>>8);
            row[3*x+2]=(BYTE)(color>>16);
        }
        ok=SUCCEEDED(IWICBitmapFrameEncode_WritePixels(frame,1,stride,stride,row));
    }
    if (ok) ok=SUCCEEDED(IWICBitmapFrameEncode_Commit(frame)) && SUCCEEDED(IWICBitmapEncoder_Commit(encoder));
    if (frame) IWICBitmapFrameEncode_Release(frame);
    if (encoder) IWICBitmapEncoder_Release(encoder);
    if (stream) IWICStream_Release(stream);
    free(row);
    return ok;
}

static const char *json_bool(int value) {return value?"true":"false";}

static int write_record(const wchar_t *path,const char *id,const CandidateMark *m) {
    static const char *const names[KNOBS]={"depth","phase","dual_gain","linear_gain","quadratic_gain",
                                            "hue","exposure","frequency","radius","angle","shear_reversal","phase_twist","seed_bend","squeeze","pulse_strength",
                                            "driver_lag","kick_separation","kick_balance","body_count"};
    const QftVisualSettings *s=&m->settings;
    const char *revision=qft_recorded_revision(s->base_fractal,s->legacy_zg);
    if (!revision && qft_base_is_zeta_generator(s->base_fractal)) return 0;
    FILE *f=_wfopen(path,L"wb");
    if (!f) return 0;
    const QftModelInfo *model=qft_model_info(s->base_fractal);
    const SYSTEMTIME *t=&m->captured;
    fprintf(f,"{\n  \"schema_version\": 1,\n  \"id\": \"%s\",\n",id);
    fprintf(f,"  \"presentation_id\": \"%s\",\n",m->presentation_id);
    fprintf(f,"  \"captured_utc\": \"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\",\n",
            t->wYear,t->wMonth,t->wDay,t->wHour,t->wMinute,t->wSecond,t->wMilliseconds);
    fprintf(f,"  \"candidate\": \"%s\", \"candidate_id\": %u, \"operator_revision\": \"%s\",\n",
            model->operator_tag,s->base_fractal,revision?revision:"unknown");
    if (qft_base_is_zeta_generator(s->base_fractal) && s->legacy_zg!=1) {
        /* Preserve the original slider keys and physical values for replay.
           Labels come from the same fixed ASCII ranges as the inspector. */
        const ZgLimits z=zg_limits(s->base_fractal);
        fprintf(f,"  \"object_controls\": {\n"
                  "    \"phase\": {\"name\": \"%s\", \"physical\": %.17g},\n"
                  "    \"linear_gain\": {\"name\": \"%s\", \"physical\": %.17g},\n"
                  "    \"quadratic_gain\": {\"name\": \"%s\", \"physical\": %.17g},\n"
                  "    \"dual_gain\": {\"name\": \"%s\", \"physical\": %.17g}\n"
                  "  },\n  \"display_loop\": \"%s\",\n",
                z.phase.name,s->phase,z.ratio.name,s->linear_gain,
                z.shape.name,s->quadratic_gain,z.extent.name,s->dual_gain,
                qft_zg_loop_description(s->legacy_zg));
        if (!s->legacy_zg) {
            /* Use the captured frame's offsets even if the live clock has advanced. */
            ZgParameters centre={s->phase,s->linear_gain,s->quadratic_gain,s->dual_gain};
            ZgParameters at_frame=zg_evolve(s->base_fractal,centre,s->time_re_offset,s->time_im_offset);
            fprintf(f,"  \"evolved_parameters\": {\"phase\": %.17g, \"linear_gain\": %.17g, "
                      "\"quadratic_gain\": %.17g, \"dual_gain\": %.17g},\n",
                    at_frame.phase,at_frame.ratio,at_frame.shape,at_frame.extent);
        }
    }
    if (qft_base_is_seeded(s->base_fractal))
        fprintf(f,"  \"seed\": \"%016llx\",\n",(unsigned long long)s->seed);
    fprintf(f,"  \"score_delta\": 1, \"source\": \"%s\", \"sample_source\": \"%s\",\n",
            !strcmp(m->controls.source,"key")?"key":"button",m->from_paint?"painted":"at_press");
    fprintf(f,"  \"width\": %u, \"height\": %u, \"fullscreen\": %s,\n",m->width,m->height,json_bool(m->fullscreen));
    fprintf(f,"  \"view\": %u, \"view_name\": \"%s\", \"image\": \"preview.png\",\n",s->view,model->views[s->view].tag);
    fprintf(f,"  \"loop\": {\"frequency_hz\": %.17g, \"radius\": %.17g, \"angle_rad\": %.17g, \"turn\": %.17g,\n"
              "           \"time_re_offset\": %.17g, \"time_im_offset\": %.17g, \"paused\": %s, \"running\": %s},\n",
            m->frequency,m->radius,m->angle,m->turn,s->time_re_offset,s->time_im_offset,json_bool(m->paused),json_bool(m->running));
    if (qft_base_has_linear_time(s->base_fractal))
        fprintf(f,"  \"simulation_time\": %.17g,\n",s->simulation_time);
    fputs("  \"sliders\": {\n",f);
    int quantum=qft_base_is_quantum_geometry(s->base_fractal),pulse=qft_base_is_quantum_pulse(s->base_fractal);
    int orbit=qft_base_has_runner_controls(s->base_fractal);
    int bodies=s->base_fractal==QFT_BASE_N_BODY;
    int count=TIME_ANGLE+1+((quantum || orbit)?3:bodies || s->base_fractal==QFT_BASE_LINKED_TWIST);
    for (int row=0;row<count;++row) {
        int i=row;
        if (row>TIME_ANGLE) i=bodies?BODY_COUNT:i+(orbit?DRIVER_LAG-(TIME_ANGLE+1):quantum);

        if (pulse && i==SQUEEZE) i=PULSE_STRENGTH;
        const InspectorMarkRail *r=&m->controls.rails[i];
        fprintf(f,"    \"%s\": {\"value\": %.17g, \"unit\": %.17g, \"physical\": %.17g, \"position\": %.17g,"
                  " \"mode\": \"%s\", \"octave\": %d, \"zero_band\": %s, \"band_left\": %.17g, \"band_right\": %.17g}%s\n",
                names[i],r->value,r->unit,r->physical,r->position,r->mode?"linear":"dyadic",r->octave,
                json_bool(r->zero_band),r->band_left,r->band_right,row+1==count?"":",");
    }
    fputs("  }\n}\n",f);
    int ok=!ferror(f) && fflush(f)==0 && _commit(_fileno(f))==0;
    return fclose(f)==0 && ok;
}

/* Commit the metadata and the PNG together. Only the final directory name
   counts as a mark. Independent explorer processes can write concurrently. */
static int save_mark(const CandidateMarks *store,const CandidateMark *m,IWICImagingFactory *factory,RenderGpu *gpu,char id[96]) {
    if (!gpu || !factory || !m->width || !m->height || m->width>UINT_MAX/3 ||
        (uint64_t)m->width*m->height>UINT_MAX/2u) return 0;
    GUID uid;
    wchar_t guid[40],stamp[96],pending[112];
    if (FAILED(CoCreateGuid(&uid)) || StringFromGUID2(&uid,guid,40)!=39) return 0;
    guid[37]=L'\0';
    const SYSTEMTIME *t=&m->captured;
    swprintf(stamp,96,L"mark-%04u%02u%02uT%02u%02u%02u%03uZ-%ls",
             t->wYear,t->wMonth,t->wDay,t->wHour,t->wMinute,t->wSecond,t->wMilliseconds,guid+1);
    swprintf(pending,112,L".pending-%ls",stamp);
    wchar_t staging[PATH_CAP],final[PATH_CAP],png[PATH_CAP],json[PATH_CAP];
    if (!join(staging,store->folder,pending) || !join(final,store->folder,stamp) ||
        !join(png,staging,L"preview.png") || !join(json,staging,L"snapshot.json")) return 0;
    if (!ensure_directory(store->root) || !ensure_directory(store->folder) || !CreateDirectoryW(staging,NULL)) return 0;
    uint32_t *pixels=malloc((size_t)m->width*m->height*sizeof *pixels);
    int ok=WideCharToMultiByte(CP_UTF8,0,stamp,-1,id,96,NULL,NULL)>0 && pixels &&
           render_gpu_live(gpu,m->width,m->height,&m->settings,pixels) &&
           write_png(factory,png,pixels,m->width,m->height) && write_record(json,id,m) &&
           MoveFileExW(staging,final,MOVEFILE_WRITE_THROUGH);
    free(pixels);
    if (!ok) {
        DeleteFileW(png);
        DeleteFileW(json);
        RemoveDirectoryW(staging);
    }
    return ok;
}

static DWORD WINAPI write_jobs(void *context) {
    CandidateMarks *s=context;
    /* A short-lived desktop can release its own codec references during a
       queued save. Keep the system PNG codec loaded through COM teardown. */
    HMODULE codecs=LoadLibraryExW(L"windowscodecs.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    HRESULT com=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    IWICImagingFactory *factory=NULL;
    RenderGpu *gpu=NULL;
    for (;;) {
        AcquireSRWLockExclusive(&s->lock);
        while (!s->head && !s->closing) SleepConditionVariableSRW(&s->work,&s->lock,INFINITE,0);
        MarkJob *job=s->head;
        if (job) {
            s->head=job->next;
            if (!s->head) s->tail=NULL;
        }
        ReleaseSRWLockExclusive(&s->lock);
        if (!job) break;
        if (!factory && codecs && SUCCEEDED(com))
            CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void **)&factory);
        if (!gpu) gpu=render_gpu_open();
        char id[96];
        int ok=save_mark(s,&job->mark,factory,gpu,id);
        if (ok && job->saved) job->saved(job->context,id);
        if (!ok) {render_gpu_close(gpu);gpu=NULL;}
        free(job);
        PostMessageW(s->notify,INSPECTOR_MARK_RESULT,(WPARAM)ok,(LPARAM)s->candidate_id);
    }
    render_gpu_close(gpu);
    if (factory) IWICImagingFactory_Release(factory);
    if (SUCCEEDED(com)) CoUninitialize();
    if (codecs) FreeLibrary(codecs);
    return 0;
}

int candidate_marks_enqueue(CandidateMarks *s,const CandidateMark *mark) {
    if (!s || !mark || mark->settings.base_fractal!=s->candidate_id || mark->settings.view>=qft_base_view_count(s->candidate_id)) return 0;
    const char *id=mark->presentation_id;
    if (!id[0] || !memchr(id,'\0',sizeof mark->presentation_id) ||
        id[strspn(id,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.")]) return 0;
    MarkJob *job=malloc(sizeof *job);
    if (!job) return 0;
    job->mark=*mark;
    job->mark.controls.source=!strcmp(mark->controls.source,"key")?"key":"button";
    job->next=NULL;
    AcquireSRWLockExclusive(&s->lock);
    if (!s->writer && !s->closing) s->writer=CreateThread(NULL,0,write_jobs,s,0,NULL);
    int ok=s->writer && !s->closing;
    if (ok) {
        job->saved=s->saved;
        job->context=s->context;
        if (s->tail) s->tail->next=job;
        else s->head=job;
        s->tail=job;
        WakeConditionVariable(&s->work);
    }
    ReleaseSRWLockExclusive(&s->lock);
    if (!ok) free(job);
    return ok;
}

void candidate_marks_close(CandidateMarks *s) {
    if (!s) return;
    AcquireSRWLockExclusive(&s->lock);
    s->closing=1;
    WakeConditionVariable(&s->work);
    ReleaseSRWLockExclusive(&s->lock);
    if (s->writer) {
        WaitForSingleObject(s->writer,INFINITE);
        CloseHandle(s->writer);
    }
    free(s);
}
