/* Separate headless HIP brush admission candidate. Includes after fast
 * view and sparse-edit helpers. No actual device pass is implied.
 */
#ifndef ZETA_BRUSH_HIP_CHECK_H
#define ZETA_BRUSH_HIP_CHECK_H
#include "brush_transfer.h"

typedef struct {
    ZbrState brush;
    Gpu *gpu;
    void *dev[2];
    unsigned active;
    Zpub pub;
} Zbh;
typedef struct { size_t required,words,runs; double ms; } ZbhStats;
static int zbh_source(Zbh *h,unsigned slot,const uint16_t *src) {
    Gpu v=*h->gpu;v.dsource=h->dev[slot];
    return zfv_source_ok(&v,src);
}
static int zbh_submit(Zbh *h,unsigned slot,const ZptMap *map,int probe,void *dst) {
    Gpu v=*h->gpu;v.dsource=h->dev[slot];
    return zfv_submit(&v,map,probe,dst);
}
/* Every coalesced interval is written as absolute values and read back.
 * Gaps contain their correct target values, including protected bits. */
static int zbh_repair(Zbh *h,uint64_t t,size_t gap,ZbhStats *st) {
    const uint16_t *src=ztx_pending_source(&h->brush.tx,t);
    if(!src) return 0;
    st->required=h->brush.repair.n;
    size_t cursor=0;ZtxRun run;
    int result;
    while((result=zbt_next(&h->brush,t,gap,&cursor,&run))==1) {
        size_t bytes=run.count*sizeof(uint16_t);
        unsigned char *dst=(unsigned char *)h->dev[1u-h->active]+run.first*sizeof(uint16_t);
        if(!checked(hipMemcpy(dst,src+run.first,bytes,HOST_TO_DEVICE),"brush run upload") ||
           !checked(hipMemcpy(h->gpu->staging,dst,bytes,2),"brush run readback") ||
           memcmp(h->gpu->staging,src+run.first,bytes)!=0) {
            fputs("BRUSH_RUN_REPAIR_FAILED\n",stderr);return 0;
        }
        st->words+=run.count;++st->runs;
    }
    return result==0 && cursor==st->required;
}
/* Mailbox resolves the exact pending token under its lock. Reconcile
 * only the private brush metadata and touched host words afterwards.
 * The producer remains sole owner, and no new stage may intervene. */
static int zbh_resolve(Zbh *h,const ZpubWrite *w,int commit) {
    ZbrState *s=&h->brush;
    int edited=s->edit.n!=0;
    if(commit ? !zpub_commit_verified(&h->pub,&s->tx,w)
              : !zpub_abort(&h->pub,&s->tx,w)) return 0;
    if(edited) {
        for(size_t j=0;j<s->edit.n;++j) {
            size_t k=s->edit.item[j].index;
            s->tx.staged.canonical[k]=s->tx.active.canonical[k];
        }
        s->debt=s->edit;
        if(commit) h->active=1u-h->active;
    }
    s->edit.n=0;s->repair.n=0;
    return 1;
}
/* The expected frame is independent CPU arithmetic prepared by caller.
 * With full_source=1 (untimed preflight) additionally read all words
 * of the selected source. Otherwise check every written interval and
 * the complete rendered output. No uncertain source is reused on error.
 */
static int zbh_step(Zbh *h,Setting next,ZtxSpace space,const ZtxEdit *raw,size_t count,
        const uint16_t *expected,size_t gap,int commit,int full_source,
        double ms_per_qpc,ZbhStats *out) {
    *out=(ZbhStats){0};
    LARGE_INTEGER a,b;
    if(!now(&a)) return 0;
    ZbrState *s=&h->brush;
    uint64_t t=count?zbr_stage(s,s->tx.revision,next.tick,next.bend,space,raw,count):
        ztx_stage_view(&s->tx,s->tx.revision,next.tick,next.bend);
    if(!t) return 0;
    unsigned slot=s->edit.n?1u-h->active:h->active;
    if(!zbh_repair(h,t,gap,out)) return 0;
    if(full_source && !zbh_source(h,slot,ztx_pending_source(&s->tx,t))) return 0;
    ZpubWrite w;
    if(!zpub_reserve(&h->pub,&s->tx,t,&w) ||
       !zbh_submit(h,slot,&s->tx.staged.map,0,w.pixels) ||
       !compare_frame(w.pixels,expected,next) ||
       !zbh_resolve(h,&w,commit) || !now(&b) || b.QuadPart<a.QuadPart) return 0;
    out->ms=(double)(b.QuadPart-a.QuadPart)*ms_per_qpc;
    return 1;
}
static void zbh_xor(uint16_t *field,const ZtxEdit *edit,size_t n) {
    for(size_t i=0;i<n;++i) field[edit[i].index]^=edit[i].mask;
}
#define ZBH_CHECK(e) do { if(!(e)) { \
    fprintf(stderr,"BRUSH_HIP_FAIL line=%d expression=%s\n",__LINE__,#e);goto done; \
    } } while(0)
