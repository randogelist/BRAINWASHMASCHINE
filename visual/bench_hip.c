#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bench_hip.h"
#include "bench_hip_compile.h"
#include "../logic/qft_critical_dual.h"
#include "../logic/qft_halley.h"
#include "../logic/qft_sextic.h"
#include "../logic/qft_field.h"
#include "../logic/qft_talbot.h"
#include "../logic/qft_ggh.h"
#include "../logic/qft_qqrh.h"
#include "../logic/qft_structure_map.h"
#include "../logic/qft_dynamic_shear.h"
#include "../logic/qft_dynamic_wave.h"
#include "../logic/qft_dynamic_substitution.h"
#include "../logic/qft_seeded_orbits.h"
#include "../logic/qft_seeded_witness.h"

/* Windows x64 projection of the public, versioned hipDeviceProp_tR0600
   record (ROCm HIP/include/hip/hip_runtime_api.h). Only fields used below
   are named. Load the matching R0600 function symbol explicitly. */
typedef struct {
    char name[256];
    unsigned char uuid_and_luid[32];
    uint64_t total_memory;
    unsigned char before_integrated[100];
    int integrated;
    unsigned char before_arch[760];
    char arch[256];
    unsigned char suffix[56];
} HipProperties;
_Static_assert(sizeof(void *)==8 && sizeof(HipProperties)==1472 &&
               offsetof(HipProperties,integrated)==396 && offsetof(HipProperties,arch)==1160,
               "requires the x64 HIP R0600 ABI");

/* Direct C imports from the installed AMD HIP 7 runtime. The opaque HIP
   handles are pointers in the Windows x64 public ABI. */
__declspec(dllimport) int hipInit(unsigned);
__declspec(dllimport) int hipGetDeviceCount(int *);
__declspec(dllimport) int hipGetDevicePropertiesR0600(HipProperties *,int);
__declspec(dllimport) int hipSetDevice(int);
__declspec(dllimport) const char *hipGetErrorString(int);
__declspec(dllimport) int hipModuleLoadData(void **,const void *);
__declspec(dllimport) int hipModuleGetFunction(void **,void *,const char *);
__declspec(dllimport) int hipModuleUnload(void *);
__declspec(dllimport) int hipStreamCreateWithFlags(void **,unsigned);
__declspec(dllimport) int hipStreamDestroy(void *);
__declspec(dllimport) int hipStreamSynchronize(void *);
__declspec(dllimport) int hipEventCreate(void **);
__declspec(dllimport) int hipEventRecord(void *,void *);
__declspec(dllimport) int hipEventDestroy(void *);
__declspec(dllimport) int hipEventElapsedTime(float *,void *,void *);
__declspec(dllimport) int hipMalloc(void **,size_t);
__declspec(dllimport) int hipFree(void *);
__declspec(dllimport) int hipHostMalloc(void **,size_t,unsigned);
__declspec(dllimport) int hipHostFree(void *);
__declspec(dllimport) int hipExtModuleLaunchKernel(void *,unsigned,unsigned,unsigned,
                     unsigned,unsigned,unsigned,size_t,void *,void **,void **,void *,void *,unsigned);
__declspec(dllimport) int hipMemcpyDtoHAsync(void *,void *,size_t,void *);

struct RenderGpu {
    void *stream,*start,*finish,*module,*kernel,*live_kernel,*time_kernel,*forced_kernel,*halley_kernel,*sextic_kernel,*field_kernel;
    void *mcmullen_kernel,*twist_kernel,*carry_kernel,*logistic_kernel,*pixels,*staging,*copy_start,*copy_finish;
    void *talbot_kernel,*talbot_reference,*ggh_prepass,*ggh_kernel,*ggh_reference,*ggh_axes;
    void *qqrh_kernel,*qqrh_reference;
    void *structure_kernel,*structure_reference,*golay_kernel,*golay_prepass,*golay_axes;
    void *admission_orbit_kernel,*rotor_kernel,*schur_kernel;
    void *dynamic_kernel[3],*dynamic_reference[3];
    void *seeded_kernel[2],*seeded_reference[2];
    int copy_events_tried,copy_recorded;
    unsigned width,height;
    size_t pending;
    char name[530];
    double compile_ms, module_load_ms, dispatch_ms, ms_per_tick;
};

static int ok(int status,const char *op) {
    if (!status) return 1;
    fprintf(stderr,"%s: %s (%d)\n",op,hipGetErrorString(status),status);
    return 0;
}

/* Timers are optional. A missing pair or a driver timing error must not
   prevent a completed image from reaching its consumer. */
