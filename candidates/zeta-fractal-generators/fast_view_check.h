/* zeta-fast-view-v1: isolated resident-source publication work check.
 * Included after the existing native HIP and publication helpers.
 * Only view changes are admitted. Every timed frame is compared against
 * a precomputed independent CPU image before publication. No UI, edits,
 * full-source revalidation per step, or production performance claim.
 */
#ifndef ZETA_FAST_VIEW_CHECK_H
#define ZETA_FAST_VIEW_CHECK_H

/* The staged control map is prepared once. Pack its already-rounded
 * integer tables without calling zpt_prepare a second time.
 * The output destination is a pinned host buffer, never a leased bank.
 */
static int zfv_submit(Gpu *g,const ZptMap *m,int probe,void *target) {
    unsigned q=m->quarter;
    int16_t *table=(int16_t *)g->htable;
    for(unsigned i=0;i<ZPT_SIDE;++i) {
        table[i]=(int16_t)(m->quadratic[i]-(q?0:m->horizontal[i]));
        table[ZPT_SIDE+i]=m->horizontal[i];
        table[2*ZPT_SIDE+i]=m->vertical[i];
        table[3*ZPT_SIDE+i]=(int16_t)(m->horizontal[i]+m->quadratic[i]);
    }
    if(!checked(hipMemcpyAsync(g->dtable,g->htable,table_bytes,HOST_TO_DEVICE,g->stream),
            "view table upload")) return 0;
    void *index_args[]={&g->dtable,&q,&g->doutput};
    void *gather_args[]={&g->dtable,&q,&g->dsource,&g->doutput};
    unsigned global=(ZPT_COUNT+BLOCK-1u)/BLOCK*BLOCK;
    if(!checked(hipExtModuleLaunchKernel(probe?g->index_kernel:g->gather_kernel,
            global,1,1,BLOCK,1,1,0,g->stream,probe?index_args:gather_args,
            NULL,NULL,NULL,0),"view kernel launch")) return 0;
    if(!checked(hipMemcpyDtoHAsync(target,g->doutput,probe?index_bytes:frame_bytes,
            g->stream),"view direct pinned readback")) return 0;
    return checked(hipStreamSynchronize(g->stream),"view completion fence");
}
static int zfv_source_ok(Gpu *g,const uint16_t *src) {
    if(!checked(hipMemcpyDtoHAsync(g->staging,g->dsource,frame_bytes,g->stream),
                "resident source readback") ||
       !checked(hipStreamSynchronize(g->stream),"resident source fence")) return 0;
    if(memcmp(g->staging,src,frame_bytes)!=0) {
        fputs("RESIDENT_SOURCE_MISMATCH\n",stderr);return 0;
    }
    return 1;
}
static int zfv_snapshot_ok(const ZpubRead *r,ZpubMeta m,const uint16_t *ref) {
    return zpub_meta_equal(r->meta,m) && memcmp(r->pixels,ref,frame_bytes)==0;
}
#define ZFV_CHECK(expr) do { if(!(expr)) { \
    fprintf(stderr,"FAST_VIEW_FAIL line=%d expression=%s\n",__LINE__,#expr); \
    goto done; } } while(0)

