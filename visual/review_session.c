#define WIN32_LEAN_AND_MEAN
#include "review_session.h"
#include "model_catalogue.h"
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

enum { PATH_CAP=32768, UTC_CAP=32 };

static uint64_t file_ticks(FILETIME t) {
    return ((uint64_t)t.dwHighDateTime<<32)|t.dwLowDateTime;
}

static uint64_t utc_now(void) {
    FILETIME now;
    GetSystemTimePreciseAsFileTime(&now);
    return file_ticks(now);
}

static int ensure_directory(const wchar_t *path) {
    if (CreateDirectoryW(path,NULL)) return 1;
    if (GetLastError()!=ERROR_ALREADY_EXISTS) return 0;
    DWORD attrs=GetFileAttributesW(path);
    return attrs!=INVALID_FILE_ATTRIBUTES && (attrs&FILE_ATTRIBUTE_DIRECTORY)!=0;
}

static int publish(const wchar_t *temporary,const wchar_t *path,int replace) {
    DWORD flags=MOVEFILE_WRITE_THROUGH|(replace?MOVEFILE_REPLACE_EXISTING:0);
    for (unsigned attempt=0;;++attempt) {
        if (MoveFileExW(temporary,path,flags)) return 1;
        DWORD error=GetLastError();
        if (attempt==4 || (error!=ERROR_SHARING_VIOLATION && error!=ERROR_LOCK_VIOLATION)) return 0;
        Sleep(5u<<attempt);
    }
}

void review_session_start_now(ReviewSession *s) {
    LARGE_INTEGER before,after;
    QueryPerformanceCounter(&before);
    s->opened_utc=utc_now();
    QueryPerformanceCounter(&after);
    s->origin.QuadPart=before.QuadPart+(after.QuadPart-before.QuadPart)/2;
}

int review_session_open(ReviewSession *s,unsigned candidate_id) {
    static LONG opened;
    if (!s) return 0;
    *s=(ReviewSession){0};
    s->candidate_id=candidate_id;
    FILETIME born,end,kernel,user;
    if (!GetProcessTimes(GetCurrentProcess(),&born,&end,&kernel,&user) ||
        !QueryPerformanceFrequency(&s->frequency)) return 0;
    review_session_start_now(s);
    LONG serial=InterlockedIncrement(&opened);
    int id_length=snprintf(s->id,sizeof s->id,"session-%lu-%llu",(unsigned long)GetCurrentProcessId(),
                           (unsigned long long)file_ticks(born));
    if (id_length<0 || (size_t)id_length>=sizeof s->id) return 0;
    if (serial>1) snprintf(s->id+id_length,sizeof s->id-(size_t)id_length,"-%ld",(long)serial);

    wchar_t root[PATH_CAP];
    DWORD n=GetEnvironmentVariableW(L"QFT_REVIEW_DIR",root,PATH_CAP);
    if (n>=PATH_CAP) return 0;
    if (!n) wcscpy(root,L"reviews");
    n=GetFullPathNameW(root,PATH_CAP,s->path,NULL);
    if (!n || n>=PATH_CAP) return 0;
    const char *tag=qft_model_info(candidate_id)->operator_tag;
    if (!ensure_directory(s->path)) return 0;
    int used=swprintf(s->path+n,PATH_CAP-n,L"\\%hs",tag);
    if (used<=0 || (size_t)used>=PATH_CAP-n || !ensure_directory(s->path)) return 0;
    n+=(DWORD)used;
    wmemcpy(s->tier_path,s->path,n);
    int tier_len=swprintf(s->tier_path+n,PATH_CAP-n,L"\\%hs.b-tier.txt",s->id);
    if (tier_len<=0 || (size_t)tier_len+5>=PATH_CAP-n) return 0;
    used=swprintf(s->path+n,PATH_CAP-n,L"\\%hs.json",s->id);
    if (used<=0 || (size_t)used+5>=PATH_CAP-n) return 0;
    s->ready=1;
    return 1;
}

void review_session_input(ReviewSession *s,LARGE_INTEGER entered) {
    if (!s || !s->origin.QuadPart || entered.QuadPart<s->origin.QuadPart) return;
    AcquireSRWLockExclusive(&s->state_lock);
    if (!s->closed_utc) {
        if (!s->input_count || entered.QuadPart<s->first_input.QuadPart) s->first_input=entered;
        if (!s->input_count || entered.QuadPart>s->last_input.QuadPart) s->last_input=entered;
        ++s->input_count;
    }
    ReleaseSRWLockExclusive(&s->state_lock);
}