static int run_brush_hip(const char *path) {
    const unsigned ticks[]={0,1,128,255,256,257,511,512,768,769,1023,1024};
    const int bends[]={-256,0,256};
    Setting settings[CASES];
    unsigned count=0;
    for(unsigned i=0;i<sizeof(ticks)/sizeof(ticks[0]);++i)
        for(unsigned j=0;j<sizeof(bends)/sizeof(bends[0]);++j)
            settings[count++]=(Setting){ticks[i],bends[j]};
    if(count!=CASES) return 1;
    const size_t gaps[]={0,32};
    Gpu gpu={0};Zbh *h=calloc(1,sizeof(*h));
    uint16_t *a=malloc(frame_bytes),*b=malloc(frame_bytes),
        *original=malloc(frame_bytes),*oracle=malloc(frame_bytes),
        *expected=malloc(frame_bytes),*initial=malloc(frame_bytes);
    ZtxEdit *large=malloc(ZBR_MAX*sizeof(*large));
    uint16_t *display[ZPUB_SLOTS]={NULL,NULL,NULL};
    void *second=NULL;
    LARGE_INTEGER hz;
    int rc=1;unsigned all_misses=0;
    ZBH_CHECK(h && a && b && original && oracle && expected && initial && large &&
              QueryPerformanceFrequency(&hz) && hz.QuadPart>0);
    double scale=1000.0/(double)hz.QuadPart;
    if(path) {ZBH_CHECK(read_reference_bmp(path,original));printf("BRUSH_BASELINE\t%s\n",path);}
    else for(size_t i=0;i<ZPT_COUNT;++i) original[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
    ZBH_CHECK(open_gpu(&gpu) && checked(hipMalloc(&second,frame_bytes),"brush spare"));
    h->gpu=&gpu;h->dev[0]=gpu.dsource;h->dev[1]=second;
    for(unsigned i=0;i<ZPUB_SLOTS;++i) {
        void *p=NULL;
        ZBH_CHECK(checked(hipHostMalloc(&p,frame_bytes,0),"brush pinned frame"));
        display[i]=(uint16_t *)p;
    }
    /* Full index preflight is independent of every brush/source. */
    for(unsigned i=0;i<CASES;++i) {
        ZptMap map;
        ZBH_CHECK(zpt_prepare(&map,settings[i].tick,settings[i].bend) &&
                  zbh_submit(h,0,&map,1,gpu.staging));
        const uint32_t *ind=(const uint32_t *)gpu.staging;
        for(size_t k=0;k<ZPT_COUNT;++k) {
            ZptPoint p=zpt_point(k),q=zpt_inverse(&map,p);
            ZBH_CHECK(ind[k]==zpt_index(q) && zpt_equal(zpt_forward(&map,q),p));
        }
    }
    puts("BRUSH_INDEX_PREFLIGHT_PASS");
    for(unsigned policy=0;policy<2;++policy) {
        const size_t gap=gaps[policy];
        memcpy(a,original,frame_bytes);memcpy(oracle,original,frame_bytes);
        ZBH_CHECK(zbr_init(&h->brush,a,b,UINT16_C(0xf800),128,256));
        h->active=0;
        for(unsigned i=0;i<2;++i)
            ZBH_CHECK(checked(hipMemcpy(h->dev[i],original,frame_bytes,HOST_TO_DEVICE),
                              "brush initial replica") && zbh_source(h,i,original));
        zpt_gather(&h->brush.tx.active.map,original,initial);
        ZBH_CHECK(zbh_submit(h,0,&h->brush.tx.active.map,0,display[0]) &&
                  compare_frame(display[0],initial,(Setting){128,256}) &&
                  zpub_init(&h->pub,display[0],display[1],display[2],128,256));
        ZpubRead held={0};
        ZBH_CHECK(zpub_acquire(&h->pub,&held));
        /* Two disjoint full-capacity aborts, repeat second then undo.
         * All preflight steps check the complete staged device source. */
        const size_t want_words[]={4096,8192,0,0};
        const size_t want_runs[]={1,2,0,0};
        ZptMap map;
        ZBH_CHECK(zpt_prepare(&map,0,256));
        for(unsigned q=0;q<4;++q) {
            for(unsigned k=0;k<ZBR_MAX;++k)
                large[k]=(ZtxEdit){(q?10000u:1000u)+k,(uint16_t)(q?2:1)};
            zbh_xor(oracle,large,ZBR_MAX);zpt_gather(&map,oracle,expected);
            ZbhStats st;
            ZBH_CHECK(zbh_step(h,(Setting){0,256},ZTX_CANONICAL,large,ZBR_MAX,
                       expected,gap,q>=2,1,scale,&st) &&
                      st.required==want_words[q] && st.words==want_words[q] && st.runs==want_runs[q]);
            if(q<2) zbh_xor(oracle,large,ZBR_MAX);
        }
        ZBH_CHECK(memcmp(oracle,original,frame_bytes)==0);
        printf("BRUSH_CAPACITY_PREFLIGHT_PASS\tgap=%zu\n",gap);
        unsigned done_frames=0,misses=0,edit_frames=0;
        unsigned long long required=0,words=0,runs=0;
        double sum=0,worst=0;
        Setting old={0,256};
        puts("gap\ttick\tbend\trevision\trequired_words\twritten_words\truns\tms\tmiss");
        for(unsigned r=0;r<REPEATS;++r) for(unsigned j=0;j<CASES;++j) {
            unsigned step=r*CASES+j;
            Setting next=settings[j];
            ZtxEdit canon[64],raw[66];
            size_t n=0;
            if(step%4u==0) {
                unsigned pair=step/8u,base=20000u+512u*pair;
                uint16_t mask=(uint16_t)(1u<<(pair%11u));
                ZBH_CHECK(zpt_prepare(&map,old.tick,old.bend));
                for(unsigned k=0;k<64;++k) {
                    unsigned idx=base+56u*(k/8u)+3u*(k%8u);
                    canon[k]=(ZtxEdit){idx,mask};
                    raw[63u-k]=(ZtxEdit){(uint32_t)zpt_index(zpt_forward(&map,zpt_point(idx))),mask};
                }
                /* Two raw displayed edits cancel before any upload. */
                raw[64]=(ZtxEdit){(uint32_t)zpt_index(zpt_forward(&map,zpt_point(base+500u))),1};
                raw[65]=raw[64];n=66;zbh_xor(oracle,canon,64);++edit_frames;
            }
            ZBH_CHECK(zpt_prepare(&map,next.tick,next.bend));
            zpt_gather(&map,oracle,expected);
            ZbhStats st;
            ZBH_CHECK(zbh_step(h,next,ZTX_DISPLAY,n?raw:NULL,n,expected,gap,1,0,scale,&st));
            old=next;++done_frames;required+=st.required;words+=st.words;runs+=st.runs;
            unsigned miss=(unsigned)(st.ms>2.50);misses+=miss;sum+=st.ms;
            if(st.ms>worst) worst=st.ms;
            printf("%zu\t%u\t%d\t%llu\t%zu\t%zu\t%zu\t%.6f\t%u\n",
                gap,next.tick,next.bend,(unsigned long long)h->brush.tx.revision,
                st.required,st.words,st.runs,st.ms,miss);
        }
        ZBH_CHECK(done_frames==CASES*REPEATS && edit_frames==216 &&
                  required==17856 && words==(policy?41936u:17856u) &&
                  runs==(policy?1721u:13761u));
        ZBH_CHECK(zfv_snapshot_ok(&held,(ZpubMeta){0,128,256},initial) &&
                  zpub_release(&h->pub,&held) && zpub_acquire(&h->pub,&held) &&
                  zfv_snapshot_ok(&held,(ZpubMeta){h->brush.tx.revision,old.tick,old.bend},expected) &&
                  zpub_release(&h->pub,&held));
        ZBH_CHECK(memcmp(oracle,original,frame_bytes)==0 &&
                  memcmp(a,original,frame_bytes)==0 && memcmp(b,original,frame_bytes)==0 &&
                  zbh_source(h,h->active,original));
        memcpy(expected,original,frame_bytes);
        zbh_xor(expected,h->brush.debt.item,h->brush.debt.n);
        ZBH_CHECK(zbh_source(h,1u-h->active,expected));
        printf("BRUSH_POLICY_PARITY_PASS\tgap=%zu\tframes=%u\trequired=%llu\twords=%llu\truns=%llu\n",
            gap,done_frames,required,words,runs);
        printf("BRUSH_POLICY_BUDGET\tgap=%zu\tmisses=%u\tmean_ms=%.6f\tmax_ms=%.6f\n",
            gap,misses,sum/done_frames,worst);
        all_misses+=misses;
    }
    puts("BRUSH_HIP_PARITY_PASS");
    if(all_misses) {puts("BRUSH_HIP_BUDGET_MISSED");rc=3;}
    else {puts("BRUSH_HIP_BUDGET_PASS (sampled headless publication only)");rc=0;}
done:
    if(gpu.stream && !checked(hipStreamSynchronize(gpu.stream),"final brush retirement"))
        return 1;
    for(unsigned i=0;i<ZPUB_SLOTS;++i)
        if(display[i] && !checked(hipHostFree(display[i]),"brush display release")) rc=1;
    if(second && !checked(hipFree(second),"brush spare release")) rc=1;
    close_gpu(&gpu);free(large);free(initial);free(expected);free(oracle);
    free(original);free(b);free(a);free(h);
    return rc;
}
#undef ZBH_CHECK
#endif
