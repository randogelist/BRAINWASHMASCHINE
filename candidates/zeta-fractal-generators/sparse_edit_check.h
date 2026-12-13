/* zeta-sparse-edit-v1: one-word transactional resident source repair.
 * Includes after fast_view_check.h in the isolated native HIP harness.
 * Two host banks are mirrored whenever idle; the active device source
 * is current and the spare differs at at most one known location.
 * This private single-owner protocol must not mix with ordinary staging.
 */
#ifndef ZETA_SPARSE_EDIT_CHECK_H
#define ZETA_SPARSE_EDIT_CHECK_H

enum { ZSM_NONE=ZPT_COUNT, ZSM_DTOH=2 };
typedef struct {
    ZtxState tx;
    Gpu *gpu;
    void *device[2];
    unsigned active;
    size_t debt;
    uint16_t debt_value;
} Zsm;

/* Preconditions: no pending operation and mirrored host fields.
 * Reuse the existing revision validator and map preparation, then
 * select the ordinary bank-swap commit for a single staged word.
 */
static uint64_t zsm_stage_edit(Zsm *s,uint64_t base,Setting next,
        size_t display_index,uint16_t mask,size_t *canonical) {
    size_t k;
    if(!canonical || !mask || (mask&s->tx.active.protected_mask) ||
       !zctl_locate(&s->tx.active,display_index,&k) ||
       s->tx.staged.canonical[k]!=s->tx.active.canonical[k]) return 0;
    uint64_t t=ztx_stage_view(&s->tx,base,next.tick,next.bend);
    if(!t) return 0;
    s->tx.staged.canonical[k]^=mask;
    s->tx.view_only=0;
    *canonical=k;
    return t;
}
/* Write an absolute word, never an XOR on unverified device memory.
 * The synchronous two-byte readback is part of the measured edit path.
 * Any actual device error terminates the owning check without reuse.
 */
static int zsm_word(Zsm *s,unsigned slot,size_t k,uint16_t value) {
    unsigned char *address=(unsigned char *)s->device[slot]+k*sizeof(uint16_t);
    uint16_t got=0;
    if(!checked(hipMemcpy(address,&value,sizeof(value),HOST_TO_DEVICE),"sparse word upload") ||
       !checked(hipMemcpy(&got,address,sizeof(got),ZSM_DTOH),"sparse word readback")) return 0;
    if(got!=value) {fputs("SPARSE_WORD_MISMATCH\n",stderr);return 0;}
    return 1;
}
/* Repair the exact prior debt, then apply the new staged word.
 * If the positions coincide, compare with the retained spare value.
 * The old active source is untouched throughout staging.
 */
static int zsm_prepare_spare(Zsm *s,uint64_t token,size_t k,unsigned *writes) {
    if(!token || s->tx.pending!=token || s->tx.view_only || k>=ZPT_COUNT) return 0;
    unsigned slot=1u-s->active;
    const uint16_t *old=s->tx.active.canonical,*next=ztx_pending_source(&s->tx,token);
    *writes=0;
    if(!next || old[k]==next[k]) return 0;
    if(s->debt!=ZSM_NONE && s->debt!=k) {
        if(s->debt>=ZPT_COUNT || s->debt_value==old[s->debt] ||
           !zsm_word(s,slot,s->debt,old[s->debt])) return 0;
        ++*writes;
    }
    uint16_t present=s->debt==k?s->debt_value:old[k];
    if(present!=next[k]) {
        if(!zsm_word(s,slot,k,next[k])) return 0;
        ++*writes;
    }
    return 1;
}
static int zsm_submit(Zsm *s,unsigned slot,const ZptMap *map,int probe,void *target) {
    Gpu view=*s->gpu;
    view.dsource=s->device[slot];
    return zfv_submit(&view,map,probe,target);
}
static int zsm_verify_device(Zsm *s,unsigned slot,const uint16_t *expected) {
    Gpu view=*s->gpu;
    view.dsource=s->device[slot];
    return zfv_source_ok(&view,expected);
}
/* Called immediately after verified publication of an edit.
 * The ordinary transaction commit has swapped the host banks. Restore
 * the old host bank at the edited site only; retain one device debt.
 */