double review_session_span_ms(const ReviewSession *s) {
    if (!s || !s->input_count) return 0.;
    return 1000.*(double)(s->last_input.QuadPart-s->first_input.QuadPart)/(double)s->frequency.QuadPart;
}

void review_session_end_as(ReviewSession *s,const char *reason) {
    if (!s || !s->opened_utc) return;
    AcquireSRWLockExclusive(&s->state_lock);
    if (!s->closed_utc) {
        s->closed_utc=utc_now();
        s->close_reason=reason;
    }
    ReleaseSRWLockExclusive(&s->state_lock);
}

void review_session_end(ReviewSession *s) {
    review_session_end_as(s,"closed");
}

/* A single QPC/UTC correlation is shared by all inputs. Elapsed time therefore
   keeps its meaning across wall-clock corrections during a review. */
static uint64_t input_utc(const ReviewSession *s,LARGE_INTEGER tick) {
    uint64_t elapsed=(uint64_t)(tick.QuadPart-s->origin.QuadPart);
    uint64_t hz=(uint64_t)s->frequency.QuadPart;
    return s->opened_utc+(elapsed/hz)*10000000+(elapsed%hz)*10000000/hz;
}

static int format_utc(char text[UTC_CAP],uint64_t utc) {
    const FILETIME ft={(DWORD)utc,(DWORD)(utc>>32)};
    SYSTEMTIME t;
    if (!FileTimeToSystemTime(&ft,&t)) return 0;
    int len=snprintf(text,UTC_CAP,"\"%04u-%02u-%02uT%02u:%02u:%02u.%07luZ\"",
                     t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,(unsigned long)(utc%10000000));
    return len>0 && len<UTC_CAP;
}

static void write_state(FILE *f,const char *label,const ReviewState *v,int present,unsigned candidate) {
    static const char *const names[KNOBS]={"depth","phase","dual_gain","linear_gain","quadratic_gain",
        "hue","exposure","frequency","radius","angle","shear_reversal","phase_twist","seed_bend","squeeze","pulse_strength",
        "driver_lag","kick_separation","kick_balance","body_count"};
    fprintf(f,"\n[%s]\n",label);
    if (!present) {fputs("available=false\n",f);return;}
    const QftVisualSettings *p=&v->visual;
    const char *view=p->view<qft_base_view_count(candidate)?qft_model_info(candidate)->views[p->view].tag:"unknown";
    fprintf(f,"width=%u\nheight=%u\nfullscreen=%d\nview=%u\nview_name=%s\n"
            "depth=%u\nphase=%.17g\nlinear_gain=%.17g\nquadratic_gain=%.17g\ndual_gain=%.17g\n"
            "hue=%.17g\nexposure=%.17g\n",
            v->width,v->height,v->fullscreen,p->view,view,p->depth,p->phase,p->linear_gain,p->quadratic_gain,
            p->dual_gain,p->hue,p->exposure);
    int bodies=candidate==QFT_BASE_N_BODY;
    if (bodies) fprintf(f,"body_count=%u\n",p->body_count);
    if (candidate==QFT_BASE_LINKED_TWIST) fprintf(f,"shear_reversal=%.17g\n",p->shear_reversal);
    int quantum=qft_base_is_quantum_geometry(candidate),pulse=qft_base_is_quantum_pulse(candidate);
    if (quantum) {
        fprintf(f,"phase_twist=%.17g\nseed_bend=%.17g\n",p->phase_twist,p->seed_bend);
        if (pulse) fprintf(f,"pulse_strength=%.17g\n",p->pulse_strength);
        else fprintf(f,"squeeze=%.17g\n",p->squeeze);
    }
    if (qft_base_is_seeded(candidate)) fprintf(f,"seed=%016llx\n",(unsigned long long)p->seed);
    if (qft_base_has_linear_time(p->base_fractal))
        fprintf(f,"simulation_time=%.17g\n",p->simulation_time);
    fprintf(f,"frequency_hz=%.17g\nradius=%.17g\nangle_rad=%.17g\n"
            "turn=%.17g\ntime_re_offset=%.17g\ntime_im_offset=%.17g\nroot_sheet_swap=%u\npaused=%d\nrunning=%d\n",
            v->frequency_hz,v->radius,v->angle_rad,
            v->turn,p->time_re_offset,p->time_im_offset,p->root_sheet_swap,v->paused,v->running);
    int orbit=qft_base_has_runner_controls(candidate);
    if (orbit) fprintf(f,"driver_lag=%.17g\nkick_separation=%.17g\nkick_balance=%.17g\n",
                       p->driver_lag,p->kick_separation,p->kick_balance);
    if (v->has_rails) {
        int n=TIME_ANGLE+1+((quantum || orbit)?3:bodies || candidate==QFT_BASE_LINKED_TWIST);
        for (int row=0;row<n;++row) {
            int i=row;
            if (row>TIME_ANGLE) i=bodies?BODY_COUNT:i+(orbit?DRIVER_LAG-(TIME_ANGLE+1):quantum);
            if (pulse && i==SQUEEZE) i=PULSE_STRENGTH;
            const InspectorMarkRail *r=&v->rails[i];
            fprintf(f,"rail.%s.value=%.17g\nrail.%s.unit=%.17g\nrail.%s.physical=%.17g\nrail.%s.position=%.17g\n"
                    "rail.%s.mode=%s\nrail.%s.octave=%d\nrail.%s.band_left=%.17g\nrail.%s.band_right=%.17g\nrail.%s.zero_band=%d\n",
                    names[i],r->value,names[i],r->unit,names[i],r->physical,names[i],r->position,names[i],
                    r->mode?"linear":"dyadic",names[i],r->octave,names[i],r->band_left,names[i],r->band_right,names[i],r->zero_band);
        }
    }
}

