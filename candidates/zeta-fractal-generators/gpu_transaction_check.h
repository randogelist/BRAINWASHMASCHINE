/* Isolated synchronous GPU transaction work check.
 * Included by pixel_hip_bench.c after its native HIP helper definitions.
 * Two device source slots, independently verified host shadows, no UI.
 * Any actual HIP error terminates this work check; no slot is reused.
 */
#ifndef ZETA_GPU_TRANSACTION_CHECK_H
#define ZETA_GPU_TRANSACTION_CHECK_H
#include "zeta_publication.h"

typedef struct {
    void *device;
    uint16_t *shadow;
    uint64_t token;
    int valid, frame_ready;
} ZgtSlot;

typedef struct {
    Gpu *gpu;
    ZgtSlot slots[2];
    unsigned active, receipt_slot;
    uint64_t receipt_token;
    Zpub *publication;
    ZtxState tx;
    uint16_t *expected;
} ZgtCheck;

typedef struct { size_t words,runs; } ZgtUpload;

/* Synchronous upload, then a separate readback must confirm the new
 * contents before the shadow becomes valid. Never use an old revision
 * tag as a substitute for the actual verified shadow.
 */
static int zgt_upload(ZgtCheck *c,unsigned slot,const uint16_t *target,
        ZgtUpload *stats) {
    ZgtSlot *b=&c->slots[slot];
    const int known=b->valid;
    c->receipt_slot=2;
    b->valid=0;b->frame_ready=0;
    *stats=(ZgtUpload){0,0};
    if(!known) {
        if(!checked(hipMemcpy(b->device,target,frame_bytes,HOST_TO_DEVICE),
                "transaction full source upload")) return 0;
        stats->words=ZPT_COUNT;stats->runs=1;
    } else {
        size_t i=0;
        while(i<ZPT_COUNT) {
            while(i<ZPT_COUNT && b->shadow[i]==target[i]) ++i;
            if(i==ZPT_COUNT) break;
            size_t first=i;
            while(i<ZPT_COUNT && b->shadow[i]!=target[i]) ++i;
            size_t len=i-first;
            if(!checked(hipMemcpy((unsigned char *)b->device+first*sizeof(uint16_t),
                    target+first,len*sizeof(uint16_t),HOST_TO_DEVICE),
                    "transaction changed-run upload")) return 0;
            stats->words+=len;++stats->runs;
        }
    }
    return 1;
}
static int zgt_read_source(ZgtCheck *c,unsigned slot) {
    return checked(hipMemcpyDtoHAsync(c->gpu->staging,c->slots[slot].device,
                frame_bytes,c->gpu->stream),"transaction source readback") &&
        checked(hipStreamSynchronize(c->gpu->stream),"transaction source fence");
}
/* Return 1=verified, 0=content mismatch, -1=runtime error. */
static int zgt_verify_source(ZgtCheck *c,unsigned slot,
        const uint16_t *target,uint64_t token) {
    ZgtSlot *b=&c->slots[slot];
    c->receipt_slot=2;
    b->valid=0;b->frame_ready=0;
    if(!zgt_read_source(c,slot)) return -1;
    if(memcmp(c->gpu->staging,target,frame_bytes)!=0) return 0;
    memcpy(b->shadow,target,frame_bytes);
    b->token=token;b->valid=1;
    return 1;
}
/* Full inverse-index parity, then full output parity.
 * A local descriptor borrows the shared stream/table/output resources
 * and selects the specified device source. No ownership is transferred.
 */
