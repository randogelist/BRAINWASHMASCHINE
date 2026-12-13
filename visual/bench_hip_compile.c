#include "bench_hip_compile.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Public AMD COMGR v3 C ABI, ROCm 7.0.0:
   https://github.com/ROCm/llvm-project/blob/rocm-7.0.0/amd/comgr/include/amd_comgr.h.in
   These declarations are the subset imported from the driver by the bench. */
typedef struct { uint64_t handle; } Data;
typedef struct { uint64_t handle; } Set;
typedef struct { uint64_t handle; } Info;
enum { SOURCE=1, INCLUDE=2, LOG=5, EXECUTABLE=8, HIP_LANGUAGE=3,
       COMPILE_SOURCE_TO_RELOCATABLE=0xD, LINK_RELOCATABLE_TO_EXECUTABLE=0x7 };
__declspec(dllimport) int amd_comgr_create_data(int,Data *);
__declspec(dllimport) int amd_comgr_release_data(Data);
__declspec(dllimport) int amd_comgr_set_data(Data,size_t,const char *);
__declspec(dllimport) int amd_comgr_set_data_name(Data,const char *);
__declspec(dllimport) int amd_comgr_get_data(Data,size_t *,char *);
__declspec(dllimport) int amd_comgr_create_data_set(Set *);
__declspec(dllimport) int amd_comgr_destroy_data_set(Set);
__declspec(dllimport) int amd_comgr_data_set_add(Set,Data);
__declspec(dllimport) int amd_comgr_action_data_get_data(Set,int,size_t,Data *);
__declspec(dllimport) int amd_comgr_create_action_info(Info *);
__declspec(dllimport) int amd_comgr_destroy_action_info(Info);
__declspec(dllimport) int amd_comgr_action_info_set_language(Info,int);
__declspec(dllimport) int amd_comgr_action_info_set_isa_name(Info,const char *);
__declspec(dllimport) int amd_comgr_action_info_set_logging(Info,bool);
__declspec(dllimport) int amd_comgr_action_info_set_option_list(Info,const char **,size_t);
__declspec(dllimport) int amd_comgr_do_action(int,Info,Set,Set);

static int add_data(Set input,int kind,const char *name,const char *bytes,size_t size) {
    Data data={0};
    int status=amd_comgr_create_data(kind,&data);
    if (!status) status=amd_comgr_set_data_name(data,name);
    if (!status) status=amd_comgr_set_data(data,size,bytes);
    if (!status) status=amd_comgr_data_set_add(input,data);
    if (data.handle) amd_comgr_release_data(data);
    return status;
}

static void *read_object(Set set,int kind,size_t *size) {
    Data data={0};
    size_t n=0;
    char *result=NULL;
    if (amd_comgr_action_data_get_data(set,kind,0,&data)) return NULL;
    if (!amd_comgr_get_data(data,&n,NULL) && n && n<SIZE_MAX) {
        result=malloc(n+1);
        if (result && amd_comgr_get_data(data,&n,result)) {free(result); result=NULL;}
        if (result) {result[n]=0; *size=n;}
    }
    amd_comgr_release_data(data);
    return result;
}

static int add_header(Set input,const char *path,const char *name) {
    FILE *f=fopen(path,"rb");
    if (!f) {perror(path); return 1;}
    int status=1;
    if (!fseek(f,0,SEEK_END)) {
        long n=ftell(f);
        if (n>0 && !fseek(f,0,SEEK_SET)) {
            char *bytes=malloc((size_t)n);
            if (bytes && fread(bytes,1,(size_t)n,f)==(size_t)n)
                status=add_data(input,INCLUDE,name,bytes,(size_t)n);
            free(bytes);
        }
    }
    fclose(f);
    return status;
}

