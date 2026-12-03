/* Summarize one explorer session. Frames join only to their recorded action and request. */
#include <errno.h>
#include <float.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bench_hip.h"

enum { EVENT, ACTION, REQUEST, SOURCE, GESTURE, VIEW, WARMUP, BEFORE, AFTER, BASE, OPERATOR,
       CLOCK_TICKS, CLOCK_FRAMES, CLOCK_MISSES, CLOCK_PAINTS, CLOCK_SKIPPED,
       HANDLER, QUEUE, WORKER_QUEUE, INIT, GPU, SUBMIT, WAIT, COPY, DISPATCH, READBACK,
       READY_TO_PAINT, GDI, INPUT_TO_PAINT, COLUMNS };
static const char *const names[COLUMNS]={
    "event","action","request","source","gesture","view","warmup","before_physical","after_physical","base_fractal","base_operator",
    "clock_ticks","clock_frames","clock_deadline_misses","clock_painted_frames","clock_frames_skipped",
    "handler_ms","queue_ms","worker_queue_ms","init_ms","gpu_ms","submit_ms","wait_ms","host_copy_ms",
    "dispatch_ms","readback_span_ms","ready_to_paint_ms","gdi_ms","input_to_paint_ms"
};
enum { COALESCED=1, RENDERED=2, PAINTED=4, UNPAINTED=8, ERROR_EVENT=16, CANCELLED=32, STARTED=64 };
enum { LIMIT_FIELDS=80, LABEL_SIZE=48 };
typedef struct { char source[LABEL_SIZE],gesture[LABEL_SIZE]; } Origin;
typedef struct {
    uint64_t action,request,base;
    size_t origin;
    unsigned view,flags;
    int warmup,same_value;
    double ms[COLUMNS-HANDLER];
} Input;
typedef struct {
    const char *scope,*source,*gesture,*view;
    size_t *members,count,capacity;
    int stages;
} Group;
typedef struct {
    Input *inputs;
    Origin *origins;
    Group *groups;
    size_t count,input_capacity,origin_count,origin_capacity,group_count,group_capacity;
    size_t unmatched,duplicates,invalid_times[COLUMNS-HANDLER];
    uint64_t clock_counts[HANDLER-CLOCK_TICKS];
    unsigned clock_columns;
} Session;