static void create_event_pair(void **start,void **finish) {
    void *a=NULL,*b=NULL;
    if (!hipEventCreate(&a) && !hipEventCreate(&b)) {
        *start=a; *finish=b;
    } else {
        if (b) hipEventDestroy(b);
        if (a) hipEventDestroy(a);
    }
}

static double event_span(void *start,void *finish) {
    float elapsed;
    if (!start || !finish || hipEventElapsedTime(&elapsed,start,finish) ||
        !isfinite(elapsed) || elapsed<0.f) return NAN;
    return elapsed;
}

static int choose_device(RenderGpu *g,HipProperties *selected) {
    int count=0,best=-1;
    if (!ok(hipInit(0),"hipInit") ||
        !ok(hipGetDeviceCount(&count),"hipGetDeviceCount")) return 0;
    for (int i=0;i<count;++i) {
        HipProperties p;
        if (!ok(hipGetDevicePropertiesR0600(&p,i),"hipGetDevicePropertiesR0600")) continue;
        if (best<0 || p.integrated<selected->integrated ||
            (p.integrated==selected->integrated && p.total_memory>selected->total_memory)) {
            best=i; *selected=p;
        }
    }
    if (best<0) { fputs("No compatible HIP device found\n",stderr); return 0; }
    snprintf(g->name,sizeof g->name,"%s (%s)",selected->name,selected->arch);
    return ok(hipSetDevice(best),"hipSetDevice");
}

static char *read_source(const char *path,size_t *size) {
    FILE *f=fopen(path,"rb");
    if (!f) { perror(path); return NULL; }
    long length=-1;
    if (fseek(f,0,SEEK_END)==0) length=ftell(f);
    if (length<1 || fseek(f,0,SEEK_SET)!=0) { fclose(f); return NULL; }
    char *source=malloc((size_t)length+1);
    if (!source || fread(source,1,(size_t)length,f)!=(size_t)length) {
        free(source); fclose(f); return NULL;
    }
    fclose(f); source[length]='\0'; *size=(size_t)length;
    return source;
}