static int zgt_frame(ZgtCheck *c,unsigned slot,const ZctlState *state) {
    ZgtSlot *b=&c->slots[slot];
    c->receipt_slot=2;
    b->frame_ready=0;
    /* Bind the verification to exactly the active or pending descriptor;
     * identical source words do not imply identical control settings. */
    const ZctlState *bound=slot==c->active?&c->tx.active:&c->tx.staged;
    uint64_t token=slot==c->active?c->tx.revision:c->tx.pending;
    if(state!=bound || (slot!=c->active && (!token || c->tx.view_only)) || b->token!=token ||
        !b->valid || memcmp(b->shadow,state->canonical,frame_bytes)!=0) return 0;
    Gpu view=*c->gpu;
    view.dsource=c->slots[slot].device;
    Setting setting={state->tick,state->bend};
    if(!submit(&view,setting,1)) return 0;
    const uint32_t *ind=(const uint32_t *)view.staging;
    for(size_t i=0;i<ZPT_COUNT;++i) {
        size_t want=zpt_index(zpt_inverse(&state->map,zpt_point(i)));
        if(want>=ZPT_COUNT || ind[i]!=want) {
            fprintf(stderr,"TRANSACTION_INDEX_MISMATCH index=%zu\n",i);return 0;
        }
    }
    if(!zctl_render(state,c->expected) || !submit(&view,setting,0) ||
        !compare_frame((const uint16_t *)view.staging,c->expected,setting)) return 0;
    b->frame_ready=1;
    c->receipt_slot=slot;c->receipt_token=token;
    return 1;
}
static int zgt_active_ok(ZgtCheck *c) {
    ZgtSlot *b=&c->slots[c->active];
    return b->valid && b->token==c->tx.revision &&
        zgt_verify_source(c,c->active,c->tx.active.canonical,c->tx.revision)==1 &&
        zgt_frame(c,c->active,&c->tx.active);
}
static int zgt_stage_check(ZgtCheck *c,uint64_t token,unsigned *slot,
        ZgtUpload *stats) {
    if(!token || c->tx.pending!=token || c->tx.view_only) return 0;
    *slot=1u-c->active;
    return zgt_upload(c,*slot,c->tx.staged.canonical,stats);
}
static int zgt_commit_checked(ZgtCheck *c,unsigned slot,uint64_t token) {
    if(slot!=1u-c->active || !token || token!=c->tx.pending ||
        !c->slots[slot].valid || !c->slots[slot].frame_ready ||
        c->slots[slot].token!=token || c->receipt_slot!=slot ||
        c->receipt_token!=token) return 0;
    /* Staging still holds this exact verified frame; any intervening
     * source transfer or frame attempt invalidates its receipt.
     * All device work has retired on the sole stream.
     */
    if(c->publication) {
        ZpubWrite w;
        if(!zpub_reserve(c->publication,&c->tx,token,&w)) return 0;
        memcpy(w.pixels,c->gpu->staging,frame_bytes);
        if(memcmp(w.pixels,c->expected,frame_bytes)!=0 ||
           !zpub_commit_verified(c->publication,&c->tx,&w)) return 0;
    } else if(!ztx_commit(&c->tx,token)) return 0;
    c->active=slot;c->receipt_slot=2;
    return 1;
}
#define ZGT_CHECK(e) do { if(!(e)) { \
    fprintf(stderr,"GPU_TRANSACTION_FAIL line=%d expression=%s\n",__LINE__,#e); \
    goto done; } } while(0)