int qft_compile_amdgpu(const char *source_name,const char *source,size_t source_size,
                       const char *arch,void **elf,size_t *elf_size) {
    char isa[128];
    if (!source_name || !source || !arch || !elf || !elf_size) return 0;
    *elf=NULL; *elf_size=0;
    int n=snprintf(isa,sizeof isa,"amdgcn-amd-amdhsa--%s",arch);
    if (n<0 || (size_t)n>=sizeof isa) return 0;
    const char *options[]={"-O2","-nogpuinc","-ffp-contract=off"};
    Info info={0};
    Set input={0},reloc={0},output={0},diagnostics={0};
    int err;
#define REQUIRE(operation) do { if ((err=(operation))!=0) { \
    fprintf(stderr,"COMGR: %s failed (%d)\n",#operation,err); goto done; } } while (0)
    REQUIRE(amd_comgr_create_action_info(&info));
    REQUIRE(amd_comgr_create_data_set(&input));
    REQUIRE(amd_comgr_create_data_set(&reloc));
    REQUIRE(amd_comgr_create_data_set(&output));
    REQUIRE(amd_comgr_action_info_set_isa_name(info,isa));
    REQUIRE(amd_comgr_action_info_set_language(info,HIP_LANGUAGE));
    REQUIRE(amd_comgr_action_info_set_logging(info,true));
    REQUIRE(amd_comgr_action_info_set_option_list(info,options,sizeof options/sizeof options[0]));
    REQUIRE(add_data(input,SOURCE,source_name,source,source_size));
    REQUIRE(add_header(input,"logic/qft_orbit_internal.h","qft_orbit_internal.h"));
    REQUIRE(add_header(input,"logic/qft_critical_dual.h","qft_critical_dual.h"));
    REQUIRE(add_header(input,"logic/qft_halley.h","qft_halley.h"));
    REQUIRE(add_header(input,"logic/qft_sextic.h","qft_sextic.h"));
    REQUIRE(add_header(input,"logic/qft_base.h","qft_base.h"));
    REQUIRE(add_header(input,"logic/qft_archive.h","qft_archive.h"));
    REQUIRE(add_header(input,"visual/archive_ink.h","archive_ink.h"));
    REQUIRE(add_header(input,"visual/archive_device.h","archive_device.h"));
    REQUIRE(add_header(input,"logic/qft_zeta.h","qft_zeta.h"));
    REQUIRE(add_header(input,"logic/qft_generators.h","qft_generators.h"));
    REQUIRE(add_header(input,"visual/zg_film.h","zg_film.h"));
    REQUIRE(add_header(input,"visual/zg_device.h","zg_device.h"));
    REQUIRE(add_header(input,"visual/zeta_film.h","zeta_film.h"));
    REQUIRE(add_header(input,"visual/zeta_device.h","zeta_device.h"));
    REQUIRE(add_header(input,"logic/qft_field.h","qft_field.h"));
    REQUIRE(add_header(input,"logic/qft_escape.h","qft_escape.h"));
    REQUIRE(add_header(input,"logic/qft_fold.h","qft_fold.h"));
    REQUIRE(add_header(input,"logic/qft_cayley.h","qft_cayley.h"));
    REQUIRE(add_header(input,"logic/qft_twist.h","qft_twist.h"));
    REQUIRE(add_header(input,"logic/qft_carry.h","qft_carry.h"));
    REQUIRE(add_header(input,"logic/qft_logistic.h","qft_logistic.h"));
    REQUIRE(add_header(input,"logic/qft_talbot.h","qft_talbot.h"));
    REQUIRE(add_header(input,"logic/qft_ggh.h","qft_ggh.h"));
    REQUIRE(add_header(input,"logic/qft_qqrh.h","qft_qqrh.h"));
    REQUIRE(add_header(input,"logic/qft_wedge_batch.h","qft_wedge_batch.h"));
    REQUIRE(add_header(input,"logic/qft_packing.h","qft_packing.h"));
    REQUIRE(add_header(input,"logic/qft_golay.h","qft_golay.h"));
    REQUIRE(add_header(input,"logic/qft_baker.h","qft_baker.h"));
    REQUIRE(add_header(input,"logic/qft_sponge.h","qft_sponge.h"));
    REQUIRE(add_header(input,"logic/qft_admission_orbit.h","qft_admission_orbit.h"));
    REQUIRE(add_header(input,"logic/qft_admission_shell.h","qft_admission_shell.h"));
    REQUIRE(add_header(input,"logic/qft_dynamic_shear.h","qft_dynamic_shear.h"));
    REQUIRE(add_header(input,"logic/qft_dynamic_wave.h","qft_dynamic_wave.h"));
    REQUIRE(add_header(input,"logic/qft_dynamic_substitution.h","qft_dynamic_substitution.h"));
    REQUIRE(add_header(input,"logic/qft_seeded_orbits.h","qft_seeded_orbits.h"));
    REQUIRE(add_header(input,"logic/qft_seeded_witness.h","qft_seeded_witness.h"));
    REQUIRE(add_header(input,"logic/qft_quantum_geometry.h","qft_quantum_geometry.h"));
    REQUIRE(add_header(input,"logic/qft_quantum_pulses.h","qft_quantum_pulses.h"));
    REQUIRE(add_header(input,"logic/qft_rho_dyadic.h","qft_rho_dyadic.h"));
    REQUIRE(add_header(input,"visual/qg_render_map.h","qg_render_map.h"));
    REQUIRE(add_header(input,"visual/quantum_geometry_device.h","quantum_geometry_device.h"));
    REQUIRE(add_header(input,"logic/qft_five_body.h","qft_five_body.h"));
    REQUIRE(add_header(input,"visual/five_body_frame.h","five_body_frame.h"));
    REQUIRE(add_header(input,"visual/five_body_device.h","five_body_device.h"));
    REQUIRE(add_header(input,"logic/qft_n_body.h","qft_n_body.h"));
    REQUIRE(add_header(input,"visual/n_body_frame.h","n_body_frame.h"));
    REQUIRE(add_header(input,"visual/n_body_device.h","n_body_device.h"));
    REQUIRE(add_header(input,"visual/herglotz_device.h","herglotz_device.h"));
    REQUIRE(add_header(input,"logic/qft_moving_fields.h","qft_moving_fields.h"));
    REQUIRE(add_header(input,"visual/moving_fields_device.h","moving_fields_device.h"));
    REQUIRE(add_header(input,"logic/qft_runner_maps.h","qft_runner_maps.h"));
    REQUIRE(add_header(input,"visual/runner_maps_device.h","runner_maps_device.h"));
    REQUIRE(add_header(input,"logic/qft_advanced_maps.h","qft_advanced_maps.h"));
    REQUIRE(add_header(input,"visual/advanced_maps_device.h","advanced_maps_device.h"));
    REQUIRE(add_header(input,"logic/qft_geometric_maps.h","qft_geometric_maps.h"));
    REQUIRE(add_header(input,"visual/geometric_maps_device.h","geometric_maps_device.h"));
    REQUIRE(add_header(input,"logic/qft_structure_maps.h","qft_structure_maps.h"));
    REQUIRE(add_header(input,"visual/structure_maps_device.h","structure_maps_device.h"));
    REQUIRE(add_header(input,"visual/rho_portrait.h","rho_portrait.h"));
    REQUIRE(add_header(input,"visual/rho_equivalence.h","rho_equivalence.h"));
    REQUIRE(add_header(input,"visual/packing_device.h","packing_device.h"));
    REQUIRE(add_header(input,"visual/golay_device.h","golay_device.h"));
    REQUIRE(add_header(input,"visual/baker_device.h","baker_device.h"));
    REQUIRE(add_header(input,"visual/sponge_device.h","sponge_device.h"));
    REQUIRE(add_header(input,"visual/admission_orbit_device.h","admission_orbit_device.h"));
    REQUIRE(add_header(input,"visual/admission_shell_device.h","admission_shell_device.h"));
    REQUIRE(add_header(input,"visual/dynamic_shear_device.h","dynamic_shear_device.h"));
    REQUIRE(add_header(input,"visual/dynamic_wave_device.h","dynamic_wave_device.h"));
    REQUIRE(add_header(input,"visual/dynamic_substitution_device.h","dynamic_substitution_device.h"));
    REQUIRE(add_header(input,"visual/seeded_orbits_device.h","seeded_orbits_device.h"));
    REQUIRE(add_header(input,"visual/seeded_witness_device.h","seeded_witness_device.h"));
    REQUIRE(add_header(input,"logic/qft_structure_map.h","qft_structure_map.h"));
    diagnostics=reloc;
    REQUIRE(amd_comgr_do_action(COMPILE_SOURCE_TO_RELOCATABLE,info,input,reloc));
    REQUIRE(amd_comgr_action_info_set_option_list(info,NULL,0));
    diagnostics=output;
    REQUIRE(amd_comgr_do_action(LINK_RELOCATABLE_TO_EXECUTABLE,info,reloc,output));
    *elf=read_object(output,EXECUTABLE,elf_size);
done:
    if (!*elf && diagnostics.handle) {
        size_t used=0; char *log=read_object(diagnostics,LOG,&used);
        if (log) {fputs(log,stderr);free(log);}
    }
    if (output.handle) amd_comgr_destroy_data_set(output);
    if (reloc.handle) amd_comgr_destroy_data_set(reloc);
    if (input.handle) amd_comgr_destroy_data_set(input);
    if (info.handle) amd_comgr_destroy_action_info(info);
    return *elf!=NULL;
#undef REQUIRE
}