static int prepare_kernel(RenderGpu *g,const char *arch) {
    const char *path="visual/bench_qft.hip";
    size_t source_size=0, elf_size=0;
    char *source=read_source(path,&source_size);
    if (!source) return 0;
    LARGE_INTEGER hz, before, after;
    QueryPerformanceFrequency(&hz);
    g->ms_per_tick=1000./hz.QuadPart;
    void *elf=NULL;
    QueryPerformanceCounter(&before);
    int compiled=qft_compile_amdgpu("bench_qft.hip",source,source_size,arch,&elf,&elf_size);
    QueryPerformanceCounter(&after);
    g->compile_ms=1000.*(after.QuadPart-before.QuadPart)/hz.QuadPart;
    free(source);
    if (!compiled || !elf || !elf_size) { free(elf); return 0; }
    QueryPerformanceCounter(&before);
    int loaded=hipModuleLoadData(&g->module,elf);
    QueryPerformanceCounter(&after);
    g->module_load_ms=1000.*(after.QuadPart-before.QuadPart)/hz.QuadPart;
    free(elf);
    return ok(loaded,"hipModuleLoadData") &&
           ok(hipModuleGetFunction(&g->kernel,g->module,"qft_render_band"),"hipModuleGetFunction(band)") &&
           ok(hipModuleGetFunction(&g->live_kernel,g->module,"qft_render_live"),"hipModuleGetFunction(live)") &&
           ok(hipModuleGetFunction(&g->time_kernel,g->module,"qft_render_time"),"hipModuleGetFunction(time)") &&
           ok(hipModuleGetFunction(&g->forced_kernel,g->module,"qft_render_forced"),"hipModuleGetFunction(forced)") &&
           ok(hipModuleGetFunction(&g->halley_kernel,g->module,"qft_render_halley"),"hipModuleGetFunction(halley)") &&
           ok(hipModuleGetFunction(&g->sextic_kernel,g->module,"qft_render_sextic"),"hipModuleGetFunction(sextic)") &&
           ok(hipModuleGetFunction(&g->field_kernel,g->module,"qft_render_field"),"hipModuleGetFunction(field)") &&
           ok(hipModuleGetFunction(&g->mcmullen_kernel,g->module,"qft_render_mcmullen"),"hipModuleGetFunction(mcmullen)") &&
           ok(hipModuleGetFunction(&g->twist_kernel,g->module,"qft_render_twist"),"hipModuleGetFunction(twist)") &&
           ok(hipModuleGetFunction(&g->carry_kernel,g->module,"qft_render_carry"),"hipModuleGetFunction(carry)") &&
           ok(hipModuleGetFunction(&g->logistic_kernel,g->module,"qft_render_logistic"),"hipModuleGetFunction(logistic)") &&
           ok(hipModuleGetFunction(&g->talbot_kernel,g->module,"qft_render_talbot"),"hipModuleGetFunction(talbot)") &&
           ok(hipModuleGetFunction(&g->talbot_reference,g->module,"qft_render_talbot_reference"),"hipModuleGetFunction(talbot_reference)") &&
           ok(hipModuleGetFunction(&g->ggh_prepass,g->module,"qft_prepare_ggh"),"hipModuleGetFunction(ggh_prepass)") &&
           ok(hipModuleGetFunction(&g->ggh_kernel,g->module,"qft_render_ggh"),"hipModuleGetFunction(ggh)") &&
           ok(hipModuleGetFunction(&g->ggh_reference,g->module,"qft_render_ggh_reference"),"hipModuleGetFunction(ggh_reference)") &&
           ok(hipModuleGetFunction(&g->qqrh_kernel,g->module,"qft_render_qqrh"),"hipModuleGetFunction(qqrh)") &&
           ok(hipModuleGetFunction(&g->qqrh_reference,g->module,"qft_render_qqrh_reference"),"hipModuleGetFunction(qqrh_reference)") &&
           ok(hipModuleGetFunction(&g->structure_kernel,g->module,"qft_render_structure"),"hipModuleGetFunction(structure)") &&
           ok(hipModuleGetFunction(&g->structure_reference,g->module,"qft_render_structure_reference"),"hipModuleGetFunction(structure_reference)") &&
           ok(hipModuleGetFunction(&g->dynamic_kernel[0],g->module,"qft_render_dynamic_shear"),"hipModuleGetFunction(dynamic_shear)") &&
           ok(hipModuleGetFunction(&g->dynamic_reference[0],g->module,"qft_render_dynamic_shear_reference"),"hipModuleGetFunction(dynamic_shear_reference)") &&
           ok(hipModuleGetFunction(&g->dynamic_kernel[1],g->module,"qft_render_dynamic_wave"),"hipModuleGetFunction(dynamic_wave)") &&
           ok(hipModuleGetFunction(&g->dynamic_reference[1],g->module,"qft_render_dynamic_wave_reference"),"hipModuleGetFunction(dynamic_wave_reference)") &&
           ok(hipModuleGetFunction(&g->dynamic_kernel[2],g->module,"qft_render_dynamic_substitution"),"hipModuleGetFunction(dynamic_substitution)") &&
           ok(hipModuleGetFunction(&g->dynamic_reference[2],g->module,"qft_render_dynamic_substitution_reference"),"hipModuleGetFunction(dynamic_substitution_reference)") &&
           ok(hipModuleGetFunction(&g->seeded_kernel[0],g->module,"qft_render_seeded_orbits"),"hipModuleGetFunction(seeded_orbits)") &&
           ok(hipModuleGetFunction(&g->seeded_reference[0],g->module,"qft_render_seeded_orbits_reference"),"hipModuleGetFunction(seeded_orbits_reference)") &&
           ok(hipModuleGetFunction(&g->seeded_kernel[1],g->module,"qft_render_seeded_witness"),"hipModuleGetFunction(seeded_witness)") &&
           ok(hipModuleGetFunction(&g->seeded_reference[1],g->module,"qft_render_seeded_witness_reference"),"hipModuleGetFunction(seeded_witness_reference)") &&
           ok(hipModuleGetFunction(&g->schur_kernel,g->module,"qft_render_schur_pairs"),"hipModuleGetFunction(schur_pairs)") &&
           ok(hipModuleGetFunction(&g->rotor_kernel,g->module,"qft_render_rotor_pairs"),"hipModuleGetFunction(rotor_pairs)") &&
           ok(hipModuleGetFunction(&g->admission_orbit_kernel,g->module,"qft_render_admission_orbit"),"hipModuleGetFunction(admission_orbit)") &&
           ok(hipModuleGetFunction(&g->golay_kernel,g->module,"qft_render_golay"),"hipModuleGetFunction(golay)") &&
           ok(hipModuleGetFunction(&g->golay_prepass,g->module,"qft_prepare_golay"),"hipModuleGetFunction(golay_prepass)");
}

RenderGpu *render_gpu_open(void) {
    RenderGpu *g=calloc(1,sizeof *g);
    HipProperties selected={0};
    if (!g) return NULL;
    if (choose_device(g,&selected) && prepare_kernel(g,selected.arch) &&
        ok(hipStreamCreateWithFlags(&g->stream,1),"hipStreamCreateWithFlags")) {
        create_event_pair(&g->start,&g->finish);
        g->dispatch_ms=NAN;
        return g;
    }
    render_gpu_close(g);
    return NULL;
}