/* The writer lock serializes publication, while input and per-frame state
   copies use only the short-lived state lock. No UI lock spans disk I/O. */
static int write_tier(ReviewSession *s,int final) {
    char start[UTC_CAP],end[UTC_CAP]="null",first[UTC_CAP]="null",last[UTC_CAP]="null",span[64]="null";
    if (!format_utc(start,s->opened_utc)) return 0;
    AcquireSRWLockShared(&s->state_lock);
    ReviewState initial=s->initial,current=s->current;
    int presented=s->presented;
    uint64_t count=s->input_count,closed=s->closed_utc;
    const char *reason=s->close_reason;
    LARGE_INTEGER a=s->first_input,b=s->last_input;
    double ms=review_session_span_ms(s);
    ReleaseSRWLockShared(&s->state_lock);
    if (closed && !format_utc(end,closed)) return 0;
    if (count) {
        if (!format_utc(first,input_utc(s,a)) || !format_utc(last,input_utc(s,b))) return 0;
        snprintf(span,sizeof span,"%.6f",ms);
    }
    wchar_t pending[PATH_CAP];
    if (swprintf(pending,PATH_CAP,L"%ls.tmp",s->tier_path)<=0) return 0;
    FILE *f=_wfopen(pending,L"wbx");
    if (!f) return 0;
    const QftCandidateInfo *candidate=qft_candidate_info(s->candidate_id);
    fprintf(f,"b-Tier presentation\nschema_version=1\nstatus=%s\npresentation_id=%s\ncandidate=%s\n"
            "candidate_id=%u\noperator_revision=%s\nopened_utc=%s\nfirst_slider_input_utc=%s\nlast_slider_input_utc=%s\n"
            "closed_utc=%s\nslider_input_count=%llu\nslider_span_ms=%s\n",
            final?"closed":closed?"closing":"open",s->id,qft_model_info(s->candidate_id)->operator_tag,s->candidate_id,
            candidate->revision?candidate->revision:"unknown",start,first,last,end,(unsigned long long)count,span);
    if (s->batch_size) fprintf(f,"batch_id=%s\nbatch_index=%u\nbatch_size=%u\nclose_reason=%s\n",
        s->batch_id,s->batch_index,s->batch_size,reason?reason:"null");
    if (candidate->source) fprintf(f,"operator_source=%s\noperator=%s\n",candidate->source,candidate->formula);
    if (qft_base_is_quantum_geometry(s->candidate_id))
        fputs("phase_twist_operator=Rotate the kick output w through 2*atan((phase_twist/2)*|w|^2/(1+|w|^2)).\n"
              "seed_bend_operator=Add seed_bend times two compact cubic bumps in the seed plane. "
              "Centers (0.46,-0.26) and (-1.93,0.97), radii 0.42 and 0.56, directions (1,0.28) and (-0.38,0.88).\n",f);
    if (qft_base_is_quantum_pulse(s->candidate_id))
        fputs("pulse_timing=Apply the pulse after the penultimate kick, or after the sole kick at depth one.\n",f);
    else if (qft_base_is_quantum_geometry(s->candidate_id))
        fputs("squeeze_operator=After the penultimate kick, stretch the axis at 0.37 radians by (1+squeeze) and contract the perpendicular axis by its reciprocal.\n",f);
    write_state(f,"initial",&initial,presented,s->candidate_id);
    write_state(f,final?"final":"latest",&current,presented,s->candidate_id);
    fprintf(f,"\n[marks]\ncount=%zu\n",s->mark_count);
    for (size_t i=0;i<s->mark_count;++i) fprintf(f,"mark=%s\n",s->marks[i]);
    int ok=1;
    if (qft_base_is_seeded(s->candidate_id)) {
        fprintf(f,"\n[reseeds]\nreseed_count=%zu\n",s->reseed_count);
        for (size_t i=0;i<s->reseed_count;++i) {
            char utc[UTC_CAP];
            if (!format_utc(utc,input_utc(s,s->reseeds[i].entered))) {ok=0;break;}
            fprintf(f,"reseed=%016llx\nreseed_utc=%s\n",(unsigned long long)s->reseeds[i].seed,utc);
        }
    }
    ok=ok && !ferror(f) && fflush(f)==0 && _commit(_fileno(f))==0;
    if (fclose(f)!=0) ok=0;
    if (ok) ok=publish(pending,s->tier_path,s->tier_written);
    if (!ok) {DeleteFileW(pending);return 0;}
    s->tier_written=1;
    return 1;
}

