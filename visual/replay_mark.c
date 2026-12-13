/* Build this verifier against the chosen renderer checkout; GPU compilation
   also reads its logic/ and visual/ sources from the working directory. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincodec.h>
#include <ctype.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <bench_hip.h>
#include <model_catalogue.h>

typedef struct { const char *begin,*end; } Value;
typedef struct { QftVisualSettings settings; unsigned width,height; char revision[96]; } Frame;
enum { PATH_CAP=32768, MAX_MANIFEST=1024*1024 };

static const char *space(const char *p) {return p+strspn(p," \r\n\t");}

static const char *string_end(const char *p) {
    if (*p++!='"') return NULL;
    for (;*p!='"';++p) {
        if ((unsigned char)*p<32) return NULL;
        if (*p=='\\') {
            ++p;
            if (*p=='u') {
                for (int i=0;i<4;++i) if (!isxdigit((unsigned char)*++p)) return NULL;
            } else if (!*p || !strchr("\"\\/bfnrt",*p)) return NULL;
        }
    }
    return p+1;
}

static const char *value_end(const char *p,unsigned level) {
    if (level>32) return NULL;
    if (*p=='"') return string_end(p);
    if (*p=='{' || *p=='[') {
        int object=*p=='{'; char close=object?'}':']';
        p=space(p+1);
        if (*p==close) return p+1;
        for (;;) {
            if (object) {
                p=string_end(p);
                if (!p || *space(p)!=':') return NULL;
                p=space(space(p)+1);
            }
            p=value_end(p,level+1);
            if (!p) return NULL;
            p=space(p);
            if (*p==close) return p+1;
            if (*p!=',') return NULL;
            p=space(p+1);
        }
    }
    if (!strncmp(p,"true",4) || !strncmp(p,"null",4)) return p+4;
    if (!strncmp(p,"false",5)) return p+5;
    if (*p=='-') ++p;
    if (*p=='0') ++p;
    else {
        if (*p<'1'||*p>'9') return NULL;
        p+=strspn(p,"0123456789");
    }
    if (*p=='.') {
        if (!isdigit((unsigned char)*++p)) return NULL;
        p+=strspn(p,"0123456789");
    }
    if (*p=='E'||*p=='e') {
        ++p;
        if (*p=='+'||*p=='-') ++p;
        if (!isdigit((unsigned char)*p)) return NULL;
        p+=strspn(p,"0123456789");
    }
    return p;
}

/* The mark writer emits ASCII field names and identifiers. Select direct
   members by name so a like-named field in another slider cannot match. */