static void zsm_finish_edit(Zsm *s,size_t k) {
    uint16_t old=s->tx.staged.canonical[k];
    s->tx.staged.canonical[k]=s->tx.active.canonical[k];
    s->active=1u-s->active;
    s->debt=k;s->debt_value=old;
}
/* Abort only after all spare writes and frame operations retire.
 * The known spare now contains the attempted edit, not a new revision.
 */
static int zsm_abort_edit(Zsm *s,uint64_t token,size_t k) {
    if(!token || s->tx.pending!=token || s->tx.view_only || k>=ZPT_COUNT) return 0;
    uint16_t attempted=s->tx.staged.canonical[k];
    if(!ztx_abort(&s->tx,token)) return 0;
    s->tx.staged.canonical[k]=s->tx.active.canonical[k];
    s->debt=k;s->debt_value=attempted;
    return 1;
}
#define ZSM_CHECK(expr) do { if(!(expr)) { \
    fprintf(stderr,"SPARSE_EDIT_FAIL line=%d expression=%s\n",__LINE__,#expr); \
    goto done; } } while(0)

static int run_sparse_edit(const char *path) {
    const unsigned ticks[]={0,1,128,255,256,257,511,512,768,769,1023,1024};
    const int bends[]={-256,0,256};
    Setting settings[CASES];
    unsigned n=0;
    for(unsigned j=0;j<sizeof(ticks)/sizeof(ticks[0]);++j)
        for(unsigned b=0;b<sizeof(bends)/sizeof(bends[0]);++b)
            settings[n++]=(Setting){ticks[j],bends[b]};
    if(n!=CASES) return 1;
    const unsigned total_expected=CASES*REPEATS;
    Gpu g={0};Zsm s={0};Zpub pub;ZpubRead held={0};
    uint16_t *display[ZPUB_SLOTS]={NULL,NULL,NULL};
    uint16_t *a=malloc(frame_bytes),*b=malloc(frame_bytes),
        *original=malloc(frame_bytes),*oracle=malloc(frame_bytes),
        *expected=malloc(frame_bytes),*initial_frame=malloc(frame_bytes);
    void *second=NULL;
    LARGE_INTEGER hz;
    int rc=1;
    ZSM_CHECK(a && b && original && oracle && expected && initial_frame &&
              QueryPerformanceFrequency(&hz) && hz.QuadPart>0);
    if(path) {
        ZSM_CHECK(read_reference_bmp(path,a));
        printf("SPARSE_EDIT_BASELINE\t%s\n",path);
    } else {
        for(size_t i=0;i<ZPT_COUNT;++i) a[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
        puts("SPARSE_EDIT_BASELINE\tpatterned RGB565 field");
    }
    memcpy(b,a,frame_bytes);memcpy(original,a,frame_bytes);memcpy(oracle,a,frame_bytes);
    ZSM_CHECK(ztx_init(&s.tx,a,b,UINT16_C(0xf800),128,256));
    s.gpu=&g;s.debt=ZSM_NONE;
    ZSM_CHECK(open_gpu(&g) && checked(hipMalloc(&second,frame_bytes),"sparse spare source"));
    s.device[0]=g.dsource;s.device[1]=second;
    for(unsigned j=0;j<ZPUB_SLOTS;++j) {
        void *bank=NULL;
        ZSM_CHECK(checked(hipHostMalloc(&bank,frame_bytes,0),"sparse pinned display bank"));
        display[j]=(uint16_t *)bank;
    }
    for(unsigned j=0;j<2;++j)
        ZSM_CHECK(checked(hipMemcpy(s.device[j],original,frame_bytes,HOST_TO_DEVICE),
                          "initial source replica") && zsm_verify_device(&s,j,original));

    /* Full index preflight on the unchanged fused kernel at all sampled
     * settings. Check the original CPU inverse and its forward relation.
     */
    for(unsigned j=0;j<CASES;++j) {
        ZptMap m;
        ZSM_CHECK(zpt_prepare(&m,settings[j].tick,settings[j].bend) &&
                  zsm_submit(&s,0,&m,1,g.staging));
        const uint32_t *ind=(const uint32_t *)g.staging;
        for(size_t i=0;i<ZPT_COUNT;++i) {
            ZptPoint p=zpt_point(i),q=zpt_inverse(&m,p);
            size_t k=zpt_index(q);
            ZSM_CHECK(k<ZPT_COUNT && ind[i]==k && zpt_equal(zpt_forward(&m,q),p));
        }
    }
    zpt_gather(&s.tx.active.map,original,initial_frame);
    ZSM_CHECK(zsm_submit(&s,0,&s.tx.active.map,0,display[0]) &&
              compare_frame(display[0],initial_frame,(Setting){128,256}) &&
              zpub_init(&pub,display[0],display[1],display[2],128,256) &&
              zpub_acquire(&pub,&held));
    const size_t first=zpt_index((ZptPoint){-540,-540});
    size_t k=ZSM_NONE;
    unsigned writes=0;
    /* Exercise an old-setting display fixture, abort, and known debt
     * at the first site. A second same-site edit is rejected if protected.
     */
    size_t p=zpt_index((ZptPoint){30,-494});
    ZSM_CHECK(!zsm_stage_edit(&s,0,(Setting){0,0},p,UINT16_C(0x8000),&k));
    uint64_t t=zsm_stage_edit(&s,0,(Setting){0,0},p,1,&k);
    ZSM_CHECK(t==1 && k==first && zsm_prepare_spare(&s,t,k,&writes) && writes==1);
    ZptMap m;
    ZSM_CHECK(zpt_prepare(&m,0,0));
    oracle[k]^=1;zpt_gather(&m,oracle,expected);oracle[k]^=1;
    ZSM_CHECK(zsm_submit(&s,1,&s.tx.staged.map,0,display[1]) &&
              compare_frame(display[1],expected,(Setting){0,0}) &&
              zsm_abort_edit(&s,t,k) && !ztx_commit(&s.tx,t) &&
              s.tx.revision==0 && s.debt==first &&
              memcmp(a,original,frame_bytes)==0 && memcmp(b,original,frame_bytes)==0 &&
              zfv_snapshot_ok(&held,(ZpubMeta){0,128,256},initial_frame));
    puts("SPARSE_ABORT_DEBT_PASS");

    unsigned done_frames=0,edit_frames=0,view_frames=0,misses=0;
    unsigned zero_edits=0,one_edits=0,two_edits=0;
    unsigned long long bytes=0;
    double sum=0,worst=0,ms_per_qpc=1000.0/(double)hz.QuadPart;
    puts("tick\tbend\trevision\tkind\tcanonical_upload_bytes\tverified_publication_ms\tdeadline_miss");
    for(unsigned r=0;r<REPEATS;++r) for(unsigned j=0;j<CASES;++j) {
        Setting next=settings[j];
        unsigned step=r*CASES+j;
        int edit=(step%4u)==0;
        size_t want=ZSM_NONE,location=0;
        uint16_t mask=0;
        /* Independent canonical schedule: each edit is undone by its
         * paired later edit, with three intervening view changes. */
        if(edit) {
            unsigned ordinal=step/4u,pair=ordinal/2u;
            want=(first+1u+(size_t)pair*104729u)%ZPT_COUNT;
            mask=(uint16_t)(1u<<(pair%11u));
            location=zpt_index(zpt_forward(&s.tx.active.map,zpt_point(want)));
            oracle[want]^=mask;
        }
        ZSM_CHECK(zpt_prepare(&m,next.tick,next.bend));
        zpt_gather(&m,oracle,expected); /* independent reference outside timing */
        LARGE_INTEGER start,end;
        ZpubWrite w;
        writes=0;k=ZSM_NONE;
        ZSM_CHECK(now(&start));
        if(edit) {
            t=zsm_stage_edit(&s,s.tx.revision,next,location,mask,&k);
            ZSM_CHECK(t && k==want && zsm_prepare_spare(&s,t,k,&writes) && writes<=2);
        } else {
            t=ztx_stage_view(&s.tx,s.tx.revision,next.tick,next.bend);
            ZSM_CHECK(t && ztx_pending_source(&s.tx,t)==s.tx.active.canonical);
        }
        unsigned slot=edit?1u-s.active:s.active;
        ZSM_CHECK(zpub_reserve(&pub,&s.tx,t,&w) &&
                  zsm_submit(&s,slot,&s.tx.staged.map,0,w.pixels) &&
                  compare_frame(w.pixels,expected,next) &&
                  zpub_commit_verified(&pub,&s.tx,&w));
        if(edit) zsm_finish_edit(&s,k);
        ZSM_CHECK(now(&end) && end.QuadPart>=start.QuadPart);
        double ms=(double)(end.QuadPart-start.QuadPart)*ms_per_qpc;
        unsigned miss=(unsigned)(ms>2.50);
        ++done_frames;misses+=miss;sum+=ms;if(ms>worst) worst=ms;
        if(edit) {
            ++edit_frames;bytes+=2u*writes;
            if(writes==0) ++zero_edits;else if(writes==1) ++one_edits;else ++two_edits;
        } else {++view_frames;ZSM_CHECK(writes==0);}
        printf("%u\t%d\t%llu\t%s\t%u\t%.6f\t%u\n",next.tick,next.bend,
               (unsigned long long)s.tx.revision,edit?"edit":"view",2u*writes,ms,miss);
        ZSM_CHECK(!s.tx.pending && !s.tx.view_only &&
                  s.tx.active.canonical[(edit?k:0)]==oracle[(edit?k:0)]);
    }
    ZSM_CHECK(done_frames==total_expected && edit_frames==216 && view_frames==648 &&
              zero_edits==108 && one_edits==0 && two_edits==108 && bytes==432);
    ZSM_CHECK(zfv_snapshot_ok(&held,(ZpubMeta){0,128,256},initial_frame) &&
              zpub_release(&pub,&held) && zpub_acquire(&pub,&held) &&
              zfv_snapshot_ok(&held,
                (ZpubMeta){s.tx.revision,settings[CASES-1].tick,settings[CASES-1].bend},expected) &&
              zpub_release(&pub,&held));
    ZSM_CHECK(memcmp(oracle,original,frame_bytes)==0 &&
              memcmp(a,original,frame_bytes)==0 && memcmp(b,original,frame_bytes)==0 &&
              zsm_verify_device(&s,s.active,original));
    memcpy(expected,original,frame_bytes);
    ZSM_CHECK(s.debt<ZPT_COUNT && s.debt_value!=original[s.debt]);
    expected[s.debt]=s.debt_value;
    ZSM_CHECK(zsm_verify_device(&s,1u-s.active,expected));
    /* Explicit final repair is outside the sweep; never hide its bytes. */
    ZSM_CHECK(zsm_word(&s,1u-s.active,s.debt,original[s.debt]) &&
              zsm_verify_device(&s,1u-s.active,original));
    printf("SPARSE_EDIT_PARITY_PASS\tframes=%u\tedits=%u\tviews=%u\twords=%llu\n",
           done_frames,edit_frames,view_frames,(unsigned long long)done_frames*ZPT_COUNT);
    printf("SPARSE_EDIT_UPLOAD\tbytes=%llu\tzero=%u\tone=%u\ttwo=%u\tfinal_repair_bytes=2\n",
           bytes,zero_edits,one_edits,two_edits);
    printf("SPARSE_EDIT_BUDGET\tframes=%u\tmisses=%u\tmean_ms=%.6f\tmax_ms=%.6f\n",
           done_frames,misses,sum/done_frames,worst);
    if(misses) {puts("SPARSE_EDIT_BUDGET_MISSED");rc=3;}
    else {puts("SPARSE_EDIT_BUDGET_PASS (sampled headless mixed publication)");rc=0;}
done:
    if(g.stream && !checked(hipStreamSynchronize(g.stream),"final sparse retirement")) {
        fputs("Unretired resources left to process teardown\n",stderr);return 1;
    }
    for(unsigned j=0;j<ZPUB_SLOTS;++j)
        if(display[j] && !checked(hipHostFree(display[j]),"sparse display release")) rc=1;
    if(second && !checked(hipFree(second),"sparse source release")) rc=1;
    close_gpu(&g);
    free(initial_frame);free(expected);free(oracle);free(original);free(b);free(a);
    return rc;
}
#undef ZSM_CHECK
#endif