const char *render_gpu_name(RenderGpu *g) { return g->name; }
double render_gpu_compile_ms(RenderGpu *g) { return g->compile_ms; }
double render_gpu_module_load_ms(RenderGpu *g) { return g->module_load_ms; }
double render_gpu_dispatch_ms(RenderGpu *g) { return g->dispatch_ms; }

static void release_buffers(RenderGpu *g) {
    if (g->ggh_axes) hipFree(g->ggh_axes);
    if (g->golay_axes) hipFree(g->golay_axes);
    if (g->staging) hipHostFree(g->staging);
    if (g->pixels) hipFree(g->pixels);
    g->golay_axes=g->ggh_axes=g->staging=g->pixels=NULL;
    g->width=g->height=0;
}

int render_gpu_resize(RenderGpu *g,unsigned w,unsigned h) {
    if (!w || !h || (uint64_t)w*h>UINT_MAX/2u || g->pending) return 0;
    if (w==g->width && h==g->height) return 1;
    release_buffers(g);
    size_t bytes=(size_t)w*h*2*sizeof(uint32_t);
    if (!ok(hipMalloc(&g->pixels,bytes),"hipMalloc") ||
        !ok(hipHostMalloc(&g->staging,bytes,0),"hipHostMalloc")) {
        release_buffers(g);
        return 0;
    }
    g->width=w; g->height=h;
    return 1;
}

static int uses_antipodal_pairs(const RenderGpu *g,const void *kernel) {
    return kernel==g->mcmullen_kernel || kernel==g->twist_kernel || kernel==g->qqrh_kernel || kernel==g->rotor_kernel || kernel==g->schur_kernel;
}

static int submit(RenderGpu *g,void *kernel,unsigned w,unsigned rows,size_t bytes,void **params,int time_copy) {
    g->dispatch_ms=NAN;
    g->copy_recorded=0;
    /* HIP dispatch events are attached directly to the kernel command. Their
       interval excludes readback and host synchronization. */
    int dynamic=kernel==g->dynamic_kernel[0] || kernel==g->dynamic_kernel[1] || kernel==g->dynamic_kernel[2] ||
                kernel==g->seeded_kernel[0] || kernel==g->seeded_kernel[1];
    unsigned block_x=uses_antipodal_pairs(g,kernel) || kernel==g->talbot_kernel || kernel==g->structure_kernel || dynamic ? 16:8;
    unsigned block_y=64/block_x;
    int precomputed=kernel==g->ggh_kernel || kernel==g->golay_kernel;
    void *start=precomputed?NULL:g->start;
    if (!ok(hipExtModuleLaunchKernel(kernel,(w+block_x-1)/block_x*block_x,(rows+block_y-1)/block_y*block_y,1,
                                     block_x,block_y,1,0,g->stream,params,NULL,start,g->finish,0),
            "hipExtModuleLaunchKernel")) {
        if (precomputed) hipStreamSynchronize(g->stream);
        return 0;
    }
    int started=time_copy && g->copy_start && !hipEventRecord(g->copy_start,g->stream);
    if (!ok(hipMemcpyDtoHAsync(g->staging,g->pixels,bytes,g->stream),"hipMemcpyDtoHAsync")) {
        hipStreamSynchronize(g->stream);
        return 0;
    }
    g->copy_recorded=started && !hipEventRecord(g->copy_finish,g->stream);
    g->pending=bytes;
    return 1;
}

int render_gpu_submit(RenderGpu *g,unsigned w,unsigned h,unsigned first,unsigned rows,
                      unsigned depth,double cos_phase,double sin_phase) {
    if (g->pending || w!=g->width || h!=g->height ||
        first>=h || !rows || rows>h-first) return 0;
    size_t bytes=(size_t)w*rows*2*sizeof(uint32_t);
    void *params[]={&w,&h,&first,&rows,&depth,&cos_phase,&sin_phase,&g->pixels};
    return submit(g,g->kernel,w,rows,bytes,params,0);
}

static int complete(RenderGpu *g,uint32_t *output,QftGpuTiming *timing) {
    if (!output || !g->pending) return 0;
    LARGE_INTEGER before,ready,copied;
    if (timing) QueryPerformanceCounter(&before);
    if (!ok(hipStreamSynchronize(g->stream),"hipStreamSynchronize")) return 0;
    if (timing) QueryPerformanceCounter(&ready);
    memcpy(output,g->staging,g->pending);
    if (timing) QueryPerformanceCounter(&copied);
    g->pending=0;
    g->dispatch_ms=event_span(g->start,g->finish);
    if (timing) {
        timing->dispatch_ms=g->dispatch_ms;
        timing->readback_span_ms=g->copy_recorded ? event_span(g->copy_start,g->copy_finish) : NAN;
        timing->wait_ms=(ready.QuadPart-before.QuadPart)*g->ms_per_tick;
        timing->host_copy_ms=(copied.QuadPart-ready.QuadPart)*g->ms_per_tick;
    }
    return 1;
}

