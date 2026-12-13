/* zeta-pixel-hip-v1: isolated native Windows AMD HIP work check.
 * Compiles the standalone kernel using the existing COMGR C interface.
 * Full inverse-index parity precedes the timed RGB565 frame sweep.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pixel_transport.h"
#include "../../visual/bench_hip_compile.h"

enum { TABLE_WORDS=4*ZPT_SIDE, CASES=36, REPEATS=24, BLOCK=128 };
enum { HOST_TO_DEVICE=1 };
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
               offsetof(HipProperties,integrated)==396 &&
               offsetof(HipProperties,arch)==1160,"HIP R0600 x64 ABI");
_Static_assert(sizeof(uint16_t)==2 && sizeof(int16_t)==2 &&
               sizeof(unsigned)==4 && sizeof(uint32_t)==4,"word ABI");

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
__declspec(dllimport) int hipMalloc(void **,size_t);
__declspec(dllimport) int hipFree(void *);
__declspec(dllimport) int hipHostMalloc(void **,size_t,unsigned);
__declspec(dllimport) int hipHostFree(void *);
__declspec(dllimport) int hipMemcpy(void *,const void *,size_t,int);
__declspec(dllimport) int hipMemcpyAsync(void *,const void *,size_t,int,void *);
__declspec(dllimport) int hipMemcpyDtoHAsync(void *,void *,size_t,void *);
__declspec(dllimport) int hipExtModuleLaunchKernel(void *,unsigned,unsigned,unsigned,
            unsigned,unsigned,unsigned,size_t,void *,void **,void **,void *,void *,unsigned);

typedef struct { unsigned tick; int bend; } Setting;
typedef struct {
    void *module,*index_kernel,*gather_kernel,*stream;
    void *dtable,*dsource,*doutput,*htable,*staging;
} Gpu;
static const size_t frame_bytes=(size_t)ZPT_COUNT*sizeof(uint16_t);
static const size_t index_bytes=(size_t)ZPT_COUNT*sizeof(uint32_t);
static const size_t table_bytes=TABLE_WORDS*sizeof(int16_t);
static double ms_per_tick;
static int checked(int code,const char *op) {
    if(!code) return 1;
    fprintf(stderr,"%s: %s (%d)\n",op,hipGetErrorString(code),code);
    return 0;
}
static int choose(HipProperties *selected) {
    int count=0,best=-1;
    if(!checked(hipInit(0),"hipInit") ||
       !checked(hipGetDeviceCount(&count),"hipGetDeviceCount")) return 0;
    for(int i=0;i<count;++i) {
        HipProperties p={0};
        if(!checked(hipGetDevicePropertiesR0600(&p,i),"hipGetDevicePropertiesR0600")) continue;
        if(best<0 || p.integrated<selected->integrated ||
            (p.integrated==selected->integrated && p.total_memory>selected->total_memory)) {
            best=i;*selected=p;
        }
    }
    if(best<0) { fputs("No compatible HIP device\n",stderr);return 0; }
    selected->name[255]=0;selected->arch[255]=0;
    return checked(hipSetDevice(best),"hipSetDevice");
}
static char *read_source(size_t *size) {
    const char *path="candidates/zeta-fractal-generators/pixel_transport.hip";
    FILE *f=fopen(path,"rb");
    if(!f) {perror(path);return NULL;}
    long n=fseek(f,0,SEEK_END)==0?ftell(f):-1;
    if(n<=0 || fseek(f,0,SEEK_SET)!=0) {fclose(f);return NULL;}
    char *p=malloc((size_t)n+1);
    if(!p || fread(p,1,(size_t)n,f)!=(size_t)n) {free(p);fclose(f);return NULL;}
    if(fclose(f)!=0) {free(p);return NULL;}
    p[n]=0;*size=(size_t)n;return p;
}
static int open_gpu(Gpu *g) {
    HipProperties p={0};
    if(!choose(&p)) return 0;
    printf("DEVICE\t%s\t%s\n",p.name,p.arch);
    size_t n=0,e=0;void *elf=NULL;
    char *source=read_source(&n);
    if(!source) return 0;
    int compiled=qft_compile_amdgpu("pixel_transport.hip",source,n,p.arch,&elf,&e);
    free(source);
    if(!compiled || !elf || !e) {free(elf);return 0;}
    int loaded=hipModuleLoadData(&g->module,elf);free(elf);
    return checked(loaded,"hipModuleLoadData") &&
        checked(hipModuleGetFunction(&g->index_kernel,g->module,"zpt_index_probe"),"index kernel") &&
        checked(hipModuleGetFunction(&g->gather_kernel,g->module,"zpt_gather565"),"gather kernel") &&
        checked(hipStreamCreateWithFlags(&g->stream,1),"hipStreamCreateWithFlags") &&
        checked(hipMalloc(&g->dtable,table_bytes),"table allocation") &&
        checked(hipMalloc(&g->dsource,frame_bytes),"source allocation") &&
        checked(hipMalloc(&g->doutput,index_bytes),"output allocation") &&
        checked(hipHostMalloc(&g->htable,table_bytes,0),"pinned table allocation") &&
        checked(hipHostMalloc(&g->staging,index_bytes,0),"pinned readback allocation");
}
static void close_gpu(Gpu *g) {
    if(g->stream) (void)hipStreamSynchronize(g->stream);
    if(g->staging) (void)hipHostFree(g->staging);
    if(g->htable) (void)hipHostFree(g->htable);
    if(g->doutput) (void)hipFree(g->doutput);
    if(g->dsource) (void)hipFree(g->dsource);
    if(g->dtable) (void)hipFree(g->dtable);
    if(g->stream) (void)hipStreamDestroy(g->stream);
    if(g->module) (void)hipModuleUnload(g->module);
}
/* Fuse the adjacent horizontal shifts exactly; no rounding at fusion. */
static int pack_tables(Setting s,int16_t *table,unsigned *q) {
    ZptMap m;
    if(!zpt_prepare(&m,s.tick,s.bend)) return 0;
    *q=m.quarter;
    for(unsigned i=0;i<ZPT_SIDE;++i) {
        table[i]=(int16_t)(m.quadratic[i]-(*q?0:m.horizontal[i]));
        table[ZPT_SIDE+i]=m.horizontal[i];
        table[2*ZPT_SIDE+i]=m.vertical[i];
        table[3*ZPT_SIDE+i]=(int16_t)(m.horizontal[i]+m.quadratic[i]);
    }
    return 1;
}
static int submit(Gpu *g,Setting setting,int probe) {
    unsigned q;
    if(!pack_tables(setting,(int16_t *)g->htable,&q)) return 0;
    if(!checked(hipMemcpyAsync(g->dtable,g->htable,table_bytes,HOST_TO_DEVICE,g->stream),
            "table upload")) return 0;
    void *index_args[]={&g->dtable,&q,&g->doutput};
    void *gather_args[]={&g->dtable,&q,&g->dsource,&g->doutput};
    unsigned global=(ZPT_COUNT+BLOCK-1u)/BLOCK*BLOCK;
    if(!checked(hipExtModuleLaunchKernel(probe?g->index_kernel:g->gather_kernel,
            global,1,1,BLOCK,1,1,0,g->stream,probe?index_args:gather_args,NULL,NULL,NULL,0),
            "kernel launch")) return 0;
    if(!checked(hipMemcpyDtoHAsync(g->staging,g->doutput,
            probe?index_bytes:frame_bytes,g->stream),"readback")) return 0;
    return checked(hipStreamSynchronize(g->stream),"frame synchronization");
}
static uint16_t le16(const unsigned char *p) {
    return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8));
}
static uint32_t le32(const unsigned char *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
/* Optional input must match the preceding reference export format exactly. */
static int read_reference_bmp(const char *path,uint16_t *src) {
    unsigned char h[66],row[2*ZPT_SIDE];
    FILE *f=fopen(path,"rb");
    if(!f) {perror(path);return 0;}
    int ok=fread(h,1,sizeof(h),f)==sizeof(h) &&
        h[0]=='B' && h[1]=='M' && le32(h+2)==66u+(uint32_t)frame_bytes &&
        le32(h+10)==66 && le32(h+14)==40 &&
        le32(h+18)==ZPT_SIDE && le32(h+22)==(uint32_t)(-ZPT_SIDE) &&
        le16(h+26)==1 && le16(h+28)==16 && le32(h+30)==3 &&
        le32(h+34)==frame_bytes && le32(h+54)==0xf800 &&
        le32(h+58)==0x07e0 && le32(h+62)==0x001f;
    for(unsigned y=0;y<ZPT_SIDE && ok;++y) {
        ok=fread(row,1,sizeof(row),f)==sizeof(row);
        if(ok) for(unsigned x=0;x<ZPT_SIDE;++x)
            src[(size_t)y*ZPT_SIDE+x]=le16(row+2*x);
    }
    if(ok && (fgetc(f)!=EOF || ferror(f))) ok=0;
    if(fclose(f)!=0) ok=0;
    if(!ok) fputs("Input is not a complete native reference RGB565 BMP\n",stderr);
    return ok;
}
static int compare_frame(const uint16_t *out,const uint16_t *ref,Setting s) {
    if(memcmp(out,ref,frame_bytes)==0) return 1;
    for(size_t i=0;i<ZPT_COUNT;++i) if(out[i]!=ref[i]) {
        fprintf(stderr,"RGB565_MISMATCH tick=%u bend=%d index=%zu got=%u expected=%u\n",
                s.tick,s.bend,i,(unsigned)out[i],(unsigned)ref[i]);break;
    }
    return 0;
}
static int now(LARGE_INTEGER *t) {
    if(QueryPerformanceCounter(t)) return 1;
    fputs("Performance counter unavailable\n",stderr);return 0;
}
/* Cache the ORIGINAL CPU index relation, not the GPU result.
 * This relation is independent of every baseline pixel value.
 */
static int check_indices(Gpu *g,const Setting *settings,uint32_t *cpu_indices) {
    for(unsigned j=0;j<CASES;++j) {
        ZptMap m;Setting s=settings[j];
        if(!zpt_prepare(&m,s.tick,s.bend) || !submit(g,s,1)) return 0;
        const uint32_t *indices=(const uint32_t *)g->staging;
        uint32_t *ref=cpu_indices+(size_t)j*ZPT_COUNT;
        for(size_t i=0;i<ZPT_COUNT;++i) {
            size_t k=zpt_index(zpt_inverse(&m,zpt_point(i)));
            if(k>=ZPT_COUNT || indices[i]!=k ||
                !zpt_equal(zpt_forward(&m,zpt_point(k)),zpt_point(i))) {
                fprintf(stderr,"INDEX_MISMATCH tick=%u bend=%d index=%zu got=%u expected=%zu\n",
                    s.tick,s.bend,i,(unsigned)indices[i],k);
                return 0;
            }
            ref[i]=(uint32_t)k;
        }
    }
    printf("INDEX_PARITY_PASS\tcases=%u\tpositions=%u\n",
        (unsigned)CASES,(unsigned)(CASES*ZPT_COUNT));
    return 1;
}
typedef struct { unsigned misses,total; double worst,sum; } Stats;
static int join_path(char *out,size_t cap,const char *dir,unsigned id,int transported) {
    int n;
    if(transported)
        n=snprintf(out,cap,"%s\\zeta-%02u-t0128-b+256.bmp",dir,id);
    else n=snprintf(out,cap,"%s\\zeta-%02u-base.bmp",dir,id);
    if(n<0 || (size_t)n>=cap) {fputs("Baseline path too long\n",stderr);return 0;}
    return 1;
}
/* Read the separately exported CPU transport at the anchor setting and
 * compare against the original CPU inverse relation independently rebuilt
 * for this work check. This validates every stored transported word too.
 */
static int verify_export(const char *dir,unsigned id,const Setting *settings,
        const uint16_t *expected,uint16_t *scratch) {
    char path[4096];
    for(unsigned j=0;j<CASES;++j) {
        if(settings[j].tick!=128 || settings[j].bend!=256) continue;
        if(!join_path(path,sizeof(path),dir,id,1) || !read_reference_bmp(path,scratch)) return 0;
        if(!compare_frame(scratch,expected+(size_t)j*ZPT_COUNT,settings[j])) {
            fprintf(stderr,"EXPORTED_BMP_MISMATCH\tcandidate=%02u\n",id);return 0;
        }
        printf("EXPORTED_BMP_PARITY_PASS\tcandidate=%02u\twords=%u\n",id,ZPT_COUNT);
        return 1;
    }
    fputs("Missing export anchor setting\n",stderr);return 0;
}
static int run_source(Gpu *g,const Setting *settings,const uint32_t *cpu_indices,
        const uint16_t *src,uint16_t *out,uint16_t *expected,
        unsigned id,const char *batch_dir,Stats *all) {
    /* Only the input image changes; index equivalence has already passed.
     * Each new input is explicitly uploaded once before its own sweep.
     */
    if(!checked(hipMemcpy(g->dsource,src,frame_bytes,HOST_TO_DEVICE),
            "baseline upload")) return 0;
    for(unsigned j=0;j<CASES;++j) {
        const uint32_t *ind=cpu_indices+(size_t)j*ZPT_COUNT;
        uint16_t *ref=expected+(size_t)j*ZPT_COUNT;
        for(size_t i=0;i<ZPT_COUNT;++i) ref[i]=src[ind[i]];
    }
    if(batch_dir && !verify_export(batch_dir,id,settings,expected,out)) return 0;
    for(unsigned j=0;j<CASES;++j) {
        Setting s=settings[j];
        if(!submit(g,s,0) || !compare_frame((const uint16_t *)g->staging,
                expected+(size_t)j*ZPT_COUNT,s)) return 0;
    }
    printf("SOURCE_WARM_PARITY_PASS\tcandidate=%02u\tframes=%u\n",id,(unsigned)CASES);
    Stats st={0};
    for(unsigned r=0;r<REPEATS;++r) {
        for(unsigned j=0;j<CASES;++j) {
            Setting s=settings[j];LARGE_INTEGER a,b;
            if(!now(&a) || !submit(g,s,0)) return 0;
            memcpy(out,g->staging,frame_bytes);
            if(!now(&b) || b.QuadPart<a.QuadPart) return 0;
            double ms=(double)(b.QuadPart-a.QuadPart)*ms_per_tick;
            unsigned miss=ms>2.50;
            st.misses+=miss;++st.total;st.sum+=ms;if(ms>st.worst) st.worst=ms;
            printf("%02u\t%u\t%d\t%u\t%.6f\t%u\n",id,s.tick,s.bend,r,ms,miss);
            if(!compare_frame(out,expected+(size_t)j*ZPT_COUNT,s)) return 0;
        }
    }
    printf("SOURCE_PARITY_PASS\tcandidate=%02u\tframes=%u\n",id,st.total);
    printf("SOURCE_BUDGET\tcandidate=%02u\tframes=%u\tmisses=%u\tmean_ms=%.6f\tmax_ms=%.6f\n",
        id,st.total,st.misses,st.sum/st.total,st.worst);
    all->misses+=st.misses;all->total+=st.total;all->sum+=st.sum;
    if(st.worst>all->worst) all->worst=st.worst;
    return 1;
}
#include "gpu_transaction_check.h"
#include "fast_view_check.h"
#include "sparse_edit_check.h"
#include "brush_hip_check.h"
#ifdef ZETA_INTERACTIVE_PREVIEW
#include "zeta_verified_window.h"
#endif

int main(int argc,char **argv) {
#ifdef ZETA_INTERACTIVE_PREVIEW
    if(argc==3 && strcmp(argv[1],"--preview")==0 && argv[2][0])
        return run_zeta_preview(argv[2],0,NULL,0);
    if((argc==3 || argc==4) && strcmp(argv[1],"--brush-preview")==0 && argv[2][0] &&
       (argc==3 || argv[3][0]))
        return run_zeta_preview(argv[2],1,argc==4?argv[3]:NULL,0);
    if(argc==4 && strcmp(argv[1],"--brush-restore")==0 && argv[2][0] && argv[3][0])
        return run_zeta_preview(argv[2],1,argv[3],1);
#endif
    if(argc==2 && strcmp(argv[1],"--transactions")==0)
        return run_gpu_transactions(0);
    if(argc==2 && strcmp(argv[1],"--publication")==0)
        return run_gpu_transactions(1);
    if((argc==2 || argc==3) && strcmp(argv[1],"--fast-view")==0)
        return run_fast_view(argc==3?argv[2]:NULL);
    if((argc==2 || argc==3) && strcmp(argv[1],"--sparse-edit")==0)
        return run_sparse_edit(argc==3?argv[2]:NULL);
    if((argc==2 || argc==3) && strcmp(argv[1],"--brush")==0)
        return run_brush_hip(argc==3?argv[2]:NULL,0);
    if((argc==2 || argc==3) && strcmp(argv[1],"--brush-packed")==0)
        return run_brush_hip(argc==3?argv[2]:NULL,1);
    const char *batch_dir=NULL,*single_path=NULL;
    if(argc==3 && strcmp(argv[1],"--batch")==0 && argv[2][0])
        batch_dir=argv[2];
    else if(argc==2 && argv[1][0] && strcmp(argv[1],"--batch")!=0)
        single_path=argv[1];
    else if(argc!=1) {
        fputs("Usage: pixel_hip_bench [reference-baseline.bmp | --batch export-directory | --fast-view [reference-baseline.bmp] | --sparse-edit [reference-baseline.bmp] | --brush [reference-baseline.bmp] | --brush-packed [reference-baseline.bmp] | --transactions | --publication]\n",stderr);
        return 2;
    }
    const unsigned ticks[]={0,1,128,255,256,257,511,512,768,769,1023,1024};
    const int bends[]={-256,0,256};
    const unsigned ids[]={1,2,3,4,5,6,8,9,10,11,12,13,14};
    Setting settings[CASES];
    unsigned c=0;
    for(unsigned j=0;j<sizeof(ticks)/sizeof(ticks[0]);++j)
        for(unsigned b=0;b<sizeof(bends)/sizeof(bends[0]);++b)
            settings[c++]=(Setting){ticks[j],bends[b]};
    if(c!=CASES) return 1;
    int rc=1;Gpu g={0};Stats all={0};
    uint16_t *src=malloc(frame_bytes),*out=malloc(frame_bytes);
    uint16_t *expected=malloc(CASES*frame_bytes);
    uint32_t *cpu_indices=malloc(CASES*index_bytes);
    LARGE_INTEGER hz;
    if(!src || !out || !expected || !cpu_indices ||
        !QueryPerformanceFrequency(&hz) || hz.QuadPart<=0) {
        fputs("Host allocation or timer failed\n",stderr);goto done;
    }
    ms_per_tick=1000.0/(double)hz.QuadPart;
    if(!open_gpu(&g) || !check_indices(&g,settings,cpu_indices)) goto done;
    puts("candidate\ttick\tbend\trepeat\tsynchronized_ms\tdeadline_miss");
    if(batch_dir) {
        for(unsigned j=0;j<sizeof(ids)/sizeof(ids[0]);++j) {
            char path[4096];unsigned id=ids[j];
            if(!join_path(path,sizeof(path),batch_dir,id,0) || !read_reference_bmp(path,src))
                goto done;
            printf("BASELINE\tcandidate=%02u\t%s\n",id,path);
            if(!run_source(&g,settings,cpu_indices,src,out,expected,id,batch_dir,&all)) goto done;
        }
    } else {
        if(single_path) {
            if(!read_reference_bmp(single_path,src)) goto done;
            printf("BASELINE\t%s\n",single_path);
        } else {
            for(size_t i=0;i<ZPT_COUNT;++i) src[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
            puts("BASELINE\tpatterned RGB565 field");
        }
        if(!run_source(&g,settings,cpu_indices,src,out,expected,0,NULL,&all)) goto done;
    }
    unsigned count=batch_dir?(unsigned)(sizeof(ids)/sizeof(ids[0])):1u;
    if(all.total!=count*CASES*REPEATS) {
        fputs("Incomplete sweep\n",stderr);goto done;
    }
    printf("RGB565_PARITY_PASS\tbaselines=%u\tframes=%u\twords=%llu\n",
        count,all.total,(unsigned long long)all.total*ZPT_COUNT);
    printf("TRANSPORT_BUDGET\tframes=%u\tmisses=%u\tmean_ms=%.6f\tmax_ms=%.6f\n",
        all.total,all.misses,all.sum/all.total,all.worst);
    if(all.misses) {puts("TRANSPORT_BUDGET_MISSED");rc=3;}
    else {puts("TRANSPORT_BUDGET_PASS (transport only)");rc=0;}
done:
    close_gpu(&g);free(cpu_indices);free(expected);free(out);free(src);
    return rc;
}