static void *grow(void *old,size_t *capacity,size_t size) {
    size_t next=*capacity?2*(*capacity):32;
    if(next<*capacity || next>SIZE_MAX/size) {fputs("Trace exceeds addressable memory.\n",stderr);exit(1);}
    void *p=realloc(old,next*size);
    if(!p) {fputs("Out of memory reading trace.\n",stderr);exit(1);}
    *capacity=next;
    return p;
}
static size_t fields(char *line,char **parts) {
    size_t n=1;
    parts[0]=line;
    for(char *p=line;*p;++p) if(*p=='\t') {
        if(n==LIMIT_FIELDS) return 0;
        *p='\0';parts[n++]=p+1;
    }
    return n;
}
static int uint_field(const char *s,uint64_t *value) {
    if(*s<'0' || *s>'9') return 0;
    char *end;
    errno=0;
    unsigned long long v=strtoull(s,&end,10);
    if(*end || errno) return 0;
    *value=(uint64_t)v;
    return 1;
}
static int number(const char *text,double *out) {
    char *end;
    double v=strtod(text,&end);
    if(end==text || *end || !(v>=-DBL_MAX && v<=DBL_MAX)) return 0;
    *out=v;
    return 1;
}
static size_t origin(Session *s,const char *source,const char *gesture) {
    for(size_t i=0;i<s->origin_count;++i)
        if(!strcmp(source,s->origins[i].source) && !strcmp(gesture,s->origins[i].gesture)) return i;
    if(s->origin_count==s->origin_capacity)
        s->origins=grow(s->origins,&s->origin_capacity,sizeof *s->origins);
    Origin *o=&s->origins[s->origin_count];
    strcpy(o->source,source);strcpy(o->gesture,gesture);
    return s->origin_count++;
}
static Input *find_input(Session *s,uint64_t action) {
    size_t lo=0,hi=s->count;
    while(lo<hi) {
        size_t mid=lo+(hi-lo)/2;
        if(s->inputs[mid].action<action) lo=mid+1; else hi=mid;
    }
    return lo<s->count && s->inputs[lo].action==action?&s->inputs[lo]:NULL;
}
static int parse_row(Session *s,const char **f) {
    for(int col=CLOCK_TICKS;col<HANDLER;++col) if(*f[col]) {
        uint64_t count;
        if(!uint_field(f[col],&count)) return 0;
        int i=col-CLOCK_TICKS;
        if(count>s->clock_counts[i]) s->clock_counts[i]=count;
        s->clock_columns|=1u<<i;
    }
    if(!strcmp(f[EVENT],"clock_summary")) return 1;
    uint64_t action,request,view,base=QFT_BASE_CRITICAL_DUAL;
    if((*f[BASE] && !uint_field(f[BASE],&base)) ||
       !uint_field(f[ACTION],&action) || !action || !uint_field(f[REQUEST],&request) ||
       !uint_field(f[VIEW],&view) || view>2 || !*f[SOURCE] || !*f[GESTURE] ||
       strlen(f[SOURCE])>=LABEL_SIZE || strlen(f[GESTURE])>=LABEL_SIZE) return 0;
    /* Before operator names were recorded, slot 2 held the radial feedback experiment. */
    if(base==QFT_BASE_HALLEY && !*f[OPERATOR]) base=QFT_BASE_FORCED_ADMISSION;
    Input *in;
    const char *event=f[EVENT];
    unsigned flag=0;
    if(!strcmp(event,"input")) {
        if(s->count && s->inputs[s->count-1].action>=action) return 0;
        if(s->count==s->input_capacity) s->inputs=grow(s->inputs,&s->input_capacity,sizeof *s->inputs);
        in=&s->inputs[s->count++];
        *in=(Input){.action=action,.request=request,.base=base,.view=(unsigned)view,.origin=origin(s,f[SOURCE],f[GESTURE])};
        for(int i=HANDLER;i<COLUMNS;++i) in->ms[i-HANDLER]=-1;
        double before,after;
        if(*f[BEFORE] && *f[AFTER]) {
            if(!number(f[BEFORE],&before) || !number(f[AFTER],&after)) return 0;
            in->same_value=before==after;
        }
    } else {
        if(!strcmp(event,"render_start")) flag=STARTED;
        else if(!strcmp(event,"coalesced")) flag=COALESCED;
        else if(!strcmp(event,"gpu")) flag=RENDERED;
        else if(!strcmp(event,"paint")) flag=PAINTED;
        else if(!strcmp(event,"unpainted")) flag=UNPAINTED;
        else if(!strcmp(event,"error")) flag=ERROR_EVENT;
        else if(!strcmp(event,"cancelled")) flag=CANCELLED;
        else return 0;
        in=find_input(s,action);
        if(!in || !request || in->request!=request || in->base!=base || in->view!=view ||
           strcmp(s->origins[in->origin].source,f[SOURCE]) ||
           strcmp(s->origins[in->origin].gesture,f[GESTURE])) {++s->unmatched;return 1;}
        if(in->flags&flag) {++s->duplicates;return 1;}
        in->flags|=flag;
    }
    if(!strcmp(f[WARMUP],"1")) in->warmup=1;
    else if(*f[WARMUP] && strcmp(f[WARMUP],"0")) return 0;
    for(int col=HANDLER;col<COLUMNS;++col) {
        if(!*f[col]) continue;
        /* Stages may echo prior timings; each duration contributes at most once.
           Only a completed render/presentation supplies its respective timing. */
        if(col>=READY_TO_PAINT && flag!=PAINTED) continue;
        if(col>=GPU && col<=READBACK && flag!=RENDERED) continue;
        double value;
        if(!number(f[col],&value) || value<0) {
            ++s->invalid_times[col-HANDLER];
            continue;
        }
        in->ms[col-HANDLER]=value;
    }
    return 1;
}
static int read_session(Session *s,const char *path) {
    FILE *f=fopen(path,"rb");
    if(!f) {perror(path);return 0;}
    /* Stop at the initial byte count even when the recorder is still appending. */
#ifdef _WIN32
    int seeked=_fseeki64(f,0,SEEK_END);
    int64_t end=_ftelli64(f);
#else
    int seeked=fseek(f,0,SEEK_END);
    int64_t end=ftell(f);
#endif
    if(seeked || end<0 || fseek(f,0,SEEK_SET)) {perror(path);fclose(f);return 0;}
    uint64_t remaining=(uint64_t)end;
    char line[16384],*parts[LIMIT_FIELDS];
    int columns[COLUMNS];
    size_t header_width=0,line_number=0;
    int ok=1;
    while(remaining && fgets(line,sizeof line,f)) {
        ++line_number;
        size_t len=strlen(line);
        if(len>remaining) {fprintf(stderr,"Skipped unfinished final record on line %zu.\n",line_number);break;}
        remaining-=len;
        if(!len || line[len-1]!='\n') {
            if(feof(f)) {fprintf(stderr,"Skipped unfinished final record on line %zu.\n",line_number);break;}
            fprintf(stderr,"Overlong record on line %zu.\n",line_number);ok=0;break;
        }
        line[--len]='\0';
        if(len && line[len-1]=='\r') line[--len]='\0';
        size_t n=fields(line,parts);
        if(!n) {ok=0;break;}
        if(line_number==1) {
            header_width=n;
            for(int c=0;c<COLUMNS;++c) {
                columns[c]=-1;
                for(size_t i=0;i<n;++i) if(!strcmp(names[c],parts[i])) {
                    if(columns[c]>=0) {fprintf(stderr,"Duplicate column %s.\n",names[c]);ok=0;break;}
                    columns[c]=(int)i;
                }
                if(columns[c]<0 && (c<=AFTER || c==GPU || c==INPUT_TO_PAINT)) {
                    fprintf(stderr,"Missing column %s. An input-attributed explorer trace is required.\n",names[c]);
                    ok=0;break;
                }
            }
        } else {
            const char *frow[COLUMNS];
            if(n!=header_width) {ok=0;break;}
            for(int c=0;c<COLUMNS;++c) frow[c]=columns[c]<0?"":parts[columns[c]];
            ok=parse_row(s,frow);
        }
        if(!ok) break;
    }
    if(ferror(f)) {perror(path);ok=0;}
    fclose(f);
    if(!header_width) {fputs("Trace has no complete header.\n",stderr);return 0;}
    if(!ok) fprintf(stderr,"Invalid trace at line %zu.\n",line_number);
    return ok;
}
static void member(Session *s,const char *scope,const char *source,const char *gesture,
                   const char *view,size_t index,int stages) {
    size_t i=0;
    for(;i<s->group_count;++i) {
        Group *g=&s->groups[i];
        if(!strcmp(g->scope,scope) && !strcmp(g->source,source) &&
           !strcmp(g->gesture,gesture) && !strcmp(g->view,view)) break;
    }
    if(i==s->group_count) {
        if(i==s->group_capacity) s->groups=grow(s->groups,&s->group_capacity,sizeof *s->groups);
        s->groups[s->group_count++]=(Group){.scope=scope,.source=source,.gesture=gesture,.view=view,.stages=stages};
    }
    Group *g=&s->groups[i];
    if(g->count==g->capacity) g->members=grow(g->members,&g->capacity,sizeof *g->members);
    g->members[g->count++]=index;
}
static void group_inputs(Session *s) {
    static const char *const view_names[]={"drift","phase_response","contours"};
    static const char *const forced_views[]={"forcing_demand","forcing_phase_response","forcing_contours"};
    static const char *const halley_views[]={"root_basins","halley_correction","capture_time"};
    static const char *const sextic_views[]={"six_root_basins","cubic_root_pairs","sextic_capture_time"};
    for(size_t i=0;i<s->count;++i) {
        Input *in=&s->inputs[i];
        Origin *o=&s->origins[in->origin];
        const char *view=in->base==QFT_BASE_FORCED_ADMISSION ? forced_views[in->view] : view_names[in->view];
        if (in->base==QFT_BASE_HALLEY) view=halley_views[in->view];
        if (in->base==QFT_BASE_SEXTIC) view=sextic_views[in->view];
        if(!strcmp(o->source,"clock")) {
            member(s,"clock_sample","clock",o->gesture,"all",i,1);
            member(s,"clock_sample","clock",o->gesture,view,i,1);
            continue;
        }
        const char *special=NULL;
        if(!strcmp(o->source,"startup")) special="startup";
        else if(in->warmup) special="cold_input";
        else if(!strcmp(o->source,"programmatic")) special="programmatic";
        if(special) {
            member(s,special,o->source,o->gesture,view,i,1);
            continue;
        }
        member(s,"interactive","all","all","all",i,1);
        member(s,"source",o->source,"all","all",i,0);
        member(s,"gesture",o->source,o->gesture,"all",i,0);
        member(s,"view","all","all",view,i,1);
    }
}
static int compare(const void *p,const void *q) {
    double a=*(const double*)p,b=*(const double*)q;
    return a<b?-1:a>b;
}
typedef struct { size_t n,miss; double p50,p95; } Distribution;
static Distribution distribution(const Session *s,const Group *g,int column,double *values) {
    Distribution d={0};
    for(size_t i=0;i<g->count;++i) {
        double ms=s->inputs[g->members[i]].ms[column-HANDLER];
        if(ms>=0) {values[d.n++]=ms;d.miss+=ms>2.5;}
    }
    if(d.n) {
        qsort(values,d.n,sizeof *values,compare);
        d.p50=values[(d.n-1)/2];
        size_t rank=(d.n/100)*95+((d.n%100)*95+99)/100;
        d.p95=values[rank-1];
    }
    return d;
}
static void prefix(const Group *g) {printf("%s\t%s\t%s\t%s",g->scope,g->source,g->gesture,g->view);}
static void duration(Distribution d) {
    if(d.n) printf("\t%zu\t%.6f\t%.6f\t%zu",d.n,d.p50,d.p95,d.miss);
    else fputs("\t0\t\t\t0",stdout);
}
static void print_report(const Session *s) {
    double *values=malloc((s->count?s->count:1)*sizeof *values);
    if(!values) {fputs("Out of memory summarizing trace.\n",stderr);exit(1);}
    puts("# One session. Groups overlap. Times in ms, nearest-rank percentiles. Deadline >2.50 ms.");
    puts("# Durations join to the recorded originating action and request. Only measured stages enter percentiles.");
    puts("# Open = request with no final disposition in this snapshot. No-redraw inputs have no render or paint latency.");
    if(s->clock_columns) {
        puts("# Clock totals cover all ticks through the latest logged counters. Clock sample rows summarize recorded tick lifecycles; interactive rows cover user inputs.");
        for(int col=CLOCK_TICKS;col<HANDLER;++col) {
            int i=col-CLOCK_TICKS;
            if(s->clock_columns&(1u<<i)) printf("# %s\t%llu\n",names[col],(unsigned long long)s->clock_counts[i]);
        }
    }
    for(int c=HANDLER;c<COLUMNS;++c) if(s->invalid_times[c-HANDLER])
        printf("# Excluded %zu invalid %s observations. Other timings for those actions are included.\n",
               s->invalid_times[c-HANDLER],names[c]);
    puts("scope\tsource\tgesture\tview\tinputs\tno_redraw\tsame_physical\trequests\tcoalesced\tstarted\trendered\tpainted\tunpainted\terror\tcancelled\topen\tgpu_n\tgpu_p50\tgpu_p95\tgpu_misses\tpaint_n\tinput_to_paint_p50\tinput_to_paint_p95\tpaint_misses");
    for(size_t i=0;i<s->group_count;++i) {
        const Group *g=&s->groups[i];
        size_t no=0,same=0,co=0,started=0,gpu=0,paint=0,skipped=0,errors=0,cancel=0,open=0;
        for(size_t j=0;j<g->count;++j) {
            const Input *in=&s->inputs[g->members[j]];
            unsigned f=in->flags;
            no+=!in->request;same+=in->same_value;
            co+=!!(f&COALESCED);started+=!!(f&STARTED);gpu+=!!(f&RENDERED);paint+=!!(f&PAINTED);
            skipped+=!!(f&UNPAINTED);errors+=!!(f&ERROR_EVENT);cancel+=!!(f&CANCELLED);
            if(in->request && !(f&(COALESCED|PAINTED|UNPAINTED|ERROR_EVENT|CANCELLED))) ++open;
        }
        prefix(g);
        printf("\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu\t%zu",
               g->count,no,same,g->count-no,co,started,gpu,paint,skipped,errors,cancel,open);
        duration(distribution(s,g,GPU,values));duration(distribution(s,g,INPUT_TO_PAINT,values));
        putchar('\n');
    }
    puts("\n# Timing stages overlap. E.g. GPU events time device work and gpu_ms includes host synchronization and readback.");
    puts("scope\tsource\tgesture\tview\tstage\tsamples\tp50_ms\tp95_ms");
    for(size_t i=0;i<s->group_count;++i) {
        const Group *g=&s->groups[i];
        if(!g->stages) continue;
        for(int c=HANDLER;c<COLUMNS;++c) {
            Distribution d=distribution(s,g,c,values);
            if(d.n) {prefix(g);printf("\t%s\t%zu\t%.6f\t%.6f\n",names[c],d.n,d.p50,d.p95);}
        }
    }
    free(values);
}
int main(int argc,char **argv) {
    if(argc!=2) {fprintf(stderr,"Usage: %s TRACE.tsv\n",argv[0]);return 2;}
    Session session={0};
    int ok=read_session(&session,argv[1]);
    if(ok) {
        group_inputs(&session);
        print_report(&session);
        if(session.unmatched || session.duplicates)
            fprintf(stderr,"Excluded %zu unmatched and %zu duplicate stage records.\n",session.unmatched,session.duplicates);
    }
    for(size_t i=0;i<session.group_count;++i) free(session.groups[i].members);
    free(session.groups);free(session.origins);free(session.inputs);
    return ok?0:1;
}