static int literal(Value v,const char *s) {
    return v.begin && *v.begin=='"' && (size_t)(v.end-v.begin)==strlen(s)+2 &&
           !memcmp(v.begin+1,s,strlen(s));
}
static Value field(Value object,const char *name) {
    Value found={0};
    if (!object.begin || *object.begin!='{') return found;
    const char *p=space(object.begin+1);
    while (*p!='}') {
        const char *end=string_end(p);
        int match=literal((Value){p,end},name);
        p=space(space(end)+1);
        end=value_end(p,0);
        if (match) {
            if (found.begin) return (Value){0};
            found=(Value){p,end};
        }
        p=space(end);
        if (*p==',') p=space(p+1);
    }
    return found;
}
static int number(Value v,double *out) {
    if (!v.begin) return 0;
    char *end;
    *out=strtod(v.begin,&end);
    return end==v.end && isfinite(*out);
}
static int integer(Value v,unsigned *out) {
    double n;
    if (!number(v,&n) || n<0. || n>UINT_MAX || n!=(double)(unsigned)n) return 0;
    *out=(unsigned)n;
    return 1;
}
static Value physical(Value sliders,const char *name) {
    return field(field(sliders,name),"physical");
}
static int parse_seed(Value v,uint64_t *out) {
    if (!v.begin || *v.begin!='"' || v.end-v.begin!=18) return 0;
    uint64_t seed=0;
    for (const char *p=v.begin+1;p<v.end-1;++p) {
        int c=tolower((unsigned char)*p);
        if (!isxdigit(c)) return 0;
        seed=seed*16u+(unsigned)(c<='9'?c-'0':c-'a'+10);
    }
    *out=seed;
    return 1;
}
static int parse_frame(const char *text,Frame *frame) {
    const char *p=space(text),*end=value_end(p,0);
    if (!end || *space(end) || *p!='{') return 0;
    Value root={p,end},sliders=field(root,"sliders"),loop=field(root,"loop");
    QftVisualSettings *s=&frame->settings;
    unsigned version;
    if (!integer(field(root,"schema_version"),&version) || version!=1 ||
        !integer(field(root,"candidate_id"),&s->base_fractal) || !integer(field(root,"view"),&s->view) || s->view>=qft_base_view_count(s->base_fractal) ||
        !integer(field(root,"width"),&frame->width) || !integer(field(root,"height"),&frame->height) ||
        !frame->width || !frame->height || (uint64_t)frame->width*frame->height>UINT_MAX/4 ||
        !literal(field(root,"image"),"preview.png")) return 0;
    const char *revision=qft_candidate_revision(s->base_fractal);
    const QftModelInfo *model=qft_model_info(s->base_fractal);
    if (!revision || !literal(field(root,"candidate"),model->operator_tag)) return 0;
    Value recorded=field(root,"operator_revision");
    const char *zg_v1=qft_zg_v1_revision(s->base_fractal);
    const char *zg_v2=qft_zg_v2_revision(s->base_fractal);
    s->legacy_zg=zg_v1 && literal(recorded,zg_v1)?1u:zg_v2 && literal(recorded,zg_v2)?2u:0u;
    int quantum=qft_base_is_quantum_geometry(s->base_fractal),legacy_quantum=0;
    if (quantum && !literal(recorded,revision)) {
        char previous[64];
        size_t length=strlen(revision);
        if (length>=3 && length<sizeof previous && !strcmp(revision+length-3,"-v4")) {
            memcpy(previous,revision,length+1);
            for (int v=1;v<=3;++v) {
                previous[length-1]=(char)('0'+v);
                if (literal(recorded,previous)) legacy_quantum=v;
            }
        }
    }
    if (!literal(recorded,revision) && !legacy_quantum && !s->legacy_zg) {
        fprintf(stderr,"Revision mismatch for %s: mark %.*s, renderer %s. Select the reviewed renderer checkout.\n",
                model->operator_tag,recorded.begin?(int)(recorded.end-recorded.begin):7,recorded.begin?recorded.begin:"missing",revision);
        return -1;
    }
    /* Copy the validated mark revision before load_frame frees its text.
       The report identifies the exact operator used, including old marks. */
    size_t n=(size_t)(recorded.end-recorded.begin)-2;
    if (n>=sizeof frame->revision) return 0;
    memcpy(frame->revision,recorded.begin+1,n);
    frame->revision[n]=0;
    if (!literal(field(root,"view_name"),model->views[s->view].tag)) return 0;
    if (qft_base_has_linear_time(s->base_fractal)) {
        Value time=field(root,"simulation_time");
        // The first continuous review wrote model time inside the sliders record.
        if (!time.begin && s->base_fractal==QFT_BASE_DENSITY_CLOUD_LIVE) time=field(sliders,"simulation_time");
        if (!number(time,&s->simulation_time) || s->simulation_time<0.) return 0;
    }
    if (qft_base_is_seeded(s->base_fractal) && !parse_seed(field(root,"seed"),&s->seed)) return 0;
    if (qft_base_has_runner_controls(s->base_fractal)) {
        const char *names[]={"driver_lag","kick_separation","kick_balance"};
        double *controls[]={&s->driver_lag,&s->kick_separation,&s->kick_balance};
        for (unsigned i=0;i<sizeof names/sizeof names[0];++i) {
            Value value=physical(sliders,names[i]);
            if (value.begin && !number(value,controls[i])) return 0;
        }
    }
    if (s->base_fractal==QFT_BASE_N_BODY &&
        (!integer(physical(sliders,"body_count"),&s->body_count) ||
         !s->body_count || s->body_count>QFT_N_BODY_MAX_COUNT)) return 0;
    if (s->base_fractal==QFT_BASE_LINKED_TWIST && !number(physical(sliders,"shear_reversal"),&s->shear_reversal)) return 0;
    if (quantum) {
        Value twist=physical(sliders,"phase_twist");
        Value bend=physical(sliders,"seed_bend"),squeeze=physical(sliders,"squeeze");
        if ((legacy_quantum!=1 || twist.begin) && !number(twist,&s->phase_twist)) return 0;
        if (legacy_quantum==1 && s->phase_twist!=0.) return 0;
        if ((!legacy_quantum || legacy_quantum==3 || bend.begin) && !number(bend,&s->seed_bend)) return 0;
        if (legacy_quantum && legacy_quantum<3 && s->seed_bend!=0.) return 0;
        if (qft_base_is_quantum_pulse(s->base_fractal)) {
            if (!number(physical(sliders,"pulse_strength"),&s->pulse_strength)) return 0;
        } else {
            if ((!legacy_quantum || squeeze.begin) && !number(squeeze,&s->squeeze)) return 0;
            if (legacy_quantum && s->squeeze!=0.) return 0;
        }
    }
    /* V3 records the evolved values for inspection. Pass only slider centres
       and the original offsets to the renderer so evolution occurs exactly once. */
    return integer(physical(sliders,"depth"),&s->depth) && number(physical(sliders,"phase"),&s->phase) &&
           number(physical(sliders,"linear_gain"),&s->linear_gain) && number(physical(sliders,"quadratic_gain"),&s->quadratic_gain) &&
           number(physical(sliders,"dual_gain"),&s->dual_gain) && number(physical(sliders,"hue"),&s->hue) &&
           number(physical(sliders,"exposure"),&s->exposure) && number(field(loop,"time_re_offset"),&s->time_re_offset) &&
           number(field(loop,"time_im_offset"),&s->time_im_offset);
}