int render_gpu_read(RenderGpu *g,uint32_t *output) {
    return complete(g,output,NULL);
}

static int live_frame(RenderGpu *g,unsigned w,unsigned h,const QftVisualSettings *settings,
                      uint32_t *rgb,QftGpuTiming *timing,int reference) {
    if (!g || !settings || !rgb) return 0;
    LARGE_INTEGER start_prepare,before,submitted;
    if (timing) QueryPerformanceCounter(&start_prepare);
    QftVisualSettings s=*settings;
    if (!s.base_fractal) s.base_fractal=QFT_BASE_CRITICAL_DUAL;
    double tau_re=1.+s.time_re_offset;
    void *kernel;
    switch (s.base_fractal) {
    case QFT_BASE_CRITICAL_DUAL:
        kernel=(tau_re==1. && s.time_im_offset==0.) ? g->live_kernel : g->time_kernel;
        break;
    case QFT_BASE_FORCED_ADMISSION:
        kernel=g->forced_kernel;
        break;
    case QFT_BASE_HALLEY:
        kernel=g->halley_kernel;
        break;
    case QFT_BASE_SEXTIC:
        kernel=g->sextic_kernel;
        if (s.root_sheet_swap>1) return 0;
        break;
    case QFT_BASE_MCMULLEN:
        kernel=reference?g->field_kernel:g->mcmullen_kernel;
        break;
    case QFT_BASE_LINKED_TWIST:
        if (!(s.shear_reversal>=0. && s.shear_reversal<=1.)) return 0;
        kernel=reference?g->field_kernel:g->twist_kernel;
        break;
    case QFT_BASE_PASCAL_CARRY:
        kernel=reference?g->field_kernel:g->carry_kernel;
        break;
    case QFT_BASE_FORCED_LOGISTIC:
        kernel=reference?g->field_kernel:g->logistic_kernel;
        break;
    case QFT_BASE_TALBOT:
        kernel=reference?g->talbot_reference:g->talbot_kernel;
        break;
    case QFT_BASE_GGH_TORUS:
        /* GGH amplitudes and their normalization are defined for the GUI time loop. */
        if (fabs(s.time_re_offset)>1. || fabs(s.time_im_offset)>1.) return 0;
        kernel=reference?g->ggh_reference:g->ggh_kernel;
        break;
    case QFT_BASE_CIRCLE_PACKING:
    case QFT_BASE_GOLAY_PAIR:
    case QFT_BASE_OPEN_BAKER:
    case QFT_BASE_MENGER_SECTION:
    case QFT_BASE_ADMISSION_ORBIT:
    case QFT_BASE_ADMISSION_SHELL:
    case QFT_BASE_KICKED_ROTOR:
    case QFT_BASE_BLINKING_VORTEX:
    case QFT_BASE_SCATTERING_WALK:
    case QFT_BASE_KICKED_SPIN:
    case QFT_BASE_ECHO_LATTICE:
    case QFT_BASE_WITNESS_RELAY:
    case QFT_BASE_SCHUR_DISK:
    case QFT_BASE_CONE_COCYCLE:
    case QFT_BASE_FOURIER_ATLAS:
    case QFT_BASE_SYLVESTER_GATE:
    case QFT_BASE_WEDGE_CLOVER:
    case QFT_BASE_WEDGE_MIRROR:
    case QFT_BASE_WEDGE_ECHO:
    case QFT_BASE_WEDGE_FOLD:
    case QFT_BASE_WEDGE_GATE:
    case QFT_BASE_QQRH_WEDGE:
        /* Bound components before squaring. Allow the desktop loop's
           binary64 rounding at points on the unit circle. */
        if (fabs(s.time_re_offset)>2. || fabs(s.time_im_offset)>2. ||
            s.time_re_offset*s.time_re_offset+s.time_im_offset*s.time_im_offset>1.+8.*DBL_EPSILON) return 0;
        if (s.base_fractal<QFT_BASE_CIRCLE_PACKING) kernel=reference?g->qqrh_reference:g->qqrh_kernel;
        else if (s.base_fractal==QFT_BASE_SCHUR_DISK && !reference) kernel=g->schur_kernel;
        else if (qft_base_is_seeded(s.base_fractal)) {
            unsigned family=s.base_fractal>=QFT_BASE_FOURIER_ATLAS;
            kernel=reference?g->seeded_reference[family]:g->seeded_kernel[family];
        } else if (s.base_fractal==QFT_BASE_KICKED_ROTOR && !reference) kernel=g->rotor_kernel;
        else if (s.base_fractal>=QFT_BASE_KICKED_ROTOR) {
            unsigned family=(s.base_fractal-QFT_BASE_KICKED_ROTOR)/2;
            kernel=reference?g->dynamic_reference[family]:g->dynamic_kernel[family];
        } else if (reference) kernel=g->structure_reference;
        else if (s.base_fractal==QFT_BASE_GOLAY_PAIR) kernel=g->golay_kernel;
        else if (s.base_fractal==QFT_BASE_ADMISSION_ORBIT) kernel=g->admission_orbit_kernel;
        else kernel=g->structure_kernel;
        break;
    case QFT_BASE_JULIA:
    case QFT_BASE_PHOENIX:
    case QFT_BASE_GASKET:
    case QFT_BASE_LATTES:
    case QFT_BASE_CAYLEY:
        kernel=g->field_kernel;
        break;
    default:
        return 0;
    }
    if (s.depth>QFT_CRITICAL_MAX_DEPTH || s.view>2 || !isfinite(s.phase) || !isfinite(s.hue) ||
        !isfinite(s.time_re_offset) || !isfinite(s.time_im_offset) ||
        !(s.linear_gain>=0. && s.linear_gain<=2. && s.quadratic_gain>=0. && s.quadratic_gain<=2. &&
          s.dual_gain>=0. && s.dual_gain<=8. && s.exposure>=0. && s.exposure<=2.)) return 0;
    if (!render_gpu_resize(g,w,h)) return 0;
    double cos_phase=cos(s.phase),sin_phase=sin(s.phase);
    float hue_cos=(float)cos(s.hue),hue_sin=(float)(sin(s.hue)*0.57735026918962576451);
    float dual_gain=(float)s.dual_gain,exposure=(float)s.exposure;
    /* The original kernel consumes only the prefix through g->pixels. */
    void *params[]={&w,&h,&s.depth,&cos_phase,&sin_phase,&s.linear_gain,&s.quadratic_gain,
                    &dual_gain,&hue_cos,&hue_sin,&exposure,&s.view,&g->pixels,&tau_re,&s.time_im_offset};
    QftHalleyMap map;
    QftSexticMap sextic;
    QftTalbotMap talbot;
    QftGghMap ggh;
    QftQqrhMap qqrh;
    QftStructureMap structure={0};
    union {
        QftDynamicShearMap shear;
        QftDynamicWaveMap wave;
        QftDynamicSubstitutionMap substitution;
        QftSeededOrbitsMap seeded_orbits;
        QftSeededWitnessMap seeded_witness;
    } dynamics;
    QftFieldMap field;
    void *map_params[]={&w,&h,&s.depth,&cos_phase,&sin_phase,NULL,
                         &dual_gain,&hue_cos,&hue_sin,&exposure,&s.view,&g->pixels,&s.root_sheet_swap};
    void **arguments=params;
    if (s.base_fractal==QFT_BASE_HALLEY) {
        map=qft_halley_map(s.linear_gain,s.quadratic_gain,tau_re,s.time_im_offset);
        map_params[5]=&map;
        arguments=map_params;
    } else if (s.base_fractal==QFT_BASE_SEXTIC) {
        sextic=qft_sextic_map_offset(s.linear_gain,s.quadratic_gain,s.time_re_offset,s.time_im_offset);
        map_params[5]=&sextic;
        arguments=map_params;
    } else if (s.base_fractal==QFT_BASE_TALBOT) {
        talbot=qft_talbot_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,s.time_im_offset);
        map_params[5]=&talbot;
        arguments=map_params;
    } else if (s.base_fractal==QFT_BASE_GGH_TORUS) {
        ggh=qft_ggh_map(s.depth,s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                        s.time_re_offset,s.time_im_offset);
        map_params[5]=&ggh;
        if (!reference && !g->ggh_axes) {
            size_t entries=2*((size_t)w+h)-1;
            if (!ok(hipMalloc(&g->ggh_axes,entries*sizeof(QftGghAxis)),"hipMalloc(ggh_axes)")) return 0;
        }
        map_params[12]=&g->ggh_axes;
        arguments=map_params;
    } else if (s.base_fractal>=QFT_BASE_QQRH_WEDGE && s.base_fractal<=QFT_BASE_WEDGE_GATE) {
        qqrh=qft_qqrh_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                          s.time_re_offset,s.time_im_offset);
        qqrh.candidate=s.base_fractal;
        map_params[5]=&qqrh;
        arguments=map_params;

    } else if (qft_base_is_seeded(s.base_fractal)) {
        if (s.base_fractal<QFT_BASE_FOURIER_ATLAS) {
            dynamics.seeded_orbits=qft_seeded_orbits_map(s.base_fractal-QFT_BASE_WITNESS_RELAY,s.seed,
                s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,s.time_re_offset,s.time_im_offset);
        } else {
            dynamics.seeded_witness=qft_seeded_witness_map(s.base_fractal-QFT_BASE_FOURIER_ATLAS,s.seed,
                s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,s.time_re_offset,s.time_im_offset);
        }
        map_params[5]=&dynamics;
        arguments=map_params;
    } else if (s.base_fractal>=QFT_BASE_KICKED_ROTOR && s.base_fractal<=QFT_BASE_ECHO_LATTICE) {
        switch (s.base_fractal) {
        case QFT_BASE_KICKED_ROTOR:
        case QFT_BASE_BLINKING_VORTEX:
            dynamics.shear=qft_dynamic_shear_map(s.base_fractal-QFT_BASE_KICKED_ROTOR,
                                             s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             s.time_re_offset,s.time_im_offset); break;
        case QFT_BASE_SCATTERING_WALK:
        case QFT_BASE_KICKED_SPIN:
            dynamics.wave=qft_dynamic_wave_map(s.base_fractal-QFT_BASE_SCATTERING_WALK,
                                             s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             s.time_re_offset,s.time_im_offset);
            qft_dynamic_wave_prepare(&dynamics.wave,s.depth);
            break;
        case QFT_BASE_ECHO_LATTICE:
            dynamics.substitution=qft_dynamic_substitution_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             s.time_re_offset,s.time_im_offset); break;
        }
        map_params[5]=&dynamics;
        arguments=map_params;
    } else if (s.base_fractal>=QFT_BASE_CIRCLE_PACKING && s.base_fractal<=QFT_BASE_ADMISSION_SHELL) {
        structure.candidate=s.base_fractal;
        switch (s.base_fractal) {
        case QFT_BASE_CIRCLE_PACKING:
            structure.model.packing=qft_packing_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             s.time_re_offset,s.time_im_offset); break;
        case QFT_BASE_GOLAY_PAIR:
            structure.model.golay=qft_golay_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             s.time_re_offset,s.time_im_offset);
            if (!reference && !g->golay_axes &&
                !ok(hipMalloc(&g->golay_axes,((size_t)w+h)*sizeof(QftGolayAxis)),"hipMalloc(golay_axes)")) return 0;
            break;
        case QFT_BASE_OPEN_BAKER:
            structure.model.baker=qft_baker_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             s.time_re_offset,s.time_im_offset); break;
        case QFT_BASE_ADMISSION_ORBIT:
            structure.model.admission_orbit=qft_admission_orbit_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             tau_re,s.time_im_offset); break;
        case QFT_BASE_ADMISSION_SHELL:
            structure.model.admission_shell=qft_admission_shell_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             s.time_re_offset,s.time_im_offset); break;
        default:
            structure.model.sponge=qft_sponge_map(s.linear_gain,s.quadratic_gain,cos_phase,sin_phase,
                                             s.time_re_offset,s.time_im_offset); break;
        }
        map_params[5]=kernel==g->admission_orbit_kernel?(void *)&structure.model.admission_orbit:(void *)&structure;
        map_params[12]=&g->golay_axes;
        arguments=map_params;
    } else if (s.base_fractal>=QFT_BASE_JULIA && s.base_fractal<=QFT_BASE_FORCED_LOGISTIC) {
        field=qft_field_map(s.base_fractal,s.linear_gain,s.quadratic_gain,s.time_re_offset,s.time_im_offset);
        if (s.base_fractal==QFT_BASE_LINKED_TWIST) field.a=s.shear_reversal;
        map_params[5]=&field;
        map_params[12]=&s.base_fractal;
        arguments=map_params;
    }
    if (timing) {
        if (!g->copy_events_tried) {
            create_event_pair(&g->copy_start,&g->copy_finish);
            g->copy_events_tried=1;
        }
        QueryPerformanceCounter(&before);
        timing->prepare_ms=(before.QuadPart-start_prepare.QuadPart)*g->ms_per_tick;
    }
    unsigned cols=kernel==g->talbot_kernel?(w+1)/2:w;
    unsigned rows=uses_antipodal_pairs(g,kernel) || kernel==g->talbot_kernel?(h+1)/2:h;
    if (kernel==g->ggh_kernel) {
        unsigned diagonals=w+h-1;
        void *line_args[]={&w,&h,&s.depth,&ggh,&g->ggh_axes};
        if (!ok(hipExtModuleLaunchKernel(g->ggh_prepass,(diagonals+63)/64*64,1,1,64,1,1,0,
                                         g->stream,line_args,NULL,g->start,NULL,0),
                "hipExtModuleLaunchKernel(ggh_prepass)")) return 0;
    }
    if (kernel==g->golay_kernel) {
        unsigned lines=w>h?w:h;
        void *line_args[]={&w,&h,&s.depth,&structure.model.golay,&g->golay_axes};
        if (!ok(hipExtModuleLaunchKernel(g->golay_prepass,(lines+63)/64*64,1,1,64,1,1,0,
                                         g->stream,line_args,NULL,g->start,NULL,0),"hipExtModuleLaunchKernel(golay_prepass)")) return 0;
    }
    if (!submit(g,kernel,cols,rows,(size_t)w*h*sizeof *rgb,arguments,timing!=NULL)) return 0;
    if (timing) {
        QueryPerformanceCounter(&submitted);
        timing->submit_ms=(submitted.QuadPart-before.QuadPart)*g->ms_per_tick;
    }
    return complete(g,rgb,timing);
}