static int run_fast_view(const char *path) {
    const unsigned ticks[]={0,1,128,255,256,257,511,512,768,769,1023,1024};
    const int bends[]={-256,0,256};
    Setting settings[CASES];
    unsigned n=0;
    for(unsigned j=0;j<sizeof(ticks)/sizeof(ticks[0]);++j)
        for(unsigned b=0;b<sizeof(bends)/sizeof(bends[0]);++b)
            settings[n++]=(Setting){ticks[j],bends[b]};
    if(n!=CASES) return 1;
    const unsigned total_expected=CASES*REPEATS;
    Gpu g={0};ZtxState tx={0};Zpub pub;
    ZpubRead held={0};ZpubMeta held_meta={0,0,256};
    uint16_t *display[ZPUB_SLOTS]={NULL,NULL,NULL};
    uint16_t *src=malloc(frame_bytes),*scratch=malloc(frame_bytes);
    uint16_t *original=malloc(frame_bytes),*expected=malloc(CASES*frame_bytes);
    const uint16_t *held_ref=NULL;
    LARGE_INTEGER hz;
    int rc=1;
    ZFV_CHECK(src && scratch && original && expected &&
              QueryPerformanceFrequency(&hz) && hz.QuadPart>0);
    if(path) {
        ZFV_CHECK(read_reference_bmp(path,src));
        printf("FAST_VIEW_BASELINE\t%s\n",path);
    } else {
        for(size_t i=0;i<ZPT_COUNT;++i) src[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
        puts("FAST_VIEW_BASELINE\tpatterned RGB565 field");
    }
    memcpy(original,src,frame_bytes);
    for(size_t i=0;i<ZPT_COUNT;++i) scratch[i]=UINT16_C(0xa55a);
    ZFV_CHECK(ztx_init(&tx,src,scratch,UINT16_C(0xf800),0,256));
    ZFV_CHECK(open_gpu(&g));
    for(unsigned j=0;j<ZPUB_SLOTS;++j) {
        void *bank=NULL;
        ZFV_CHECK(checked(hipHostMalloc(&bank,frame_bytes,0),"pinned publication bank"));
        display[j]=(uint16_t *)bank;
    }
    ZFV_CHECK(checked(hipMemcpy(g.dsource,src,frame_bytes,HOST_TO_DEVICE),
                      "one-time resident source upload") && zfv_source_ok(&g,original));

    /* Full index parity uses the actual fast submission path. Expected
     * words are computed from the original CPU inverse, never GPU data.
     * All this preparation is deliberately outside measured frames.
     */
    for(unsigned j=0;j<CASES;++j) {
        ZptMap map;Setting s=settings[j];
        uint16_t *ref=expected+(size_t)j*ZPT_COUNT;
        ZFV_CHECK(zpt_prepare(&map,s.tick,s.bend) &&
                  zfv_submit(&g,&map,1,g.staging));
        const uint32_t *indices=(const uint32_t *)g.staging;
        for(size_t i=0;i<ZPT_COUNT;++i) {
            ZptPoint p=zpt_point(i),q=zpt_inverse(&map,p);
            size_t k=zpt_index(q);
            if(k>=ZPT_COUNT || indices[i]!=k || !zpt_equal(zpt_forward(&map,q),p)) {
                fprintf(stderr,"FAST_VIEW_INDEX_MISMATCH case=%u index=%zu\n",j,i);
                goto done;
            }
            ref[i]=original[k];
        }
        ZFV_CHECK(zfv_submit(&g,&map,0,display[0]) &&
                  compare_frame(display[0],ref,s));
    }
    printf("FAST_VIEW_INDEX_PARITY_PASS\tcases=%u\tpositions=%u\n",
           (unsigned)CASES,(unsigned)(CASES*ZPT_COUNT));

    /* View-only abort, pending CPU source and zero-dirty contract.
     * Scratch still contains its sentinel, not a copied canonical image.
     */
    uint64_t aborted=ztx_stage_view(&tx,0,settings[0].tick,settings[0].bend);
    size_t cursor=0;ZtxRun run;
    ZFV_CHECK(aborted==1 && ztx_pending_source(&tx,aborted)==src &&
              ztx_dirty_next(&tx,aborted,&cursor,&run)==0 && cursor==ZPT_COUNT &&
              ztx_pending_frame(&tx,aborted,display[0]) &&
              compare_frame(display[0],expected,settings[0]) &&
              ztx_abort(&tx,aborted) && !ztx_commit(&tx,aborted));
    ZFV_CHECK(tx.revision==0 && tx.active.canonical==src && tx.staged.canonical==scratch &&
              memcmp(src,original,frame_bytes)==0);
    for(size_t i=0;i<ZPT_COUNT;++i) ZFV_CHECK(scratch[i]==UINT16_C(0xa55a));

    /* The initial publication is a verified neutral image. */
    ZFV_CHECK(zfv_submit(&g,&tx.active.map,0,display[0]) &&
              compare_frame(display[0],original,(Setting){0,256}) &&
              zpub_init(&pub,display[0],display[1],display[2],0,256) &&
              zpub_acquire(&pub,&held));
    held_ref=original;
    ZFV_CHECK(zfv_snapshot_ok(&held,held_meta,held_ref));

    double sum=0,worst=0,ms_per_qpc=1000.0/(double)hz.QuadPart;
    unsigned completed=0,misses=0;
    puts("tick\tbend\trepeat\trevision\tverified_publication_ms\tdeadline_miss");
    for(unsigned r=0;r<REPEATS;++r) for(unsigned j=0;j<CASES;++j) {
        Setting s=settings[j];
        const uint16_t *ref=expected+(size_t)j*ZPT_COUNT;
        LARGE_INTEGER a,b;
        ZpubWrite w;
        ZFV_CHECK(now(&a));
        uint64_t token=ztx_stage_view(&tx,tx.revision,s.tick,s.bend);
        ZFV_CHECK(token && ztx_pending_source(&tx,token)==src &&
                  zpub_reserve(&pub,&tx,token,&w));
        /* Read directly into the reserved pinned display bank. The
         * stream fence retires its device writer before the comparison
         * and the revision-bound publication. There is no host copy.
         */
        ZFV_CHECK(zfv_submit(&g,&tx.staged.map,0,w.pixels) &&
                  compare_frame(w.pixels,ref,s) &&
                  zpub_commit_verified(&pub,&tx,&w) &&
                  now(&b) && b.QuadPart>=a.QuadPart);
        double ms=(double)(b.QuadPart-a.QuadPart)*ms_per_qpc;
        unsigned miss=(unsigned)(ms>2.50);
        ++completed;misses+=miss;sum+=ms;if(ms>worst) worst=ms;
        printf("%u\t%d\t%u\t%llu\t%.6f\t%u\n",s.tick,s.bend,r,
               (unsigned long long)tx.revision,ms,miss);
        ZFV_CHECK(tx.active.canonical==src && tx.staged.canonical==scratch &&
                  !tx.pending && !tx.view_only);
        /* Retain an old snapshot across hundreds of commits; replace
         * the lease halfway outside the measured interval. */
        if(completed==total_expected/2) {
            ZFV_CHECK(zfv_snapshot_ok(&held,held_meta,held_ref) &&
                      zpub_release(&pub,&held) && zpub_acquire(&pub,&held));
            held_meta=(ZpubMeta){tx.revision,s.tick,s.bend};
            held_ref=ref;
            ZFV_CHECK(zfv_snapshot_ok(&held,held_meta,held_ref));
        }
    }
    ZFV_CHECK(completed==total_expected && zfv_snapshot_ok(&held,held_meta,held_ref) &&
              zpub_release(&pub,&held) && zpub_acquire(&pub,&held));
    ZFV_CHECK(zfv_snapshot_ok(&held,
        (ZpubMeta){tx.revision,settings[CASES-1].tick,settings[CASES-1].bend},
        expected+(size_t)(CASES-1)*ZPT_COUNT) && zpub_release(&pub,&held));
    ZFV_CHECK(memcmp(src,original,frame_bytes)==0 && zfv_source_ok(&g,original));
    for(size_t i=0;i<ZPT_COUNT;++i) ZFV_CHECK(scratch[i]==UINT16_C(0xa55a));

    /* An explicit edit still uses the original copy-and-edit path.
     * Check it after the view sweep; do not commit or send it to HIP.
     */
    ZtxEdit edit={0,1};
    uint64_t e=ztx_stage(&tx,tx.revision,0,256,ZTX_CANONICAL,&edit,1);
    ZFV_CHECK(e && !tx.view_only && ztx_pending_source(&tx,e)==scratch);
    for(size_t i=0;i<ZPT_COUNT;++i)
        ZFV_CHECK(scratch[i]==(uint16_t)(original[i]^(i==0?1u:0u)));
    ZFV_CHECK(ztx_abort(&tx,e) && memcmp(src,original,frame_bytes)==0);

    printf("FAST_VIEW_PARITY_PASS\tframes=%u\twords=%llu\n",completed,
           (unsigned long long)completed*ZPT_COUNT);
    printf("FAST_VIEW_BUDGET\tframes=%u\tmisses=%u\tmean_ms=%.6f\tmax_ms=%.6f\n",
           completed,misses,sum/completed,worst);
    puts("FAST_VIEW_SOURCE_WRITES_DURING_SWEEP=0; CANONICAL_COPY_BYTES_DURING_SWEEP=0");
    if(misses) {puts("FAST_VIEW_BUDGET_MISSED");rc=3;}
    else {puts("FAST_VIEW_BUDGET_PASS (headless verified publication only)");rc=0;}
done:
    /* Do not release potentially in-flight pinned banks on a failed
     * completion fence. Stop the process with a failure; no retry. */
    if(g.stream && !checked(hipStreamSynchronize(g.stream),"final view retirement")) {
        fputs("Unretired device resources left to process teardown\n",stderr);
        return 1;
    }
    for(unsigned j=0;j<ZPUB_SLOTS;++j)
        if(display[j] && !checked(hipHostFree(display[j]),"publication bank release")) rc=1;
    close_gpu(&g);
    free(expected);free(original);free(scratch);free(src);
    return rc;
}
#undef ZFV_CHECK
#endif
