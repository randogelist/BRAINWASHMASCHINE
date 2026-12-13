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
#include "../logic/qft_archive.h"
#include "../logic/qft_zeta.h"
#include "../logic/qft_generators.h"
#define ZG_CAMERA_ONLY
#include "zg_film.h"
#undef ZG_CAMERA_ONLY
#include "../logic/qft_dynamic_wave.h"
#include "../logic/qft_dynamic_substitution.h"
#include "../logic/qft_seeded_orbits.h"
#include "../logic/qft_seeded_witness.h"
#include "rho_portrait.h"
#include "qg_render_map.h"
#include "five_body_frame.h"
#include "n_body_frame.h"
#include "../logic/qft_moving_fields.h"
#include "../logic/qft_runner_maps.h"
#include "../logic/qft_advanced_maps.h"
#include "../logic/qft_geometric_maps.h"
#include "../logic/qft_structure_maps.h"
#include "rho_equivalence.h"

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
__declspec(dllimport) int hipMemcpyHtoDAsync(void *,const void *,size_t,void *);

struct RenderGpu {
    void *stream,*start,*finish,*module,*kernel,*live_kernel,*time_kernel,*forced_kernel,*halley_kernel,*sextic_kernel,*field_kernel;
    void *mcmullen_kernel,*twist_kernel,*carry_kernel,*logistic_kernel,*pixels,*staging,*copy_start,*copy_finish;
    void *talbot_kernel,*talbot_reference,*ggh_prepass,*ggh_kernel,*ggh_reference,*ggh_axes;
    void *qqrh_kernel,*qqrh_reference;
    void *structure_kernel,*structure_reference,*golay_kernel,*golay_prepass,*golay_axes;
    void *admission_orbit_kernel,*rotor_kernel,*schur_kernel;
    void *dynamic_kernel[3],*dynamic_reference[3];
    void *archive_kernel[5];
    void *zeta_kernel[5],*zeta_clear,*zeta_strokes,*zeta_film;
    void *zg_edges,*zg_shade,*zg_data,*zg_clear,*zg_film,*zg_basis,*zg_reuse,*zg_cache,*zg_fine,*zg_resolve_wreath;
    ZgCamera zg_camera_anchor;
    ZgParameters zg_camera_center;
    ZgTable *zg_table,*zg_edited;
    ZgParameters zg_parameters;
    unsigned zg_active_id,zg_active_depth;
    void *seeded_kernel[2],*seeded_reference[2];
    void *rho_kernel,*rho_reference,*rho_check;
    void *five_body_kernel,*five_body_reference,*density_cloud_kernel,*density_cloud_reference;
    void *n_body_kernel,*n_body_reference,*n_body_prepass,*n_body_device,*n_body_tiles,*n_body_staging;
    void *herglotz_prepare,*herglotz_markers,*herglotz_prepare_spans,*herglotz_nodes,*herglotz_spans;
    QftNBodyOrbit *n_body_orbits[12];
    unsigned n_body_next;
    QftFiveBodyOrbit *five_body_orbits[4];
    uint64_t five_body_seeds[4];
    unsigned five_body_next;
    QftFiveBodyCursor cloud_cursor[4];
    void *moving_field_kernel,*moving_field_reference,*layered_field_kernel,*layered_field_reference;
    void *layered_prepass,*layered_rows,*orbit_field_kernel[5],*orbit_field_reference;
    void *runner_map_kernel,*runner_map_reference,*extended_map_kernel,*extended_map_reference;
    void *advanced_map_kernel[5],*advanced_map_reference,*holonomy_prepass,*holonomy_axes;
    void *geometric_map_kernel[5],*geometric_map_reference,*refraction_prepass,*refraction_axes;
    void *structure_map_kernel[5],*structure_map_reference,*jacobi_prepass,*jacobi_axes;
    unsigned cloud_next;
    void *quantum_kernel,*quantum_reference,*quantum_prepare,*quantum_expand,*quantum_bend;
    void *quantum_prepare_squeeze,*quantum_expand_squeeze,*quantum_prefixes;
    void *quantum_indices,*quantum_radii,*quantum_readings;
    unsigned quantum_count,quantum_bend_count;
    int quantum_bend_ready;
    void *quantum_bend_cells;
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
    if (!ok(loaded,"hipModuleLoadData")) return 0;
    for (unsigned i=0;i<5;i++) {
        char name[48];
        snprintf(name,sizeof name,"qft_render_archive_%u",i);
        if (!ok(hipModuleGetFunction(&g->archive_kernel[i],g->module,name),name)) return 0;
        snprintf(name,sizeof name,"qft_zeta_%u",i);
        if (!ok(hipModuleGetFunction(&g->zeta_kernel[i],g->module,name),name)) return 0;
    }
    if (!ok(hipModuleGetFunction(&g->zg_clear,g->module,"zg_clear"),"generator clear") ||
        !ok(hipModuleGetFunction(&g->zg_resolve_wreath,g->module,"zg_resolve_wreath"),"resolve deep wreath") ||
        !ok(hipModuleGetFunction(&g->zg_basis,g->module,"zg_basis"),"generator basis") ||
        !ok(hipModuleGetFunction(&g->zg_reuse,g->module,"zg_reuse"),"generator copies") ||
        !ok(hipModuleGetFunction(&g->zg_edges,g->module,"zg_edges"),"generator edges") ||
        !ok(hipModuleGetFunction(&g->zg_shade,g->module,"zg_shade"),"generator shade")) return 0;
    if (!ok(hipModuleGetFunction(&g->zeta_clear,g->module,"qft_zeta_clear"),"zeta clear") ||
        !ok(hipModuleGetFunction(&g->zeta_strokes,g->module,"qft_zeta_strokes"),"zeta strokes")) return 0;
#define QFT_ORBIT_NAME(NAME,FIELD,DRIVER) "qft_render_orbit_" #NAME,
    const char *const orbit_names[]={QFT_FIELD_PAIRS(QFT_ORBIT_NAME)};
#undef QFT_ORBIT_NAME
    for (unsigned i=0;i<sizeof orbit_names/sizeof orbit_names[0];++i)
        if (!ok(hipModuleGetFunction(&g->orbit_field_kernel[i],g->module,orbit_names[i]),orbit_names[i])) return 0;
#define QFT_ADVANCED_NAME(NAME,KIND) "qft_render_advanced_" #NAME,
    const char *const advanced_names[]={QFT_ADVANCED_MAPS(QFT_ADVANCED_NAME)};
#undef QFT_ADVANCED_NAME
    for (unsigned i=0;i<sizeof advanced_names/sizeof advanced_names[0];++i)
        if (!ok(hipModuleGetFunction(&g->advanced_map_kernel[i],g->module,advanced_names[i]),advanced_names[i])) return 0;
#define QFT_GEOMETRIC_NAME(NAME,KIND) "qft_render_geometric_" #NAME,
    const char *const geometric_names[]={QFT_GEOMETRIC_MAPS(QFT_GEOMETRIC_NAME)};
#undef QFT_GEOMETRIC_NAME
    for (unsigned i=0;i<sizeof geometric_names/sizeof geometric_names[0];++i)
        if (!ok(hipModuleGetFunction(&g->geometric_map_kernel[i],g->module,geometric_names[i]),geometric_names[i])) return 0;
#define QFT_STRUCTURE_NAME(NAME,KIND) "qft_render_structure_field_" #NAME,
    const char *const structure_names[]={QFT_STRUCTURE_MAPS(QFT_STRUCTURE_NAME)};
#undef QFT_STRUCTURE_NAME
    for (unsigned i=0;i<sizeof structure_names/sizeof structure_names[0];++i)
        if (!ok(hipModuleGetFunction(&g->structure_map_kernel[i],g->module,structure_names[i]),structure_names[i])) return 0;
    return ok(hipModuleGetFunction(&g->kernel,g->module,"qft_render_band"),"hipModuleGetFunction(band)") &&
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
           ok(hipModuleGetFunction(&g->n_body_kernel,g->module,"qft_render_n_body"),"hipModuleGetFunction(n_body)") &&
           ok(hipModuleGetFunction(&g->n_body_reference,g->module,"qft_render_n_body_reference"),"hipModuleGetFunction(n_body_reference)") &&
           ok(hipModuleGetFunction(&g->herglotz_prepare,g->module,"qft_prepare_herglotz"),"hipModuleGetFunction(herglotz_prepare)") &&
           ok(hipModuleGetFunction(&g->herglotz_prepare_spans,g->module,"qft_prepare_herglotz_spans"),"hipModuleGetFunction(herglotz_spans)") &&
           ok(hipModuleGetFunction(&g->herglotz_markers,g->module,"qft_project_herglotz_markers"),"hipModuleGetFunction(herglotz_markers)") &&
           ok(hipModuleGetFunction(&g->n_body_prepass,g->module,"qft_prepare_n_body_tiles"),"hipModuleGetFunction(n_body_prepass)") &&
           ok(hipModuleGetFunction(&g->five_body_kernel,g->module,"qft_render_five_body"),"hipModuleGetFunction(five_body)") &&
           ok(hipModuleGetFunction(&g->five_body_reference,g->module,"qft_render_five_body_reference"),"hipModuleGetFunction(five_body_reference)") &&
           ok(hipModuleGetFunction(&g->density_cloud_kernel,g->module,"qft_render_density_cloud"),"hipModuleGetFunction(density_cloud)") &&
           ok(hipModuleGetFunction(&g->density_cloud_reference,g->module,"qft_render_density_cloud_reference"),"hipModuleGetFunction(density_cloud_reference)") &&
           ok(hipModuleGetFunction(&g->moving_field_kernel,g->module,"qft_render_moving_field"),"hipModuleGetFunction(moving_field)") &&
           ok(hipModuleGetFunction(&g->moving_field_reference,g->module,"qft_render_moving_field_reference"),"hipModuleGetFunction(moving_field_reference)") &&
           ok(hipModuleGetFunction(&g->layered_prepass,g->module,"qft_prepare_layered_rows"),"hipModuleGetFunction(layered_prepass)") &&
           ok(hipModuleGetFunction(&g->layered_field_kernel,g->module,"qft_render_layered_field"),"hipModuleGetFunction(layered_field)") &&
           ok(hipModuleGetFunction(&g->layered_field_reference,g->module,"qft_render_layered_field_reference"),"hipModuleGetFunction(layered_field_reference)") &&
           ok(hipModuleGetFunction(&g->orbit_field_reference,g->module,"qft_render_orbit_field_reference"),"hipModuleGetFunction(orbit_field_reference)") &&
           ok(hipModuleGetFunction(&g->runner_map_kernel,g->module,"qft_render_runner_map"),"hipModuleGetFunction(runner_map)") &&
           ok(hipModuleGetFunction(&g->runner_map_reference,g->module,"qft_render_runner_map_reference"),"hipModuleGetFunction(runner_map_reference)") &&
           ok(hipModuleGetFunction(&g->extended_map_kernel,g->module,"qft_render_extended_map"),"hipModuleGetFunction(extended_map)") &&
           ok(hipModuleGetFunction(&g->extended_map_reference,g->module,"qft_render_extended_map_reference"),"hipModuleGetFunction(extended_map_reference)") &&
           ok(hipModuleGetFunction(&g->advanced_map_reference,g->module,"qft_render_advanced_reference"),"hipModuleGetFunction(advanced_map_reference)") &&
           ok(hipModuleGetFunction(&g->geometric_map_reference,g->module,"qft_render_geometric_reference"),"hipModuleGetFunction(geometric_map_reference)") &&
           ok(hipModuleGetFunction(&g->structure_map_reference,g->module,"qft_render_structure_map_reference"),"hipModuleGetFunction(structure_map_reference)") &&
           ok(hipModuleGetFunction(&g->jacobi_prepass,g->module,"qft_prepare_jacobi_axes"),"hipModuleGetFunction(jacobi_prepass)") &&
           ok(hipModuleGetFunction(&g->refraction_prepass,g->module,"qft_prepare_refraction_axes"),"hipModuleGetFunction(refraction_prepass)") &&
           ok(hipModuleGetFunction(&g->holonomy_prepass,g->module,"qft_prepare_holonomy_axes"),"hipModuleGetFunction(holonomy_prepass)") &&
           ok(hipModuleGetFunction(&g->quantum_kernel,g->module,"qft_render_quantum_geometry"),"hipModuleGetFunction(quantum)") &&
           ok(hipModuleGetFunction(&g->quantum_reference,g->module,"qft_render_quantum_geometry_reference"),"hipModuleGetFunction(quantum_reference)") &&
           ok(hipModuleGetFunction(&g->quantum_prepare,g->module,"qft_prepare_quantum_geometry"),"hipModuleGetFunction(quantum_prepare)") &&
           ok(hipModuleGetFunction(&g->quantum_expand,g->module,"qft_expand_quantum_geometry"),"hipModuleGetFunction(quantum_expand)") &&
           ok(hipModuleGetFunction(&g->quantum_bend,g->module,"qft_apply_quantum_bend"),"hipModuleGetFunction(quantum_bend)") &&
           ok(hipModuleGetFunction(&g->quantum_prepare_squeeze,g->module,"qft_prepare_quantum_squeeze"),"hipModuleGetFunction(quantum_prepare_squeeze)") &&
           ok(hipModuleGetFunction(&g->quantum_expand_squeeze,g->module,"qft_expand_quantum_squeeze"),"hipModuleGetFunction(quantum_expand_squeeze)") &&
           ok(hipModuleGetFunction(&g->rho_kernel,g->module,"qft_render_rho"),"hipModuleGetFunction(rho)") &&
           ok(hipModuleGetFunction(&g->rho_reference,g->module,"qft_render_rho_reference"),"hipModuleGetFunction(rho_reference)") &&
           ok(hipModuleGetFunction(&g->rho_check,g->module,"qft_check_rho"),"hipModuleGetFunction(rho_check)") &&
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

static void release_quantum_layout(RenderGpu *g) {
    if (g->quantum_indices) hipFree(g->quantum_indices);
    if (g->quantum_radii) hipFree(g->quantum_radii);
    if (g->quantum_readings) hipFree(g->quantum_readings);
    if (g->quantum_bend_cells) hipFree(g->quantum_bend_cells);
    if (g->quantum_prefixes) hipFree(g->quantum_prefixes);
    g->quantum_bend_cells=g->quantum_prefixes=NULL;
    g->quantum_bend_count=0;
    g->quantum_bend_ready=0;
    g->quantum_indices=g->quantum_radii=g->quantum_readings=NULL;
    g->quantum_count=0;
}

static int prepare_quantum_layout(RenderGpu *g,unsigned w,unsigned h) {
    if (g->quantum_count) return 1;
    unsigned qw=(w+1)/2,qh=(h+1)/2;
    unsigned quadrants=qw*qh,max_radius=(w-1)*(w-1)+(h-1)*(h-1);
    /* Both cell-centre parity classes are fixed by the viewport. All squared
       radii have the same least significant bit, so shifting it loses no key. */
    unsigned *lookup=calloc((size_t)(max_radius/2)+1,sizeof *lookup);
    unsigned *indices=malloc((size_t)quadrants*sizeof *indices);
    unsigned *radii=malloc((size_t)quadrants*sizeof *radii);
    unsigned count=0;
    int success=0;
    if (!lookup || !indices || !radii) goto done;
    for (unsigned y=0;y<qh;++y) for (unsigned x=0;x<qw;++x) {
        unsigned dx=w-1-2*x,dy=h-1-2*y,r2=dx*dx+dy*dy;
        unsigned *entry=&lookup[r2/2];
        if (!*entry) { radii[count]=r2; *entry=++count; }
        indices[y*qw+x]=*entry-1;
    }
    size_t index_bytes=(size_t)quadrants*sizeof *indices,radii_bytes=(size_t)count*sizeof *radii;
    if (!ok(hipMalloc(&g->quantum_indices,index_bytes),"hipMalloc(quantum_indices)") ||
        !ok(hipMalloc(&g->quantum_radii,radii_bytes),"hipMalloc(quantum_radii)") ||
        !ok(hipMalloc(&g->quantum_readings,(size_t)count*sizeof(QftQgReading)),"hipMalloc(quantum_readings)"))
        goto done;
    success=ok(hipMemcpyHtoDAsync(g->quantum_indices,indices,index_bytes,g->stream),"upload quantum indices") &&
            ok(hipMemcpyHtoDAsync(g->quantum_radii,radii,radii_bytes,g->stream),"upload quantum radii");
    success=ok(hipStreamSynchronize(g->stream),"synchronize quantum layout") && success;
    if (success) g->quantum_count=count;
done:
    if (!success) release_quantum_layout(g);
    free(radii);free(indices);free(lookup);
    return success;
}

static int prepare_quantum_bend(RenderGpu *g,unsigned w,unsigned h) {
    if (g->quantum_bend_ready) return 1;
    unsigned *cells=malloc((size_t)w*h*sizeof *cells);
    if (!cells) return 0;
    unsigned count=0,side=w<h?w:h;
    for (unsigned y=0;y<h;++y) {
        double vertical=(6.*(y+.5-.5*h))/side;
        for (unsigned x=0;x<w;++x) {
            Pair z={(6.*(x+.5-.5*w))/side,vertical};
            Pair mask=qg_bend_displacement(z,1.);
            if (mask.re!=0.) cells[count++]=y*w+x;
        }
    }
    int success=1;
    if (count) {
        size_t bytes=(size_t)count*sizeof *cells;
        success=ok(hipMalloc(&g->quantum_bend_cells,bytes),"hipMalloc(quantum_bend_cells)") &&
                ok(hipMemcpyHtoDAsync(g->quantum_bend_cells,cells,bytes,g->stream),"upload quantum bend cells");
        success=ok(hipStreamSynchronize(g->stream),"synchronize seed bend layout") && success;
    }
    free(cells);
    if (!success) {
        if (g->quantum_bend_cells) hipFree(g->quantum_bend_cells);
        g->quantum_bend_cells=NULL;
        return 0;
    }
    g->quantum_bend_count=count;
    g->quantum_bend_ready=1;
    return 1;
}

static void release_buffers(RenderGpu *g) {
    release_quantum_layout(g);
    if (g->ggh_axes) hipFree(g->ggh_axes);
    if (g->golay_axes) hipFree(g->golay_axes);
    if (g->layered_rows) hipFree(g->layered_rows);
    if (g->holonomy_axes) hipFree(g->holonomy_axes);
    if (g->refraction_axes) hipFree(g->refraction_axes);
    if (g->jacobi_axes) hipFree(g->jacobi_axes);
    if (g->herglotz_nodes) hipFree(g->herglotz_nodes);
    if (g->herglotz_spans) hipFree(g->herglotz_spans);
    g->herglotz_nodes=g->herglotz_spans=NULL;
    if (g->n_body_tiles) hipFree(g->n_body_tiles);
    if (g->n_body_device) hipFree(g->n_body_device);
    if (g->n_body_staging) hipHostFree(g->n_body_staging);
    g->n_body_tiles=g->n_body_device=g->n_body_staging=NULL;
    g->layered_rows=g->holonomy_axes=g->refraction_axes=g->jacobi_axes=NULL;
    if (g->staging) hipHostFree(g->staging);
    if (g->pixels) hipFree(g->pixels);
    if (g->zeta_film) hipFree(g->zeta_film);
    g->zeta_film=NULL;
    if(g->zg_film)hipFree(g->zg_film);
    g->zg_film=NULL;
    if(g->zg_fine)hipFree(g->zg_fine);
    g->zg_fine=NULL;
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
    int orbit=0;
    for (unsigned i=0;i<sizeof g->orbit_field_kernel/sizeof g->orbit_field_kernel[0];++i)
        orbit|=kernel==g->orbit_field_kernel[i];
    int advanced=0;
    for (unsigned i=0;i<sizeof g->advanced_map_kernel/sizeof g->advanced_map_kernel[0];++i)
        advanced|=kernel==g->advanced_map_kernel[i];
    int geometric=0;
    for (unsigned i=0;i<sizeof g->geometric_map_kernel/sizeof g->geometric_map_kernel[0];++i)
        geometric|=kernel==g->geometric_map_kernel[i];
    int structured=0;
    for (unsigned i=0;i<sizeof g->structure_map_kernel/sizeof g->structure_map_kernel[0];++i)
        structured|=kernel==g->structure_map_kernel[i];
    int dynamic=orbit || advanced || geometric || structured || kernel==g->n_body_kernel || kernel==g->runner_map_kernel || kernel==g->extended_map_kernel || kernel==g->dynamic_kernel[0] || kernel==g->dynamic_kernel[1] || kernel==g->dynamic_kernel[2] ||
                kernel==g->seeded_kernel[0] || kernel==g->seeded_kernel[1] || kernel==g->rho_kernel || kernel==g->five_body_kernel ||
                kernel==g->density_cloud_kernel || kernel==g->moving_field_kernel || kernel==g->layered_field_kernel ||
                kernel==g->quantum_kernel ||
                kernel==g->quantum_expand || kernel==g->quantum_expand_squeeze;
    unsigned block_x=kernel==g->quantum_bend?64:
                     uses_antipodal_pairs(g,kernel) || kernel==g->talbot_kernel || kernel==g->structure_kernel || dynamic?16:8;
    unsigned block_y=64/block_x;
    int precomputed=orbit || kernel==g->zg_shade || kernel==g->n_body_kernel || kernel==g->n_body_reference ||
                    kernel==g->zeta_kernel[0] || kernel==g->zeta_kernel[1] || kernel==g->zeta_kernel[2] ||
                    kernel==g->advanced_map_kernel[QFT_ADV_HOLONOMY] ||
                    kernel==g->geometric_map_kernel[QFT_GEOM_REFRACTION] || kernel==g->ggh_kernel || kernel==g->golay_kernel || kernel==g->layered_field_kernel ||
                    kernel==g->quantum_expand ||
                    kernel==g->quantum_expand_squeeze || kernel==g->quantum_bend;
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

static QftMovingField moving_field_frame(const QftVisualSettings *s,double c,double sn) {
    QftMovingField f={.c=c,.s=sn,.scale=.8+.24*s->linear_gain,.shape=.42+.42*s->quadratic_gain,
                      .kind=s->base_fractal-QFT_BASE_COHERENT_SOURCES};
    const double position[4][2]={{-.92,-.55},{.88,.18},{-.28,1.05},{.33,-1.13}};
    const double time=s->simulation_time;
    for (unsigned i=0;i<4;++i) {
        double angle=(.51+.16*i)*time+1.6*i;
        double bearing=(.67+.12*i)*time+1.1*i;
        f.source[i]=(QftFieldSource){
            position[i][0]+.43*cos(angle),position[i][1]+.37*sin(.81*angle),
            cos(bearing),sin(bearing),.78*sin((.72+.19*i)*time+.9*i)
        };
    }
    return f;
}

static QftLayeredField layered_field_frame(QftVisualSettings settings,double c,double sn) {
#define QFT_DRIVER_ID(NAME,FIELD,DRIVER) QFT_BASE_COHERENT_SOURCES+(DRIVER),
    const unsigned driver_ids[]={QFT_FIELD_PAIRS(QFT_DRIVER_ID)};
#undef QFT_DRIVER_ID
    unsigned kind=settings.base_fractal-QFT_BASE_LAYERED_SOURCES;
    settings.base_fractal=QFT_BASE_COHERENT_SOURCES+kind;
    QftLayeredField layer={.field=moving_field_frame(&settings,c,sn)};
    const double t=settings.simulation_time;
    layer.strength=1.13*settings.quadratic_gain*(.85+.15*cos(.73*t+kind));
    layer.x_section=.44*sin(.83*t+.67*kind);
    layer.y_section=.41*cos(.71*t+.82*kind);
    settings.base_fractal=driver_ids[kind];
    settings.simulation_time=.89*t+1.6;
    if (settings.driver_lag!=0.) settings.simulation_time+=settings.driver_lag;
    settings.linear_gain=1.;
    settings.quadratic_gain=1.;
    layer.driver=moving_field_frame(&settings,1.,0.);
    return layer;
}

static QftOrbitField orbit_field_frame(QftVisualSettings settings,double c,double sn) {
    unsigned kind=settings.base_fractal-QFT_BASE_ORBIT_SOURCES;
    settings.base_fractal=QFT_BASE_LAYERED_SOURCES+kind;
    QftOrbitField map={.layer=layered_field_frame(settings,c,sn)};
    QftFieldSource center[]={map.layer.driver.source[0],map.layer.driver.source[1]};
    qft_orbit_separate(&center[0],&center[1],settings.kick_separation);
    for (unsigned i=0;i<2;++i) {
        QftFieldSource a=center[i];
        QftFieldReading signal=qft_moving_field(&map.layer.field,a.x,a.y);
        double sense=signal.probe/(1.+fabs(signal.probe));
        double strength=qft_orbit_kick_gain(settings.quadratic_gain,i,settings.kick_balance);
        map.kick[i]=(QftOrbitKick){
            .x=a.x,.y=a.y,
            .inv_width_x=.66+.13*a.c,.inv_width_y=.66+.13*a.s,
            .horizontal=strength*(.50+.70*signal.primary/(.5+signal.primary)),
            .vertical=strength*(.62+.49*sense)
        };
    }
    return map;
}

static int continuous_cloud_frame(RenderGpu *g,const QftVisualSettings *s,double c,double sn,QftFiveBodyFrame *frame) {
    enum { SLOTS=sizeof g->cloud_cursor/sizeof g->cloud_cursor[0] };
    unsigned slot=0;
    while (slot<SLOTS && (!g->cloud_cursor[slot].initialized || g->cloud_cursor[slot].seed!=s->seed)) ++slot;
    if (slot==SLOTS) {
        slot=g->cloud_next;
        g->cloud_next=(slot+1)%SLOTS;
    }
    QftFiveBodyPoint points[QFT_FIVE_BODY_COUNT];
    QftFiveBodyCursor *cursor=&g->cloud_cursor[slot];
    if (!qft_five_body_sample(cursor,s->seed,s->simulation_time,points)) return 0;
    double extent=0.;
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) extent=fmax(extent,hypot(points[i].x,points[i].y));
    double scale=fmax(1.,extent/2.5)*(.85+.15*s->linear_gain);
    frame->world_scale=scale;
    frame->contour_mix=(float)(.30+.24*s->quadratic_gain);
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        QftFiveBodyMarker *marker=&frame->marker[i];
        marker->mass=cursor->mass[i];
        QftFiveBodyPoint p=points[i];
        marker->position[QFT_FIVE_BODY_TRAIL_SEGMENTS]=(QftFiveBodyPoint){
            (c*p.x-sn*p.y)/scale,(-sn*p.x-c*p.y)/scale
        };
    }
    return 1;
}