int render_gpu_live_timed(RenderGpu *g,unsigned w,unsigned h,const QftVisualSettings *settings,
                          uint32_t *rgb,QftGpuTiming *timing) {
    return live_frame(g,w,h,settings,rgb,timing,0);
}

int render_gpu_mcmullen_reference(RenderGpu *g,unsigned w,unsigned h,const QftVisualSettings *settings,
                                  uint32_t *rgb,QftGpuTiming *timing) {
    return settings && settings->base_fractal==QFT_BASE_MCMULLEN && live_frame(g,w,h,settings,rgb,timing,1);
}

int render_gpu_candidate_reference(RenderGpu *g,unsigned w,unsigned h,const QftVisualSettings *settings,
                                   uint32_t *rgb,QftGpuTiming *timing) {
    if (!settings) return 0;
    switch (settings->base_fractal) {
    case QFT_BASE_MCMULLEN:
    case QFT_BASE_LINKED_TWIST:
    case QFT_BASE_PASCAL_CARRY:
    case QFT_BASE_FORCED_LOGISTIC:
    case QFT_BASE_TALBOT:
    case QFT_BASE_GGH_TORUS:
    case QFT_BASE_CIRCLE_PACKING:
    case QFT_BASE_GOLAY_PAIR:
    case QFT_BASE_OPEN_BAKER:
    case QFT_BASE_MENGER_SECTION:
    case QFT_BASE_ADMISSION_ORBIT:
    case QFT_BASE_ADMISSION_SHELL:
    case QFT_BASE_KICKED_ROTOR:
    case QFT_BASE_BLINKING_VORTEX:
    case QFT_BASE_SCATTERING_WALK:
    case QFT_BASE_KICKED_SPIN:
    case QFT_BASE_ECHO_LATTICE:
    case QFT_BASE_WITNESS_RELAY:
    case QFT_BASE_SCHUR_DISK:
    case QFT_BASE_CONE_COCYCLE:
    case QFT_BASE_FOURIER_ATLAS:
    case QFT_BASE_SYLVESTER_GATE:
    case QFT_BASE_WEDGE_CLOVER:
    case QFT_BASE_WEDGE_MIRROR:
    case QFT_BASE_WEDGE_ECHO:
    case QFT_BASE_WEDGE_FOLD:
    case QFT_BASE_WEDGE_GATE:
    case QFT_BASE_QQRH_WEDGE:
        break;
    default:
        return 0;
    }
    return live_frame(g,w,h,settings,rgb,timing,1);
}

int render_gpu_live(RenderGpu *g,unsigned w,unsigned h,const QftVisualSettings *settings,uint32_t *rgb) {
    return render_gpu_live_timed(g,w,h,settings,rgb,NULL);
}

void render_gpu_close(RenderGpu *g) {
    if (!g) return;
    if (g->stream) hipStreamSynchronize(g->stream);
    release_buffers(g);
    if (g->copy_finish) hipEventDestroy(g->copy_finish);
    if (g->copy_start) hipEventDestroy(g->copy_start);
    if (g->finish) hipEventDestroy(g->finish);
    if (g->start) hipEventDestroy(g->start);
    if (g->stream) hipStreamDestroy(g->stream);
    if (g->module) hipModuleUnload(g->module);
    free(g);
}
