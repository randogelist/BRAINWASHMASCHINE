/* Independent native C17 regression of the single-owner transaction model. */
#include <stdio.h>
#include "zeta_transaction.h"

static uint16_t bank_a[ZPT_COUNT],bank_b[ZPT_COUNT],original[ZPT_COUNT],
    frame[ZPT_COUNT],reference[ZPT_COUNT],device_shadow[ZPT_COUNT];
#define CHECK(expr) do { if(!(expr)) { \
    fprintf(stderr,"TRANSACTION_FAIL line=%d expression=%s\n",__LINE__,#expr); \
    return 1; } } while(0)

int main(void) {
    ZtxState s={0};
    for(size_t i=0;i<ZPT_COUNT;++i) {
        original[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
        bank_b[i]=UINT16_C(0xa55a);
    }
    memcpy(bank_a,original,sizeof(bank_a));
    CHECK(ztx_init(&s,bank_a,bank_b,UINT16_C(0xf800),128,256));
    CHECK(s.revision==0 && s.pending==0);
    CHECK(ztx_committed_frame(&s,reference));

    /* Reject the entire request, including an invalid final edit. */
    ZtxEdit bad[]={{0,1},{ZPT_COUNT,1}};
    CHECK(!ztx_stage(&s,0,769,-255,ZTX_CANONICAL,bad,2));
    bad[1]=(ZtxEdit){1,UINT16_C(0x8000)};
    CHECK(!ztx_stage(&s,0,769,-255,ZTX_CANONICAL,bad,2));
    CHECK(!ztx_stage(&s,1,769,-255,ZTX_CANONICAL,NULL,0));
    CHECK(!ztx_stage(&s,0,1025,0,ZTX_CANONICAL,NULL,0));
    CHECK(s.pending==0 && s.issued==0 && s.active.tick==128);
    CHECK(memcmp(bank_a,original,sizeof(bank_a))==0);
    for(size_t i=0;i<ZPT_COUNT;++i) CHECK(bank_b[i]==UINT16_C(0xa55a));

    /* Independent old-setting fixture from PIXEL_TRANSPORT.md:
       (-540,-540) maps to (30,-494) at tick 128, bend +256. */
    size_t k=zpt_index((ZptPoint){-540,-540});
    size_t p=zpt_index((ZptPoint){30,-494});
    ZtxEdit e={(uint32_t)p,UINT16_C(0x003f)};
    uint64_t t1=ztx_stage(&s,0,769,-255,ZTX_DISPLAY,&e,1);
    CHECK(t1==1 && s.revision==0 && s.pending==t1);
    CHECK(!ztx_stage(&s,0,0,0,ZTX_CANONICAL,NULL,0));
    CHECK(!ztx_commit(&s,t1+1) && !ztx_abort(&s,t1+1));
    CHECK(ztx_committed_frame(&s,frame));
    CHECK(memcmp(frame,reference,sizeof(frame))==0);
    CHECK(memcmp(bank_a,original,sizeof(bank_a))==0);
    for(size_t i=0;i<ZPT_COUNT;++i)
        CHECK(bank_b[i]==(uint16_t)(original[i]^(i==k?e.mask:0)));

    ZptMap next;
    CHECK(zpt_prepare(&next,769,-255));
    memcpy(device_shadow,original,sizeof(device_shadow));
    device_shadow[k]^=e.mask;
    zpt_gather(&next,device_shadow,reference);
    CHECK(ztx_pending_frame(&s,t1,frame));
    CHECK(memcmp(frame,reference,sizeof(frame))==0);
    CHECK(!ztx_pending_frame(&s,t1+1,frame));
    CHECK(ztx_commit(&s,t1));
    CHECK(s.active.canonical==bank_b && s.revision==t1 && s.pending==0);
    CHECK(!ztx_commit(&s,t1) && !ztx_abort(&s,t1));
    CHECK(!ztx_stage(&s,0,0,0,ZTX_DISPLAY,&e,1));
    CHECK(ztx_committed_frame(&s,frame));
    CHECK(memcmp(frame,reference,sizeof(frame))==0);

    /* Intentional canonical undo, independent of current setting. */
    ZtxEdit undo={(uint32_t)k,e.mask};
    uint64_t t2=ztx_stage(&s,t1,0,0,ZTX_CANONICAL,&undo,1);
    CHECK(t2==2 && ztx_abort(&s,t2));
    CHECK(s.revision==t1 && s.active.canonical==bank_b);
    CHECK(!ztx_commit(&s,t2));
    uint64_t t3=ztx_stage(&s,t1,1024,256,ZTX_CANONICAL,&undo,1);
    CHECK(t3==3 && !ztx_commit(&s,t2));
    CHECK(ztx_pending_frame(&s,t3,frame));
    CHECK(memcmp(frame,original,sizeof(frame))==0);
    CHECK(ztx_commit(&s,t3));
    CHECK(memcmp(s.active.canonical,original,sizeof(original))==0);

    /* Adjacent changes fuse into runs; duplicate toggles cancel. */
    ZtxEdit edits[]={{0,1},{1,2},{2,4},{2,4},{3,8},{4,16},{ZPT_COUNT-1,32}};
    uint64_t t4=ztx_stage(&s,t3,255,193,ZTX_CANONICAL,edits,sizeof(edits)/sizeof(edits[0]));
    CHECK(t4==4);
    memcpy(device_shadow,original,sizeof(device_shadow));
    size_t cursor=0;ZtxRun run;
    const ZtxRun want[]={{0,2},{3,2},{ZPT_COUNT-1,1}};
    for(size_t i=0;i<sizeof(want)/sizeof(want[0]);++i) {
        CHECK(ztx_dirty_next(&s,t4,&cursor,&run)==1);
        CHECK(run.first==want[i].first && run.count==want[i].count);
        memcpy(device_shadow+run.first,s.staged.canonical+run.first,run.count*sizeof(uint16_t));
    }
    CHECK(ztx_dirty_next(&s,t4,&cursor,&run)==0 && cursor==ZPT_COUNT);
    CHECK(memcmp(device_shadow,s.staged.canonical,sizeof(device_shadow))==0);
    CHECK(memcmp(s.active.canonical,original,sizeof(original))==0);
    CHECK(ztx_commit(&s,t4));
    CHECK(ztx_dirty_next(&s,t4,&cursor,&run)==-1);
    for(size_t i=0;i<ZPT_COUNT;++i)
        CHECK((s.active.canonical[i]&UINT16_C(0xf800))==(original[i]&UINT16_C(0xf800)));

    /* A settings-only transaction has no dirty words. */
    uint64_t t5=ztx_stage(&s,t4,512,-256,ZTX_CANONICAL,NULL,0);
    CHECK(t5==5);
    cursor=0;
    CHECK(ztx_dirty_next(&s,t5,&cursor,&run)==0 && cursor==ZPT_COUNT);
    CHECK(ztx_commit(&s,t5));
    CHECK(memcmp(s.active.canonical,device_shadow,sizeof(device_shadow))==0);
    CHECK(s.active.tick==512 && s.active.bend==-256);
    /* Exhaustion is fail-closed rather than allowing token reuse. */
    s.issued=UINT64_MAX;
    CHECK(!ztx_stage(&s,t5,0,0,ZTX_CANONICAL,NULL,0));
    CHECK(s.revision==t5 && s.pending==0);
    puts("TRANSACTION_REGRESSIONS_PASS (CPU reference only)");
    return 0;
}