int review_session_present(ReviewSession *s,const ReviewState *state) {
    if (!s || !s->ready || !state) return 0;
    AcquireSRWLockExclusive(&s->writer_lock);
    AcquireSRWLockExclusive(&s->state_lock);
    if (!s->presented && !s->closed_utc) {
        s->initial=*state;s->current=*state;s->presented=1;
    }
    int present=s->presented && !s->closed_utc;
    ReleaseSRWLockExclusive(&s->state_lock);
    int ok=present && (s->tier_written || write_tier(s,0));
    ReleaseSRWLockExclusive(&s->writer_lock);
    return ok;
}

void review_session_update(ReviewSession *s,const ReviewState *state) {
    if (!s || !state) return;
    AcquireSRWLockExclusive(&s->state_lock);
    if (s->presented && !s->closed_utc) s->current=*state;
    ReleaseSRWLockExclusive(&s->state_lock);
}

int review_session_reseed(ReviewSession *s,const ReviewState *state,LARGE_INTEGER entered) {
    if (!s || !state || !qft_base_is_seeded(s->candidate_id) || s->candidate_id!=state->visual.base_fractal) return 0;
    AcquireSRWLockExclusive(&s->writer_lock);
    int ok=0;
    if (!s->presented || s->closed_utc || entered.QuadPart<s->origin.QuadPart) goto done;
    if (s->reseed_count==s->reseed_capacity) {
        size_t cap=s->reseed_capacity?2*s->reseed_capacity:8;
        if (cap<=s->reseed_count || cap>SIZE_MAX/sizeof *s->reseeds) goto done;
        void *events=realloc(s->reseeds,cap*sizeof *s->reseeds);
        if (!events) goto done;
        s->reseeds=events;s->reseed_capacity=cap;
    }
    AcquireSRWLockExclusive(&s->state_lock);
    ReviewState previous=s->current;
    s->current=*state;
    ReleaseSRWLockExclusive(&s->state_lock);
    s->reseeds[s->reseed_count].seed=state->visual.seed;
    s->reseeds[s->reseed_count++].entered=entered;
    ok=write_tier(s,0);
    if (!ok) {
        --s->reseed_count;
        review_session_update(s,&previous);
    }
done:
    ReleaseSRWLockExclusive(&s->writer_lock);
    return ok;
}