/* Independent display snapshot reconstruction for the known fixture. */
static int zgt_snapshot_ok(const ZpubRead *r,uint64_t rev,unsigned tick,int bend,
        size_t changed,uint16_t mask) {
    ZptMap map;
    if(!zpub_meta_equal(r->meta,(ZpubMeta){rev,tick,bend}) ||
       !zpt_prepare(&map,tick,bend)) return 0;
    for(size_t i=0;i<ZPT_COUNT;++i) {
        size_t k=zpt_index(zpt_inverse(&map,zpt_point(i)));
        uint16_t want=(uint16_t)(k*40503u+17u*(k/ZPT_SIDE));
        if(k==changed) want^=mask;
        if(r->pixels[i]!=want) {
            fprintf(stderr,"GPU_SNAPSHOT_MISMATCH revision=%llu index=%zu\n",
                (unsigned long long)rev,i);return 0;
        }
    }
    return 1;
}
static int run_gpu_transactions(int publication) {
    Gpu gpu={0};ZgtCheck c={0};
    uint16_t *bank0=NULL,*bank1=NULL,*shadow0=NULL,*shadow1=NULL,*expected=NULL;
    void *second=NULL;
    uint16_t *display[ZPUB_SLOTS]={NULL,NULL,NULL};
    Zpub pub;ZpubRead held={0},mid={0},last={0};
    int rc=1;
    unsigned slot=0;
    ZgtUpload st;
    uint64_t t;
    bank0=malloc(frame_bytes);bank1=malloc(frame_bytes);
    shadow0=malloc(frame_bytes);shadow1=malloc(frame_bytes);expected=malloc(frame_bytes);
    ZGT_CHECK(bank0 && bank1 && shadow0 && shadow1 && expected);
    for(size_t i=0;i<ZPT_COUNT;++i) bank0[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
    ZGT_CHECK(ztx_init(&c.tx,bank0,bank1,UINT16_C(0xf800),128,256));
    ZGT_CHECK(open_gpu(&gpu));
    ZGT_CHECK(checked(hipMalloc(&second,frame_bytes),"second transaction source slot"));
    c.gpu=&gpu;c.expected=expected;c.receipt_slot=2;
    c.slots[0]=(ZgtSlot){gpu.dsource,shadow0,0,0,0};
    c.slots[1]=(ZgtSlot){second,shadow1,0,0,0};

    /* Known active revision zero, unknown spare slot. */
    ZGT_CHECK(zgt_upload(&c,0,c.tx.active.canonical,&st));
    ZGT_CHECK(st.words==ZPT_COUNT && st.runs==1);
    ZGT_CHECK(zgt_verify_source(&c,0,c.tx.active.canonical,0)==1);
    ZGT_CHECK(zgt_active_ok(&c));
    if(publication) {
        for(unsigned i=0;i<ZPUB_SLOTS;++i) {
            display[i]=malloc(frame_bytes);
            ZGT_CHECK(display[i]);
        }
        memcpy(display[0],gpu.staging,frame_bytes);
        ZGT_CHECK(zpub_init(&pub,display[0],display[1],display[2],128,256));
        c.publication=&pub;
        ZGT_CHECK(zpub_acquire(&pub,&held));
        ZGT_CHECK(zgt_snapshot_ok(&held,0,128,256,0,0));
    }

    /* Use the independently established old-setting coordinate fixture. */
    const size_t k=zpt_index((ZptPoint){-540,-540});
    ZtxEdit edit={(uint32_t)zpt_index((ZptPoint){30,-494}),UINT16_C(0x003f)};
    t=ztx_stage(&c.tx,0,769,-255,ZTX_DISPLAY,&edit,1);
    ZGT_CHECK(t==1 && zgt_stage_check(&c,t,&slot,&st));
    ZGT_CHECK(slot==1 && st.words==ZPT_COUNT && st.runs==1);
    ZGT_CHECK(c.tx.staged.canonical[k]==(uint16_t)(bank0[k]^edit.mask));
    ZGT_CHECK(!zgt_commit_checked(&c,slot,t)); /* unverified source */
    ZGT_CHECK(zgt_verify_source(&c,slot,c.tx.staged.canonical,t)==1);
    ZGT_CHECK(!zgt_commit_checked(&c,slot,t)); /* source alone is not a frame receipt */
    ZGT_CHECK(zgt_frame(&c,slot,&c.tx.staged));
    ZGT_CHECK(zgt_commit_checked(&c,slot,t) && c.active==1 && c.tx.revision==1);
    ZGT_CHECK(!zgt_commit_checked(&c,slot,t));
    puts("GPU_TX_COMMIT_PASS token=1 full_refresh=1");

    /* Setting-only relative to active, but spare is revision zero:
     * exactly one actual changed word is needed on the spare.
     */
    t=ztx_stage(&c.tx,1,255,193,ZTX_CANONICAL,NULL,0);
    ZGT_CHECK(t==2 && zgt_stage_check(&c,t,&slot,&st));
    ZGT_CHECK(slot==0 && st.words==1 && st.runs==1);
    ZGT_CHECK(zgt_verify_source(&c,slot,c.tx.staged.canonical,t)==1);
    ZGT_CHECK(zgt_frame(&c,slot,&c.tx.staged));
    ZGT_CHECK(zgt_commit_checked(&c,slot,t) && c.active==0);
    puts("GPU_TX_STALE_SPARE_REPAIR_PASS token=2 words=1");
    if(publication) {
        ZGT_CHECK(zgt_snapshot_ok(&held,0,128,256,0,0));
        ZGT_CHECK(zpub_release(&pub,&held));
        ZGT_CHECK(zpub_acquire(&pub,&mid));
        ZGT_CHECK(zgt_snapshot_ok(&mid,2,255,193,k,edit.mask));
        ZGT_CHECK(!zpub_release(&pub,&held));
        puts("GPU_SNAPSHOT_PIN_PASS held=0 latest=2");
    }

    /* Stage, verify, then deliberately abort. Keep the spare shadow
     * known as the aborted field, never label it committed.
     */
    ZtxEdit extra={(uint32_t)((k+1)%ZPT_COUNT),UINT16_C(0x0001)};
    t=ztx_stage(&c.tx,2,512,0,ZTX_CANONICAL,&extra,1);
    ZGT_CHECK(t==3 && zgt_stage_check(&c,t,&slot,&st));
    ZGT_CHECK(slot==1 && st.words==1 && st.runs==1);
    ZGT_CHECK(zgt_verify_source(&c,slot,c.tx.staged.canonical,t)==1);
    ZGT_CHECK(zgt_frame(&c,slot,&c.tx.staged));
    ZGT_CHECK(ztx_abort(&c.tx,t) && !zgt_commit_checked(&c,slot,t));
    ZGT_CHECK(c.tx.revision==2 && c.active==0 && zgt_active_ok(&c));
    puts("GPU_TX_ABORT_PASS token=3 active=2");

    /* Repair actual aborted spare, then inject one known wrong word.
     * This is a controlled mismatch, not an actual runtime failure.
     */
    t=ztx_stage(&c.tx,2,0,256,ZTX_CANONICAL,NULL,0);
    ZGT_CHECK(t==4 && zgt_stage_check(&c,t,&slot,&st));
    ZGT_CHECK(st.words==1 && st.runs==1);
    uint16_t wrong=(uint16_t)(c.tx.staged.canonical[0]^1u);
    ZGT_CHECK(checked(hipMemcpy(c.slots[slot].device,&wrong,sizeof(wrong),HOST_TO_DEVICE),
                "intentional staged word corruption"));
    ZGT_CHECK(zgt_verify_source(&c,slot,c.tx.staged.canonical,t)==0);
    ZGT_CHECK(!zgt_commit_checked(&c,slot,t) && !c.slots[slot].valid);
    ZGT_CHECK(ztx_abort(&c.tx,t) && zgt_active_ok(&c));
    puts("GPU_TX_MISMATCH_REJECTED token=4 active=2");

    /* Invalid spare must be fully refreshed. Undo canonical edit. */
    ZtxEdit undo={(uint32_t)k,edit.mask};
    t=ztx_stage(&c.tx,2,1024,256,ZTX_CANONICAL,&undo,1);
    ZGT_CHECK(t==5 && zgt_stage_check(&c,t,&slot,&st));
    ZGT_CHECK(st.words==ZPT_COUNT && st.runs==1);
    ZGT_CHECK(zgt_verify_source(&c,slot,c.tx.staged.canonical,t)==1);
    ZGT_CHECK(zgt_frame(&c,slot,&c.tx.staged));
    ZGT_CHECK(zgt_commit_checked(&c,slot,t) && c.tx.revision==5);
    ZGT_CHECK(zgt_active_ok(&c));
    for(size_t i=0;i<ZPT_COUNT;++i)
        ZGT_CHECK(c.tx.active.canonical[i]==(uint16_t)(i*40503u+17u*(i/ZPT_SIDE)));
    puts("GPU_TX_RECOVERY_PASS token=5");
    if(publication) {
        ZGT_CHECK(zgt_snapshot_ok(&mid,2,255,193,k,edit.mask));
        ZGT_CHECK(zpub_release(&pub,&mid));
        ZGT_CHECK(zpub_acquire(&pub,&last));
        ZGT_CHECK(zgt_snapshot_ok(&last,5,1024,256,0,0));
        ZGT_CHECK(zpub_release(&pub,&last));
        puts("GPU_SNAPSHOT_PUBLICATION_WORK_CHECK_PASS (headless; not a UI/timing pass)");
    }
    puts("GPU_TRANSACTION_WORK_CHECK_PASS (headless; not a frame-budget pass)");
    rc=0;
done:
    /* No further work after any genuine device error. The process exits;
     * attempt stream retirement and release only this check's resources.
     */
    if(gpu.stream) (void)hipStreamSynchronize(gpu.stream);
    if(second) (void)hipFree(second);
    close_gpu(&gpu);
    for(unsigned i=0;i<ZPUB_SLOTS;++i) free(display[i]);
    free(expected);free(shadow1);free(shadow0);free(bank1);free(bank0);
    return rc;
}
#undef ZGT_CHECK
#endif