static int five_body_frame(RenderGpu *g,const QftVisualSettings *s,unsigned side,double c,double sn,QftFiveBodyFrame *frame) {
    enum { SLOTS=sizeof g->five_body_orbits/sizeof g->five_body_orbits[0] };
    unsigned slot=0;
    while (slot<SLOTS && (!g->five_body_orbits[slot] || g->five_body_seeds[slot]!=s->seed)) ++slot;
    if (slot==SLOTS) {
        slot=g->five_body_next;
        if (!g->five_body_orbits[slot]) {
            g->five_body_orbits[slot]=malloc(sizeof *g->five_body_orbits[slot]);
            if (!g->five_body_orbits[slot]) return 0;
        }
        qft_five_body_simulate(s->seed,g->five_body_orbits[slot]);
        g->five_body_seeds[slot]=s->seed;
        g->five_body_next=(slot+1)%SLOTS;
    }
    const QftFiveBodyOrbit *orbit=g->five_body_orbits[slot];
    const double full_turn=0x1.921fb54442d18p+2;
    double angle=(s->time_re_offset==0. && s->time_im_offset==0.)?0.:atan2(s->time_im_offset,s->time_re_offset);
    if (angle<0.) angle+=full_turn;
    double time=QFT_FIVE_BODY_SECONDS*angle/full_turn;
    double trail_time=.28+.09*s->depth;
    unsigned first=s->base_fractal==QFT_BASE_DENSITY_CLOUD?QFT_FIVE_BODY_TRAIL_SEGMENTS:0;
    double extent=0.;
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        QftFiveBodyMarker *marker=&frame->marker[i];
        marker->mass=orbit->mass[i];
        marker->radius_pixels=(float)(4.8*sqrt(marker->mass));
        for (unsigned j=first;j<=QFT_FIVE_BODY_TRAIL_SEGMENTS;++j) {
            double elapsed=trail_time*(QFT_FIVE_BODY_TRAIL_SEGMENTS-j)/QFT_FIVE_BODY_TRAIL_SEGMENTS;
            QftFiveBodyPoint p=qft_five_body_position(orbit,i,time-elapsed);
            QftFiveBodyPoint screen={c*p.x-sn*p.y,-sn*p.x-c*p.y};
            marker->position[j]=screen;
            extent=fmax(extent,hypot(p.x,p.y));
        }
    }
    frame->world_scale=fmax(1.,extent/2.5)*(.85+.15*s->linear_gain);
    frame->pixel_pitch=6./side;
    frame->contour_mix=(float)(.30+.24*s->quadratic_gain);
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        QftFiveBodyMarker *marker=&frame->marker[i];
        marker->lo=(QftFiveBodyPoint){INFINITY,INFINITY};
        marker->hi=(QftFiveBodyPoint){-INFINITY,-INFINITY};
        for (unsigned j=first;j<=QFT_FIVE_BODY_TRAIL_SEGMENTS;++j) {
            QftFiveBodyPoint *p=&marker->position[j];
            p->x/=frame->world_scale;
            p->y/=frame->world_scale;
            marker->lo.x=fmin(marker->lo.x,p->x);
            marker->lo.y=fmin(marker->lo.y,p->y);
            marker->hi.x=fmax(marker->hi.x,p->x);
            marker->hi.y=fmax(marker->hi.y,p->y);
        }
    }
    return 1;
}