static int load_frame(const wchar_t *path,Frame *frame) {
    FILE *f=_wfopen(path,L"rb");
    if (!f) return 0;
    int ok=0;
    char *text=NULL;
    if (fseek(f,0,SEEK_END)==0) {
        long n=ftell(f);
        if (n>0 && n<=MAX_MANIFEST && fseek(f,0,SEEK_SET)==0 && (text=malloc((size_t)n+1))) {
            if (fread(text,1,(size_t)n,f)==(size_t)n && !memchr(text,0,(size_t)n)) {
                text[n]=0;
                ok=parse_frame(text,frame);
            }
        }
    }
    free(text);
    fclose(f);
    return ok;
}

static int decode_png(const wchar_t *path,const Frame *frame,uint32_t *pixels) {
    IWICImagingFactory *factory=NULL;
    IWICBitmapDecoder *decoder=NULL;
    IWICBitmapFrameDecode *image=NULL;
    IWICFormatConverter *convert=NULL;
    GUID format;
    UINT w=0,h=0;
    int ok=SUCCEEDED(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void **)&factory)) &&
        SUCCEEDED(IWICImagingFactory_CreateDecoderFromFilename(factory,path,NULL,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder)) &&
        SUCCEEDED(IWICBitmapDecoder_GetContainerFormat(decoder,&format)) && IsEqualGUID(&format,&GUID_ContainerFormatPng) &&
        SUCCEEDED(IWICBitmapDecoder_GetFrame(decoder,0,&image)) && SUCCEEDED(IWICBitmapFrameDecode_GetSize(image,&w,&h)) &&
        w==frame->width && h==frame->height && SUCCEEDED(IWICImagingFactory_CreateFormatConverter(factory,&convert)) &&
        SUCCEEDED(IWICFormatConverter_Initialize(convert,(IWICBitmapSource *)image,&GUID_WICPixelFormat32bppBGR,
                  WICBitmapDitherTypeNone,NULL,0,WICBitmapPaletteTypeCustom)) &&
        SUCCEEDED(IWICFormatConverter_CopyPixels(convert,NULL,4*w,4*w*h,(BYTE *)pixels));
    if (convert) IWICFormatConverter_Release(convert);
    if (image) IWICBitmapFrameDecode_Release(image);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    if (factory) IWICImagingFactory_Release(factory);
    return ok;
}

int wmain(int argc,wchar_t **argv) {
    if (argc!=2) {fputs("Usage: qft_replay snapshot.json\n",stderr);return 2;}
    Frame frame={0};
    int loaded=load_frame(argv[1],&frame);
    if (loaded!=1) {
        if (!loaded) fputs("Could not read the recorded frame for this renderer.\n",stderr);
        return 2;
    }
    wchar_t path[PATH_CAP],*name=NULL;
    DWORD length=GetFullPathNameW(argv[1],PATH_CAP,path,&name);
    if (!length || length>=PATH_CAP || !name || (size_t)(name-path)+wcslen(L"preview.png")>=PATH_CAP) return 2;
    wcscpy(name,L"preview.png");
    size_t count=(size_t)frame.width*frame.height;
    uint32_t *png=malloc(count*sizeof *png),*rgb=malloc(count*sizeof *rgb);
    RenderGpu *gpu=NULL;
    int result=2;
    HRESULT com=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    if (!png || !rgb || FAILED(com) || !decode_png(path,&frame,png)) {
        fputs("Could not decode the adjacent preview.png at the recorded size.\n",stderr);
        goto done;
    }
    gpu=render_gpu_open();
    if (!gpu || !render_gpu_resize(gpu,frame.width,frame.height) ||
        !render_gpu_candidate_reference(gpu,frame.width,frame.height,&frame.settings,rgb,NULL)) {
        fputs("Could not render the recorded frame with the selected AMD HIP sources.\n",stderr);
        goto done;
    }
    size_t mismatches=0;
    for (size_t i=0;i<count;++i) mismatches+=((png[i]^rgb[i])&0xffffffu)!=0;
    printf("%s %s %ux%u: %zu/%zu RGB pixels differ\n",frame.revision,
           qft_model_info(frame.settings.base_fractal)->views[frame.settings.view].tag,
           frame.width,frame.height,mismatches,count);
    result=mismatches?1:0;
done:
    if (gpu) render_gpu_close(gpu);
    if (SUCCEEDED(com)) CoUninitialize();
    free(rgb);free(png);
    return result;
}