int review_session_mark(ReviewSession *s,const char *mark_id) {
    if (!s || !s->ready || !mark_id) return 0;
    size_t len=strlen(mark_id);
    if (len<=5 || len>=sizeof *s->marks || strncmp(mark_id,"mark-",5) ||
        strspn(mark_id,"-0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz")!=len) return 0;
    AcquireSRWLockExclusive(&s->writer_lock);
    int ok=0;
    if (!s->saved) {
        size_t i=0;
        while (i<s->mark_count && strcmp(s->marks[i],mark_id)) ++i;
        if (i==s->mark_capacity) {
            size_t cap=i?2*i:8;
            if (cap<=i || cap>SIZE_MAX/sizeof *s->marks) goto done;
            void *marks=realloc(s->marks,cap*sizeof *s->marks);
            if (!marks) goto done;
            s->marks=marks;s->mark_capacity=cap;
        }
        if (i==s->mark_count) {
            memcpy(s->marks[i],mark_id,len+1);
            ++s->mark_count;
        }
        ok=!s->presented || write_tier(s,0);
    }
done:
    ReleaseSRWLockExclusive(&s->writer_lock);
    return ok;
}

int review_session_close(ReviewSession *s) {
    if (!s || !s->ready) return 0;
    if (s->saved) return 1;
    review_session_end(s);
    /* The explorer drains its mark writer before final publication. */
    if (!write_tier(s,1)) return 0;
    char start[UTC_CAP],end[UTC_CAP],first[UTC_CAP]="null",last[UTC_CAP]="null",span[64]="null";
    if (!format_utc(start,s->opened_utc) || !format_utc(end,s->closed_utc)) return 0;
    if (s->input_count) {
        if (!format_utc(first,input_utc(s,s->first_input)) || !format_utc(last,input_utc(s,s->last_input))) return 0;
        snprintf(span,sizeof span,"%.6f",review_session_span_ms(s));
    }
    char batch[310]="";
    if (s->batch_size) snprintf(batch,sizeof batch,
        "  \"batch_id\": \"%s\", \"batch_index\": %u, \"batch_size\": %u, \"close_reason\": \"%s\",\n",
        s->batch_id,s->batch_index,s->batch_size,s->close_reason);
    char seeds[160]="";
    if (qft_base_is_seeded(s->candidate_id) && s->presented) snprintf(seeds,sizeof seeds,
        "  \"initial_seed\": \"%016llx\", \"final_seed\": \"%016llx\", \"reseed_count\": %zu,\n",
        (unsigned long long)s->initial.visual.seed,(unsigned long long)s->current.visual.seed,s->reseed_count);
    char json[1280];
    int len=snprintf(json,sizeof json,
        "{\n  \"schema_version\": 1,\n  \"session_id\": \"%s\",\n  \"candidate\": \"%s\", \"candidate_id\": %u,\n"
        "%s%s  \"opened_utc\": %s,\n  \"first_slider_input_utc\": %s,\n  \"last_slider_input_utc\": %s,\n"
        "  \"closed_utc\": %s,\n  \"slider_input_count\": %llu,\n  \"slider_span_ms\": %s\n}\n",
        s->id,qft_model_info(s->candidate_id)->operator_tag,s->candidate_id,batch,seeds,start,first,last,end,
        (unsigned long long)s->input_count,span);
    if (len<=0 || (size_t)len>=sizeof json) return 0;
    wchar_t pending[PATH_CAP];
    if (swprintf(pending,PATH_CAP,L"%ls.tmp",s->path)<=0) return 0;
    HANDLE file=CreateFileW(pending,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if (file==INVALID_HANDLE_VALUE) return 0;
    DWORD written=0;
    int ok=WriteFile(file,json,(DWORD)len,&written,NULL) && written==(DWORD)len && FlushFileBuffers(file);
    if (!CloseHandle(file)) ok=0;
    if (ok) ok=publish(pending,s->path,0);
    if (!ok) {DeleteFileW(pending);return 0;}
    free(s->marks);
    free(s->reseeds);
    s->reseeds=NULL;s->reseed_capacity=0;
    s->marks=NULL;s->mark_capacity=0;
    s->saved=1;
    return 1;
}