static int n_body_frame(RenderGpu *g,const QftVisualSettings *s,unsigned side,double c,double sn,QftNBodyFrame *frame) {
    enum { SLOTS=sizeof g->n_body_orbits/sizeof g->n_body_orbits[0] };
    unsigned slot=0;
    while (slot<SLOTS && (!g->n_body_orbits[slot] || g->n_body_orbits[slot]->seed!=s->seed ||
                          g->n_body_orbits[slot]->count!=s->body_count)) ++slot;
    if (slot==SLOTS) {
        slot=g->n_body_next;
        if (!g->n_body_orbits[slot]) {
            g->n_body_orbits[slot]=calloc(1,sizeof *g->n_body_orbits[slot]);
            if (!g->n_body_orbits[slot]) return 0;
        }
        g->n_body_next=(slot+1)%SLOTS;
    }
    QftNBodyOrbit *orbit=g->n_body_orbits[slot];
    double extent2=0.,time=s->simulation_time;
    double trail_time=s->view==QFT_N_BODY_ORBITS && s->depth?.28+.09*s->depth:0.;
    unsigned first=trail_time>0.?0:QFT_FIVE_BODY_TRAIL_SEGMENTS;
    if (!qft_n_body_seek(orbit,s->seed,s->body_count,time,trail_time)) return 0;
    frame->count=s->body_count;
    frame->draw_trails=first==0;
    frame->pixel_pitch=6./side;
    frame->trail_gain=(float)(.45+.27*s->quadratic_gain);
    for (unsigned i=0;i<frame->count;++i) {
        QftFiveBodyMarker *marker=&frame->marker[i];
        marker->radius_pixels=(float)(4.8*sqrt(orbit->mass[i]*(frame->count/(double)QFT_FIVE_BODY_COUNT)));
        if (s->view==QFT_N_BODY_SPEED) {
            QftFiveBodyPoint v=qft_n_body_velocity(orbit,i,time);
            frame->speed[i]=(float)sqrt(v.x*v.x+v.y*v.y);
        }
        for (unsigned j=first;j<=QFT_FIVE_BODY_TRAIL_SEGMENTS;++j) {
            double elapsed=trail_time*(QFT_FIVE_BODY_TRAIL_SEGMENTS-j)/QFT_FIVE_BODY_TRAIL_SEGMENTS;
            QftFiveBodyPoint p=qft_n_body_position(orbit,i,time-elapsed);
            marker->position[j]=(QftFiveBodyPoint){c*p.x-sn*p.y,-sn*p.x-c*p.y};
            extent2=fmax(extent2,p.x*p.x+p.y*p.y);
        }
    }
    double scale=fmax(1.,sqrt(extent2)/2.5)*(.85+.15*s->linear_gain);
    if (s->view>=QFT_N_BODY_POTENTIAL) {
        frame->potential_scale=1./scale;
        frame->potential_softening=QFT_FIVE_BODY_SOFTENING*frame->potential_scale;
        frame->potential_softening2=frame->potential_softening*frame->potential_softening;
        frame->total_mass=0.;
        frame->herglotz_level=QFT_HERGLOTZ_LEVEL+.85*(s->quadratic_gain-1.);
    }
    for (unsigned i=0;i<frame->count;++i) {
        QftFiveBodyMarker *marker=&frame->marker[i];
        marker->lo=(QftFiveBodyPoint){INFINITY,INFINITY};
        marker->hi=(QftFiveBodyPoint){-INFINITY,-INFINITY};
        for (unsigned j=first;j<=QFT_FIVE_BODY_TRAIL_SEGMENTS;++j) {
            QftFiveBodyPoint *p=&marker->position[j];
            p->x/=scale;
            p->y/=scale;
            marker->lo.x=fmin(marker->lo.x,p->x);
            marker->lo.y=fmin(marker->lo.y,p->y);
            marker->hi.x=fmax(marker->hi.x,p->x);
            marker->hi.y=fmax(marker->hi.y,p->y);
        }
        if (first) for (unsigned j=0;j<first;++j) marker->position[j]=marker->position[first];
        if (s->view>=QFT_N_BODY_POTENTIAL) {
            frame->potential_sources[i]=(QftNBodySource){marker->position[QFT_FIVE_BODY_TRAIL_SEGMENTS],orbit->mass[i]};
            frame->total_mass+=orbit->mass[i];
        }
        if (frame->draw_trails && frame->count>64) for (unsigned j=0;j<QFT_FIVE_BODY_TRAIL_SEGMENTS;++j) {
            double dx=marker->position[j+1].x-marker->position[j].x;
            double dy=marker->position[j+1].y-marker->position[j].y;
            double length2=dx*dx+dy*dy;
            frame->trail_inverse_length2[i][j]=length2>0.?1./length2:0.;
        }
    }
    return 1;
}

static int prepare_n_body(RenderGpu *g,const QftVisualSettings *s,unsigned w,unsigned h,double c,double sn,int reference) {
    unsigned tiles=((w+QFT_N_BODY_TILE-1)/QFT_N_BODY_TILE)*((h+QFT_N_BODY_TILE-1)/QFT_N_BODY_TILE);
    if (!g->n_body_device && !ok(hipMalloc(&g->n_body_device,sizeof(QftNBodyFrame)),"allocate body markers")) return 0;
    if (!g->n_body_staging) {
        if (!ok(hipHostMalloc(&g->n_body_staging,sizeof(QftNBodyFrame),0),"allocate staging for body markers")) return 0;
        memset(g->n_body_staging,0,sizeof(QftNBodyFrame));
    }
    if (!reference && !g->n_body_tiles &&
        !ok(hipMalloc(&g->n_body_tiles,(size_t)tiles*sizeof(QftNBodyTile)),"allocate body tiles")) return 0;
    if (s->view==QFT_N_BODY_HERGLOTZ && !g->herglotz_nodes &&
        !ok(hipMalloc(&g->herglotz_nodes,(size_t)QFT_HERGLOTZ_SIDE*QFT_HERGLOTZ_SIDE*sizeof(QftHerglotzNode)),
            "allocate Herglotz surface nodes")) return 0;
    if (s->view==QFT_N_BODY_HERGLOTZ && !reference && !g->herglotz_spans &&
        !ok(hipMalloc(&g->herglotz_spans,(size_t)w*QFT_HERGLOTZ_STRIPS*sizeof(QftHerglotzSpan)),
            "allocate Herglotz projection spans")) return 0;
    if (!n_body_frame(g,s,w<h?w:h,c,sn,g->n_body_staging)) return 0;
    if (!ok(hipEventRecord(g->start,g->stream),"start body rendering") ||
        !ok(hipMemcpyHtoDAsync(g->n_body_device,g->n_body_staging,sizeof(QftNBodyFrame),g->stream),"upload body markers")) return 0;
    if (s->view==QFT_N_BODY_HERGLOTZ) {
        unsigned nodes=QFT_HERGLOTZ_SIDE*QFT_HERGLOTZ_SIDE;
        void *args[]={&g->n_body_device,&g->herglotz_nodes};
        if (!ok(hipExtModuleLaunchKernel(g->herglotz_prepare,(nodes+63)/64*64,1,1,64,1,1,0,
                                         g->stream,args,NULL,NULL,NULL,0),"sample Herglotz surface") ||
            !ok(hipExtModuleLaunchKernel(g->herglotz_markers,(s->body_count+63)/64*64,1,1,64,1,1,0,
                                         g->stream,args,NULL,NULL,NULL,0),"project Herglotz markers")) {
            hipStreamSynchronize(g->stream);
            return 0;
        }
    }
    if (!reference) {
        if (s->view==QFT_N_BODY_HERGLOTZ) {
            unsigned count=w*QFT_HERGLOTZ_STRIPS;
            void *args[]={&w,&h,&g->herglotz_nodes,&g->herglotz_spans};
            if (!ok(hipExtModuleLaunchKernel(g->herglotz_prepare_spans,(count+63)/64*64,1,1,64,1,1,0,
                                             g->stream,args,NULL,NULL,NULL,0),"prepare Herglotz projection spans")) {
                hipStreamSynchronize(g->stream);
                return 0;
            }
        }
        void *args[]={&w,&h,&g->n_body_device,&g->n_body_tiles};
        if (!ok(hipExtModuleLaunchKernel(g->n_body_prepass,(tiles+63)/64*64,1,1,64,1,1,0,
                                         g->stream,args,NULL,NULL,NULL,0),"prepare body tiles")) {
            hipStreamSynchronize(g->stream);
            return 0;
        }
    }
    return 1;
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
    case QFT_BASE_ZG_TREE: case QFT_BASE_ZG_WREATH: case QFT_BASE_ZG_GRADED:
    case QFT_BASE_ZG_MOBIUS: case QFT_BASE_ZG_HANKEL:
    case QFT_BASE_ZG_SPIRAL: case QFT_BASE_ZG_CONCENTRIC: case QFT_BASE_ZG_PRIME:
    case QFT_BASE_ZG_COMMUTATOR: case QFT_BASE_ZG_BERNOULLI:
    case QFT_BASE_ZG_CRYSTAL: case QFT_BASE_ZG_EULER: case QFT_BASE_ZG_RESONANCE:
        if(reference || s.legacy_zg>2 || s.depth<1 || s.depth>(s.legacy_zg?9u:ZG_DEPTH) || fabs(s.time_re_offset)>1. || fabs(s.time_im_offset)>1.) return 0;
        kernel=g->zg_shade;
        break;
    case QFT_BASE_ZETA_TREE:
    case QFT_BASE_ZETA_PACKET:
    case QFT_BASE_ZETA_TORUS:
    case QFT_BASE_ZETA_NEWTON:
    case QFT_BASE_ZETA_MEMORY:
        if(reference || s.depth>16 || fabs(s.time_re_offset)>1. || fabs(s.time_im_offset)>1.) return 0;
        kernel=g->zeta_kernel[s.base_fractal-QFT_BASE_ZETA_TREE];
        break;
    case QFT_BASE_ARCH_ECHO:
    case QFT_BASE_ARCH_GOLPHI:
    case QFT_BASE_ARCH_GP:
    case QFT_BASE_ARCH_POTTS:
    case QFT_BASE_ARCH_CAYLEY:
        if (reference || fabs(s.time_re_offset)>1. || fabs(s.time_im_offset)>1.) return 0;
        kernel=g->archive_kernel[s.base_fractal-QFT_BASE_ARCH_ECHO];
        break;
    case QFT_BASE_QG_JACOBIAN:
    case QFT_BASE_QG_FUBINI_STUDY:
    case QFT_BASE_QG_BARGMANN:
    case QFT_BASE_QG_CLOCK:
    case QFT_BASE_QG_ECHO:
    case QFT_BASE_QG_PULSE_LENS:
    case QFT_BASE_QG_PULSE_OCTUPOLE:
    case QFT_BASE_QG_PULSE_CROSSED:
    case QFT_BASE_QG_PULSE_ELLIPTIC:
    case QFT_BASE_QG_PULSE_VORTEX:
        if (fabs(s.time_re_offset)>1. || fabs(s.time_im_offset)>1. ||
            !(fabs(s.phase_twist)<=QFT_QG_PHASE_TWIST_LIMIT && fabs(s.seed_bend)<=QFT_QG_SEED_BEND_LIMIT &&
              fabs(s.squeeze)<=QFT_QG_SQUEEZE_LIMIT && fabs(s.pulse_strength)<=QFT_QG_PULSE_LIMIT)) return 0;
        if (reference) kernel=g->quantum_reference;
        else if (w<=4096 && h<=4096) kernel=s.squeeze!=0. || s.pulse_strength!=0.?g->quantum_expand_squeeze:g->quantum_expand;
        else kernel=s.seed_bend!=0. || s.squeeze!=0. || s.pulse_strength!=0.?g->quantum_reference:g->quantum_kernel;
        break;
    case QFT_BASE_MAP_HENON:
    case QFT_BASE_MAP_MCMILLAN:
    case QFT_BASE_MAP_ELLIPSE:
    case QFT_BASE_MAP_CYCLIC:
    case QFT_BASE_MAP_MIRROR:
    case QFT_BASE_MAP_LOZI:
    case QFT_BASE_MAP_TINKERBELL:
    case QFT_BASE_MAP_SPIRAL:
    case QFT_BASE_MAP_CAT:
    case QFT_BASE_MAP_RELAY:
    case QFT_BASE_MAP_COMPLEX_HENON:
    case QFT_BASE_MAP_TRACE:
    case QFT_BASE_MAP_LENS:
    case QFT_BASE_MAP_HOLONOMY:
    case QFT_BASE_MAP_RESONANCE:
    case QFT_BASE_MAP_LYNESS:
    case QFT_BASE_MAP_HARPER:
    case QFT_BASE_MAP_REFRACTION:
    case QFT_BASE_MAP_MOBIUS:
    case QFT_BASE_MAP_GRASSMANN:
    case QFT_BASE_MAP_ELLIPTIC_CHORDS:
    case QFT_BASE_MAP_JACOBI:
    case QFT_BASE_MAP_UMBILIC:
    case QFT_BASE_MAP_HYPERBOLIC:
    case QFT_BASE_MAP_LEE_YANG:
    case QFT_BASE_ORBIT_SOURCES:
    case QFT_BASE_ORBIT_CUSP:
    case QFT_BASE_ORBIT_DIPOLES:
    case QFT_BASE_ORBIT_FRONTS:
    case QFT_BASE_ORBIT_GRID:
        if (!isfinite(s.simulation_time) || s.simulation_time<0. || s.depth>QFT_ORBIT_FIELD_MAX_ITERATIONS ||
            !(fabs(s.driver_lag)<=QFT_ORBIT_DRIVER_LAG_LIMIT &&
              fabs(s.kick_separation)<=QFT_ORBIT_KICK_SEPARATION_LIMIT &&
              fabs(s.kick_balance)<=QFT_ORBIT_KICK_BALANCE_LIMIT)) return 0;
        if (qft_base_is_structure_map(s.base_fractal))
            kernel=reference?g->structure_map_reference:g->structure_map_kernel[s.base_fractal-QFT_BASE_MAP_ELLIPTIC_CHORDS];
        else if (qft_base_is_geometric_map(s.base_fractal))
            kernel=reference?g->geometric_map_reference:g->geometric_map_kernel[s.base_fractal-QFT_BASE_MAP_LYNESS];
        else if (qft_base_is_advanced_map(s.base_fractal))
            kernel=reference?g->advanced_map_reference:g->advanced_map_kernel[s.base_fractal-QFT_BASE_MAP_COMPLEX_HENON];
        else if (s.base_fractal>=QFT_BASE_MAP_LOZI) kernel=reference?g->extended_map_reference:g->extended_map_kernel;
        else if (qft_base_is_runner_map(s.base_fractal)) kernel=reference?g->runner_map_reference:g->runner_map_kernel;
        else kernel=reference?g->orbit_field_reference:g->orbit_field_kernel[s.base_fractal-QFT_BASE_ORBIT_SOURCES];
        break;
    case QFT_BASE_LAYERED_SOURCES:
    case QFT_BASE_LAYERED_CUSP:
    case QFT_BASE_LAYERED_DIPOLES:
    case QFT_BASE_LAYERED_FRONTS:
    case QFT_BASE_LAYERED_GRID:
        if (!isfinite(s.simulation_time) || s.simulation_time<0.) return 0;
        kernel=reference?g->layered_field_reference:g->layered_field_kernel;
        break;
    case QFT_BASE_COHERENT_SOURCES:
    case QFT_BASE_CUSP_PROJECTION:
    case QFT_BASE_DIPOLE_NULLS:
    case QFT_BASE_COMPETING_FRONTS:
    case QFT_BASE_RECIPROCAL_GRID:
        if (!isfinite(s.simulation_time) || s.simulation_time<0.) return 0;
        kernel=reference?g->moving_field_reference:g->moving_field_kernel;
        break;
    case QFT_BASE_N_BODY:
        if (!s.body_count || s.body_count>QFT_N_BODY_MAX_COUNT || !isfinite(s.simulation_time) || s.simulation_time<0.) return 0;
        if (s.view==QFT_N_BODY_HERGLOTZ && w>(UINT_MAX-63)/QFT_HERGLOTZ_STRIPS) return 0;
        kernel=reference?g->n_body_reference:g->n_body_kernel;
        break;
    case QFT_BASE_FIVE_BODY:
        kernel=reference?g->five_body_reference:g->five_body_kernel;
        break;
    case QFT_BASE_DENSITY_CLOUD:
    case QFT_BASE_DENSITY_CLOUD_LIVE:
        kernel=reference?g->density_cloud_reference:g->density_cloud_kernel;
        break;
    case QFT_BASE_RHO_DYADIC:
        if (!s.depth || fabs(s.time_re_offset)>1. || fabs(s.time_im_offset)>1.) return 0;
        kernel=reference?g->rho_reference:g->rho_kernel;
        break;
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
    if (s.depth>QFT_CRITICAL_MAX_DEPTH || s.view>=qft_base_view_count(s.base_fractal) || !isfinite(s.phase) || !isfinite(s.hue) ||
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
    QftRhoPortrait rho;
    QftFiveBodyFrame five_body={0};
    QftMovingField moving_field;
    QftLayeredField layered_field;
    QftOrbitField orbit_field;
    QftRunnerMap runner_map;
    QftAdvancedMap advanced_map;
    QftGeometricMap geometric_map;
    QftStructureField structure_map;
    QftLayeredField *row_map=NULL;
    QftQgRenderMap quantum;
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
    void *quantum_args[]={&w,&h,&s.depth,&cos_phase,&sin_phase,&quantum,&dual_gain,&hue_cos,&hue_sin,
                         &exposure,&s.view,&g->pixels,&g->quantum_indices,&g->quantum_readings};
    void *bend_args[]={&w,&h,&s.depth,&s.view,&quantum,&dual_gain,&hue_cos,&hue_sin,&exposure,
                      &g->pixels,&g->quantum_bend_count,&g->quantum_bend_cells};
    void *n_body_args[]={&w,&h,&g->n_body_device,&g->n_body_tiles,&dual_gain,&hue_cos,&hue_sin,&exposure,&s.view,&g->pixels,&g->herglotz_nodes,&g->herglotz_spans};
    void **arguments=params;
    ArchiveMap archive;
    ZetaMap zeta={0};
    int is_zeta=s.base_fractal>=QFT_BASE_ZETA_TREE && s.base_fractal<=QFT_BASE_ZETA_MEMORY;
    void *zeta_params[]={&w,&h,&zeta,&dual_gain,&hue_cos,&hue_sin,&exposure,&s.view,&g->zeta_film,&g->pixels};
    ZgCamera camera={0};
    int generator=kernel==g->zg_shade;
    void *zg_params[]={&w,&h,&camera.kind,&s.view,&dual_gain,&hue_cos,&hue_sin,&exposure,
                       &g->zg_film,&g->pixels};
    if (generator) {
        if(!g->zg_data) {
            ZgTable *tab=calloc(1,sizeof *tab);
            if(!tab || !zg_prepare(tab)) { free(tab); return 0; }
            void *device=NULL;
            if(!ok(hipMalloc(&device,sizeof *tab),"allocate generator cache") ||
               !ok(hipMemcpyHtoDAsync(device,tab,sizeof *tab,g->stream),"upload generator cache") ||
               !ok(hipStreamSynchronize(g->stream),"generator cache ready")) {
                if(device) hipFree(device);
                free(tab); return 0;
            }
            g->zg_table=tab; g->zg_data=device;
        }
        unsigned kind=s.base_fractal-QFT_BASE_ZG_TREE;
        ZgParameters center=s.legacy_zg==1?zg_defaults(s.base_fractal):
            (ZgParameters){s.phase,s.linear_gain,s.quadratic_gain,s.dual_gain};
        if(!zg_valid(s.base_fractal,center))return 0;
        ZgParameters params=s.legacy_zg?center:zg_evolve(s.base_fractal,center,s.time_re_offset,s.time_im_offset);
        if(!g->zg_edited) {
            g->zg_edited=malloc(sizeof *g->zg_edited);
            if(!g->zg_edited) return 0;
            memcpy(g->zg_edited,g->zg_table,sizeof *g->zg_edited);
        }
        /* Freeze the camera on the slider-defined center. In particular
           the detail view must not follow a moving prefix through time. */
        if(!s.legacy_zg && (g->zg_camera_anchor.depth!=s.depth || g->zg_camera_anchor.kind!=kind ||
           g->zg_camera_anchor.view!=s.view || !zg_same(center,g->zg_camera_center))) {
            if(!zg_tune_header(g->zg_edited,g->zg_table,kind,s.depth,center))return 0;
            g->zg_camera_anchor=zg_camera(g->zg_edited,kind,s.depth,s.view,0.,1.,1.,0.,0.);
            g->zg_camera_center=center;
            g->zg_active_id=0;
        }
        /* The stream orders this small update before drawing. The frame readback
           completes before this renderer can accept another parameter edit. */
        if(g->zg_active_id!=s.base_fractal || g->zg_active_depth!=s.depth ||
           !zg_same(params,g->zg_parameters)) {
            if(!zg_tune_header(g->zg_edited,g->zg_table,kind,s.depth,params)) return 0;
            if(!ok(hipMemcpyHtoDAsync(g->zg_data,g->zg_edited,offsetof(ZgTable,graded)+(kind==ZG_GRADED?(2u<<s.depth)*sizeof(ArchiveZ):0),g->stream),
                   "upload generator parameters")) return 0;
            g->zg_active_id=s.base_fractal;
            g->zg_active_depth=s.depth;
            g->zg_parameters=params;
        }
        if(s.legacy_zg!=1) dual_gain=1.f;
        camera=s.legacy_zg?zg_camera(g->zg_edited,kind,s.depth,s.view,
                         s.legacy_zg==1?s.phase:0.,s.legacy_zg==1?s.linear_gain:1.,s.legacy_zg==1?s.quadratic_gain:1.,
                         s.time_re_offset,s.time_im_offset):g->zg_camera_anchor;
        if(!g->zg_cache && !ok(hipMalloc(&g->zg_cache,(size_t)ZG_SAMPLES*ZG_REFINEMENT/6*sizeof(ArchiveZ)),"generator basis")) return 0;
        if(!g->zg_film && !ok(hipMalloc(&g->zg_film,(size_t)w*h*2*sizeof(uint32_t)),"generator film")) return 0;
        if(camera.kind==ZG_WREATH && s.depth>ZG_GRID_DEPTH && !g->zg_fine &&
           !ok(hipMalloc(&g->zg_fine,(size_t)w*h*2*sizeof(uint64_t)),"deep wreath film"))return 0;
        arguments=zg_params;
    } else if (is_zeta) {
        zeta=zp_map(s.base_fractal-QFT_BASE_ZETA_TREE,s.depth,s.phase,s.linear_gain,s.quadratic_gain,
                    s.time_re_offset,s.time_im_offset);
        if(zeta.kind<ZP_NEWTON && !g->zeta_film &&
           !ok(hipMalloc(&g->zeta_film,(size_t)w*h*2*sizeof(uint32_t)),"zeta film")) return 0;
        arguments=zeta_params;
    } else if (s.base_fractal>=QFT_BASE_ARCH_ECHO && s.base_fractal<=QFT_BASE_ARCH_CAYLEY) {
        archive=aq_map(s.base_fractal-QFT_BASE_ARCH_ECHO,s.linear_gain,s.quadratic_gain,
                       s.time_re_offset,s.time_im_offset);
        map_params[5]=&archive;
        arguments=map_params;
    } else if (s.base_fractal==QFT_BASE_HALLEY) {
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

    } else if (qft_base_is_quantum_geometry(s.base_fractal)) {
        quantum.kick=qft_qg_map(qft_base_quantum_diagnostic(s.base_fractal),s.linear_gain,s.quadratic_gain,
                                s.phase+.35+.70*s.time_re_offset,.19+.11*s.time_im_offset,s.phase_twist);
        quantum.seed_bend=s.seed_bend;
        quantum.squeeze=qft_qg_make_squeeze(s.squeeze);
        quantum.pulse_kind=qft_base_quantum_diagnostic(s.base_fractal);
        quantum.pulse_strength=qft_base_is_quantum_pulse(s.base_fractal)?s.pulse_strength:0.;
        if (kernel==g->quantum_expand || kernel==g->quantum_expand_squeeze) {
            if (!prepare_quantum_layout(g,w,h)) return 0;
            if (s.seed_bend!=0. && !prepare_quantum_bend(g,w,h)) return 0;
            if (kernel==g->quantum_expand_squeeze) {
                if (!g->quantum_prefixes &&
                    !ok(hipMalloc(&g->quantum_prefixes,(size_t)g->quantum_count*sizeof(QftQgSqueezePrefix)),
                        "hipMalloc(quantum_prefixes)")) return 0;
                quantum_args[13]=&g->quantum_prefixes;
            }
            arguments=quantum_args;
        } else {
            map_params[5]=&quantum;
            arguments=map_params;
        }
    } else if (s.base_fractal==QFT_BASE_RHO_DYADIC) {
        rho=(QftRhoPortrait){
            16.+8.*(s.linear_gain-1.)+s.phase+12.*s.time_re_offset,
            16.+8.*s.quadratic_gain+6.*s.time_im_offset
        };
        map_params[5]=&rho;
        arguments=map_params;
    } else if (qft_base_is_structure_map(s.base_fractal)) {
        structure_map=qft_structure_map(s.base_fractal-QFT_BASE_MAP_ELLIPTIC_CHORDS,s.simulation_time,s.quadratic_gain,
                                       s.driver_lag,s.kick_separation,s.kick_balance,s.depth);
        map_params[5]=&structure_map;
        if (kernel==g->structure_map_kernel[QFT_STRUCT_JACOBI]) {
            if (!g->jacobi_axes) {
                unsigned count=w+h;
                if (!ok(hipMalloc(&g->jacobi_axes,(size_t)count*sizeof(double)),"hipMalloc(jacobi_axes)")) return 0;
                void *axis_args[]={&w,&h,&g->jacobi_axes};
                if (!ok(hipExtModuleLaunchKernel(g->jacobi_prepass,(count+63)/64*64,1,1,64,1,1,0,
                                                 g->stream,axis_args,NULL,NULL,NULL,0),"hipExtModuleLaunchKernel(jacobi_prepass)")) {
                    hipFree(g->jacobi_axes);
                    g->jacobi_axes=NULL;
                    return 0;
                }
            }
            map_params[12]=&g->jacobi_axes;
        }
        arguments=map_params;
    } else if (qft_base_is_geometric_map(s.base_fractal)) {
        geometric_map=qft_geometric_map(s.base_fractal-QFT_BASE_MAP_LYNESS,s.simulation_time,s.quadratic_gain,
                                       s.driver_lag,s.kick_separation,s.kick_balance,s.depth);
        map_params[5]=&geometric_map;
        if (kernel==g->geometric_map_kernel[QFT_GEOM_REFRACTION]) {
            if (!g->refraction_axes &&
                !ok(hipMalloc(&g->refraction_axes,((size_t)w+h)*sizeof(QftMapPoint)),"hipMalloc(refraction_axes)")) return 0;
            map_params[12]=&g->refraction_axes;
        }
        arguments=map_params;
    } else if (qft_base_is_advanced_map(s.base_fractal)) {
        advanced_map=qft_advanced_map(s.base_fractal-QFT_BASE_MAP_COMPLEX_HENON,s.simulation_time,s.quadratic_gain,
                                       s.driver_lag,s.kick_separation,s.kick_balance);
        map_params[5]=&advanced_map;
        if (kernel==g->advanced_map_kernel[QFT_ADV_HOLONOMY]) {
            if (!g->holonomy_axes &&
                !ok(hipMalloc(&g->holonomy_axes,((size_t)w+h)*sizeof(QftLoopAxis)),"hipMalloc(holonomy_axes)")) return 0;
            map_params[12]=&g->holonomy_axes;
        }
        arguments=map_params;
    } else if (qft_base_is_runner_map(s.base_fractal)) {
        runner_map=qft_runner_map(s.base_fractal-QFT_BASE_MAP_HENON,s.simulation_time,s.quadratic_gain,
                                  s.driver_lag,s.kick_separation,s.kick_balance);
        map_params[5]=&runner_map;
        arguments=map_params;
    } else if (qft_base_is_orbit_field(s.base_fractal)) {
        orbit_field=orbit_field_frame(s,cos_phase,sin_phase);
        row_map=&orbit_field.layer;
        map_params[5]=&orbit_field;
        map_params[12]=&g->layered_rows;
        arguments=map_params;
    } else if (qft_base_is_layered_field(s.base_fractal)) {
        layered_field=layered_field_frame(s,cos_phase,sin_phase);
        row_map=&layered_field;
        map_params[5]=&layered_field;
        map_params[12]=&g->layered_rows;
        arguments=map_params;
    } else if (qft_base_is_moving_field(s.base_fractal)) {
        moving_field=moving_field_frame(&s,cos_phase,sin_phase);
        map_params[5]=&moving_field;
        arguments=map_params;
    } else if (s.base_fractal==QFT_BASE_N_BODY) {
        if (!prepare_n_body(g,&s,w,h,cos_phase,sin_phase,reference)) return 0;
        arguments=n_body_args;
    } else if (s.base_fractal==QFT_BASE_DENSITY_CLOUD_LIVE) {
        if (!continuous_cloud_frame(g,&s,cos_phase,sin_phase,&five_body)) return 0;
        map_params[5]=&five_body;
        arguments=map_params;
    } else if (qft_base_is_five_body(s.base_fractal)) {
        if (!five_body_frame(g,&s,w<h?w:h,cos_phase,sin_phase,&five_body)) return 0;
        map_params[5]=&five_body;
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
    if (row_map && !reference && !g->layered_rows &&
        !ok(hipMalloc(&g->layered_rows,(size_t)h*sizeof(double)),"hipMalloc(layered_rows)")) return 0;
    if (timing) {
        if (!g->copy_events_tried) {
            create_event_pair(&g->copy_start,&g->copy_finish);
            g->copy_events_tried=1;
        }
        QueryPerformanceCounter(&before);
        timing->prepare_ms=(before.QuadPart-start_prepare.QuadPart)*g->ms_per_tick;
    }
    unsigned cols=kernel==g->talbot_kernel || kernel==g->quantum_kernel?(w+1)/2:w;
    unsigned rows=uses_antipodal_pairs(g,kernel) || kernel==g->talbot_kernel || kernel==g->quantum_kernel ||
                  kernel==g->quantum_expand_squeeze?(h+1)/2:h;
    if (kernel==g->rho_kernel) rows=QFT_RHO_BANDS;
    if (kernel==g->archive_kernel[ARCH_GOLPHI] && s.depth) rows=(h+1)/2;
    if (generator) {
        unsigned area=w*h;
        unsigned lanes=s.depth>9 || camera.kind==ZG_BERNOULLI?1u:camera.kind==ZG_WREATH?2u:
                       camera.kind==ZG_COMMUTATOR?64u:camera.count<512?64u:8u;
        unsigned works=camera.count*lanes;
        if(s.depth>9 && camera.kind!=ZG_MOBIUS && camera.kind!=ZG_COMMUTATOR &&
           camera.kind!=ZG_BERNOULLI && camera.kind!=ZG_WREATH) {
            unsigned roots=camera.kind==ZG_CONCENTRIC?6u*ZG_LAYERS:6u;
            lanes=0;
            works=camera.count+roots*254u*15u;
        }
        int fine=camera.kind==ZG_WREATH && s.depth>ZG_GRID_DEPTH;
        unsigned clear_count=fine?2u*area:area;
        void *target=fine?g->zg_fine:g->zg_film;
        void *zero_args[]={&clear_count,&target};
        void *edge_args[]={&w,&h,&g->zg_data,&camera,&lanes,&g->zg_film};
        if(!ok(hipExtModuleLaunchKernel(g->zg_clear,(clear_count+63)/64*64,1,1,64,1,1,0,
              g->stream,zero_args,NULL,g->start,NULL,0),"generator clear"))return 0;
        if(s.depth>9 && (camera.kind==ZG_WREATH || camera.kind==ZG_CONCENTRIC || camera.kind==ZG_MOBIUS)) {
            unsigned n=camera.kind==ZG_WREATH?camera.count/6u:(2u<<s.depth)*(camera.kind==ZG_MOBIUS?1u:6u);
            void *prep[]={&g->zg_data,&camera,&n,&g->zg_cache};
            void *draw[]={&w,&h,&g->zg_data,&camera,&g->zg_cache,&target};
            if(!ok(hipExtModuleLaunchKernel(g->zg_basis,(n+63)/64*64,1,1,64,1,1,0,
               g->stream,prep,NULL,NULL,NULL,0),"generator basis") ||
               !ok(hipExtModuleLaunchKernel(g->zg_reuse,(works+63)/64*64,1,1,64,1,1,0,
               g->stream,draw,NULL,NULL,NULL,0),"generator copies")) {
                hipStreamSynchronize(g->stream);return 0;
            }
            if(fine){
                void *resolve[]={&area,&g->zg_fine,&g->zg_film};
                if(!ok(hipExtModuleLaunchKernel(g->zg_resolve_wreath,(area+63)/64*64,1,1,64,1,1,0,
                    g->stream,resolve,NULL,NULL,NULL,0),"resolve deep wreath")){
                    hipStreamSynchronize(g->stream);return 0;
                }
            }
        } else if(!ok(hipExtModuleLaunchKernel(g->zg_edges,(works+63)/64*64,1,1,64,1,1,0,
              g->stream,edge_args,NULL,NULL,NULL,0),"generator edges")) {
            hipStreamSynchronize(g->stream);return 0;
        }
    }
    if (is_zeta && zeta.kind<ZP_NEWTON) {
        unsigned area=w*h,lanes=zeta.kind==ZP_PACKET?64u:(s.depth<=11?8u:1u);
        unsigned works=zeta.count*lanes;
        void *zero_args[]={&area,&g->zeta_film};
        void *stroke_args[]={&w,&h,&zeta,&s.view,&lanes,&g->zeta_film};
        if(!ok(hipExtModuleLaunchKernel(g->zeta_clear,(area+63)/64*64,1,1,64,1,1,0,
                                        g->stream,zero_args,NULL,g->start,NULL,0),"zeta clear"))return 0;
        if(works && !ok(hipExtModuleLaunchKernel(g->zeta_strokes,(works+63)/64*64,1,1,64,1,1,0,
                                        g->stream,stroke_args,NULL,NULL,NULL,0),"zeta strokes")){
            hipStreamSynchronize(g->stream);return 0;
        }
    }
    if (kernel==g->quantum_expand || kernel==g->quantum_expand_squeeze) {
        unsigned side=w<h?w:h;
        void *prepare=kernel==g->quantum_expand_squeeze?g->quantum_prepare_squeeze:g->quantum_prepare;
        void *radial_args[]={&side,&s.depth,&s.view,&quantum.kick,&g->quantum_count,&g->quantum_radii,quantum_args[13]};
        if (!ok(hipExtModuleLaunchKernel(prepare,(g->quantum_count+63)/64*64,1,1,
                                         64,1,1,0,g->stream,radial_args,NULL,g->start,NULL,0),
                "hipExtModuleLaunchKernel(quantum_prepare)")) return 0;
        if (s.seed_bend!=0. && g->quantum_bend_count) {
            if (!ok(hipExtModuleLaunchKernel(kernel,(w+15)/16*16,(rows+3)/4*4,1,
                                             16,4,1,0,g->stream,quantum_args,NULL,NULL,NULL,0),
                    "hipExtModuleLaunchKernel(quantum_expand)")) {
                hipStreamSynchronize(g->stream);
                return 0;
            }
            kernel=g->quantum_bend;
            cols=g->quantum_bend_count;
            rows=1;
            arguments=bend_args;
        }
    }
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
    if (row_map && !reference) {
        void *row_args[]={&w,&h,row_map,&g->layered_rows};
        if (!ok(hipExtModuleLaunchKernel(g->layered_prepass,(h+63)/64*64,1,1,64,1,1,0,
                                         g->stream,row_args,NULL,g->start,NULL,0),"hipExtModuleLaunchKernel(layered_prepass)")) return 0;
    }
    if (kernel==g->advanced_map_kernel[QFT_ADV_HOLONOMY]) {
        unsigned count=w+h;
        void *axis_args[]={&w,&h,&advanced_map.rule.loop,&g->holonomy_axes};
        if (!ok(hipExtModuleLaunchKernel(g->holonomy_prepass,(count+63)/64*64,1,1,64,1,1,0,
                                         g->stream,axis_args,NULL,g->start,NULL,0),"hipExtModuleLaunchKernel(holonomy_prepass)")) return 0;
    }
    if (kernel==g->geometric_map_kernel[QFT_GEOM_REFRACTION]) {
        unsigned count=w+h;
        void *axis_args[]={&w,&h,&geometric_map.rule.refraction,&g->refraction_axes};
        if (!ok(hipExtModuleLaunchKernel(g->refraction_prepass,(count+63)/64*64,1,1,64,1,1,0,
                                         g->stream,axis_args,NULL,g->start,NULL,0),"hipExtModuleLaunchKernel(refraction_prepass)")) return 0;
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
    /* The five generators use one deterministic path for live and replay.
       The independent scalar comparison is in visual/test_generators.c. */
    if(qft_base_is_zeta_generator(settings->base_fractal))
        return live_frame(g,w,h,settings,rgb,timing,0);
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
    case QFT_BASE_RHO_DYADIC:
    case QFT_BASE_N_BODY:
    case QFT_BASE_FIVE_BODY:
    case QFT_BASE_DENSITY_CLOUD:
    case QFT_BASE_DENSITY_CLOUD_LIVE:
    case QFT_BASE_MAP_HENON:
    case QFT_BASE_MAP_MCMILLAN:
    case QFT_BASE_MAP_ELLIPSE:
    case QFT_BASE_MAP_CYCLIC:
    case QFT_BASE_MAP_MIRROR:
    case QFT_BASE_MAP_LOZI:
    case QFT_BASE_MAP_TINKERBELL:
    case QFT_BASE_MAP_SPIRAL:
    case QFT_BASE_MAP_CAT:
    case QFT_BASE_MAP_RELAY:
    case QFT_BASE_MAP_COMPLEX_HENON:
    case QFT_BASE_MAP_TRACE:
    case QFT_BASE_MAP_LENS:
    case QFT_BASE_MAP_HOLONOMY:
    case QFT_BASE_MAP_RESONANCE:
    case QFT_BASE_MAP_LYNESS:
    case QFT_BASE_MAP_HARPER:
    case QFT_BASE_MAP_REFRACTION:
    case QFT_BASE_MAP_MOBIUS:
    case QFT_BASE_MAP_GRASSMANN:
    case QFT_BASE_MAP_ELLIPTIC_CHORDS:
    case QFT_BASE_MAP_JACOBI:
    case QFT_BASE_MAP_UMBILIC:
    case QFT_BASE_MAP_HYPERBOLIC:
    case QFT_BASE_MAP_LEE_YANG:
    case QFT_BASE_ORBIT_SOURCES:
    case QFT_BASE_ORBIT_CUSP:
    case QFT_BASE_ORBIT_DIPOLES:
    case QFT_BASE_ORBIT_FRONTS:
    case QFT_BASE_ORBIT_GRID:
    case QFT_BASE_LAYERED_SOURCES:
    case QFT_BASE_LAYERED_CUSP:
    case QFT_BASE_LAYERED_DIPOLES:
    case QFT_BASE_LAYERED_FRONTS:
    case QFT_BASE_LAYERED_GRID:
    case QFT_BASE_COHERENT_SOURCES:
    case QFT_BASE_CUSP_PROJECTION:
    case QFT_BASE_DIPOLE_NULLS:
    case QFT_BASE_COMPETING_FRONTS:
    case QFT_BASE_RECIPROCAL_GRID:
    case QFT_BASE_QG_JACOBIAN:
    case QFT_BASE_QG_FUBINI_STUDY:
    case QFT_BASE_QG_BARGMANN:
    case QFT_BASE_QG_CLOCK:
    case QFT_BASE_QG_ECHO:
    case QFT_BASE_QG_PULSE_LENS:
    case QFT_BASE_QG_PULSE_OCTUPOLE:
    case QFT_BASE_QG_PULSE_CROSSED:
    case QFT_BASE_QG_PULSE_ELLIPTIC:
    case QFT_BASE_QG_PULSE_VORTEX:
        break;
    default:
        return 0;
    }
    return live_frame(g,w,h,settings,rgb,timing,1);
}

int render_gpu_live(RenderGpu *g,unsigned w,unsigned h,const QftVisualSettings *settings,uint32_t *rgb) {
    return render_gpu_live_timed(g,w,h,settings,rgb,NULL);
}

int render_gpu_check_rho(RenderGpu *g) {
    size_t bytes=QFT_RHO_CHECK_COUNT*sizeof(QftRhoDyadicResult);
    QftRhoDyadicResult *results=malloc(bytes);
    if (!results) return 0;
    unsigned rows=(sizeof *results+2*sizeof(uint32_t)-1)/(2*sizeof(uint32_t));
    void *args[]={&g->pixels};
    int ok=render_gpu_resize(g,QFT_RHO_CHECK_COUNT,rows) &&
           submit(g,g->rho_check,QFT_RHO_CHECK_COUNT,1,bytes,args,0) &&
           complete(g,(uint32_t *)results,NULL);
    for (unsigned i=0;ok && i<QFT_RHO_CHECK_COUNT;++i) {
        QftRhoDyadicResult a=qft_rho_check_sample(i),b=results[i];
        const double cpu[]={a.z0,a.z1,a.z2,a.loss,a.curvature,a.effective_defect,a.relative_depletion};
        const double hip[]={b.z0,b.z1,b.z2,b.loss,b.curvature,b.effective_defect,b.relative_depletion};
        ok=a.valid==b.valid;
        for (size_t field=0;ok && field<sizeof cpu/sizeof cpu[0];++field) {
            double tolerance=fmax(DBL_TRUE_MIN,fabs(cpu[field])*2e-13);
            ok=fabs(cpu[field]-hip[field])<=tolerance;
            if (!ok) fprintf(stderr,"Oscillator sample %u, field %zu: CPU %.17g, HIP %.17g\n",
                             i,field,cpu[field],hip[field]);
        }
        if (a.valid!=b.valid) fprintf(stderr,"Oscillator sample %u: CPU valid %u, HIP valid %u\n",i,a.valid,b.valid);
    }
    free(results);
    return ok;
}

void render_gpu_close(RenderGpu *g) {
    if (!g) return;
    if (g->stream) hipStreamSynchronize(g->stream);
    release_buffers(g);
    if(g->zg_data) hipFree(g->zg_data);
    if(g->zg_cache) hipFree(g->zg_cache);
    free(g->zg_edited);
    free(g->zg_table);
    if (g->copy_finish) hipEventDestroy(g->copy_finish);
    if (g->copy_start) hipEventDestroy(g->copy_start);
    if (g->finish) hipEventDestroy(g->finish);
    if (g->start) hipEventDestroy(g->start);
    if (g->stream) hipStreamDestroy(g->stream);
    if (g->module) hipModuleUnload(g->module);
    for (size_t i=0;i<sizeof g->five_body_orbits/sizeof g->five_body_orbits[0];++i) free(g->five_body_orbits[i]);
    for (size_t i=0;i<sizeof g->n_body_orbits/sizeof g->n_body_orbits[0];++i) free(g->n_body_orbits[i]);
    free(g);
}
