/* Native C17 regression: dense CPU device replicas are an independent
 * model of the sparse plan. No HIP device or display is used. */
#include <stdio.h>
#include "zeta_brush.h"

static ZbrState s;
static uint16_t host[2][ZPT_COUNT],device[2][ZPT_COUNT],
    original[ZPT_COUNT],oracle[ZPT_COUNT],want[ZPT_COUNT],
    frame[ZPT_COUNT],ref[ZPT_COUNT];
static ZtxEdit big[ZBR_MAX],big2[ZBR_MAX];
static unsigned active_slot;

#define CHECK(e) do { if(!(e)) { \
    fprintf(stderr,"BRUSH_FAIL line=%d expression=%s\n",__LINE__,#e); \
    return 0; } } while(0)

static int idle_ok(void) {
    CHECK(!s.tx.pending && !s.tx.view_only && !s.edit.n && !s.repair.n);
    CHECK(memcmp(host[0],oracle,sizeof(oracle))==0 &&
          memcmp(host[1],oracle,sizeof(oracle))==0 &&
          memcmp(device[active_slot],oracle,sizeof(oracle))==0);
    size_t j=0;
    for(size_t i=0;i<ZPT_COUNT;++i) {
        uint16_t d=0;
        if(j<s.debt.n && s.debt.item[j].index==i) {
            d=s.debt.item[j++].mask;
            CHECK(d && !(d&UINT16_C(0xf800)));
        }
        CHECK(device[1u-active_slot][i]==(uint16_t)(oracle[i]^d));
        CHECK((oracle[i]&UINT16_C(0xf800))==(original[i]&UINT16_C(0xf800)));
    }
    CHECK(j==s.debt.n);
    return 1;
}
/* Canonical oracle records are supplied separately from displayed raw
 * records; dense scans independently determine the exact changed runs.
 * Device replicas are updated by absolute writes, not by planner XOR. */
static int step(unsigned tick,int bend,ZtxSpace space,const ZtxEdit *raw,size_t n,
        const ZtxEdit *canonical,size_t cn,int commit,size_t words,size_t runs) {
    CHECK(idle_ok());
    uint64_t base=s.tx.revision;
    memcpy(want,oracle,sizeof(want));
    for(size_t j=0;j<cn;++j) want[canonical[j].index]^=canonical[j].mask;
    int changed=memcmp(want,oracle,sizeof(want))!=0;
    uint64_t token=zbr_stage(&s,base,tick,bend,space,raw,n);
    CHECK(token && s.tx.revision==base && !zbr_stage(&s,base,tick,bend,space,raw,n));
    CHECK(s.tx.view_only==!changed &&
          memcmp(s.tx.active.canonical,oracle,sizeof(oracle))==0 &&
          memcmp(ztx_pending_source(&s.tx,token),want,sizeof(want))==0);
    CHECK(s.repair.n==words);
    unsigned slot=changed?1u-active_slot:active_slot;
    size_t cursor=0,total=0,nruns=0,i=0;
    ZtxRun run;
    if(changed) {
        while(i<ZPT_COUNT) {
            while(i<ZPT_COUNT && device[slot][i]==want[i]) ++i;
            if(i==ZPT_COUNT) break;
            size_t start=i;
            while(i<ZPT_COUNT && device[slot][i]!=want[i]) ++i;
            CHECK(zbr_next_run(&s,token,&cursor,&run)==1 &&
                  run.first==start && run.count==i-start);
            memcpy(device[slot]+start,ztx_pending_source(&s.tx,token)+start,
                   run.count*sizeof(uint16_t));
            total+=run.count;++nruns;
        }
    }
    CHECK(zbr_next_run(&s,token,&cursor,&run)==0 &&
          total==words && nruns==runs &&
          memcmp(device[slot],want,sizeof(want))==0 &&
          memcmp(device[active_slot],oracle,sizeof(oracle))==0);
    ZptMap next;
    CHECK(zpt_prepare(&next,tick,bend));
    zpt_gather(&next,device[slot],ref);
    CHECK(ztx_pending_frame(&s.tx,token,frame) && memcmp(frame,ref,sizeof(ref))==0);
    CHECK(!zbr_finish_prepared(&s,token+1,1));
    CHECK(zbr_finish_prepared(&s,token,commit));
    CHECK(!zbr_finish_prepared(&s,token,1) && zbr_next_run(&s,token,&cursor,&run)==-1);
    if(commit) {
        if(changed) active_slot=slot;
        memcpy(oracle,want,sizeof(oracle));
        CHECK(s.tx.revision==token && s.tx.active.tick==tick && s.tx.active.bend==bend);
        CHECK(ztx_committed_frame(&s.tx,frame) && memcmp(frame,ref,sizeof(ref))==0);
    } else CHECK(s.tx.revision==base);
    CHECK(idle_ok());
    printf("BRUSH_STEP revision=%llu token=%llu commit=%d words=%zu runs=%zu debt=%zu\n",
           (unsigned long long)s.tx.revision,(unsigned long long)token,commit,words,runs,s.debt.n);
    return 1;
}

static int suite(void) {
    for(size_t i=0;i<ZPT_COUNT;++i)
        original[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
    memcpy(host[0],original,sizeof(original));memcpy(oracle,original,sizeof(original));
    memcpy(device[0],original,sizeof(original));memcpy(device[1],original,sizeof(original));
    CHECK(zbr_init(&s,host[0],host[1],UINT16_C(0xf800),128,256));
    CHECK(idle_ok());
    const ZtxEdit first[]={{3,8},{0,1},{2,4},{1,2},{2,4}};
    ZtxEdit shown[5];
    for(size_t j=0;j<5;++j)
        shown[j]=(ZtxEdit){(uint32_t)zpt_index(zpt_forward(&s.tx.active.map,
                             zpt_point(first[j].index))),first[j].mask};
    CHECK(shown[1].index==zpt_index((ZptPoint){30,-494})); /* independent fixture */
    CHECK(step(769,-255,ZTX_DISPLAY,shown,5,first,5,0,3,2));
    CHECK(s.debt.n==3 && s.tx.revision==0);
    /* Equal overlap at 0 cancels, unequal overlap at 1 requires write,
       prior debt at 3 and new edit at 4 form one contiguous run. */
    const ZtxEdit second[]={{4,16},{0,1},{1,4}};
    CHECK(step(255,193,ZTX_CANONICAL,second,3,second,3,1,3,2));
    const ZtxEdit cancel[]={{4,32},{4,32},{5,0}};
    CHECK(step(512,0,ZTX_CANONICAL,cancel,3,cancel,3,1,0,0));
    CHECK(s.debt.n==3);
    CHECK(step(1024,256,ZTX_CANONICAL,second,3,second,3,1,0,0));
    CHECK(memcmp(oracle,original,sizeof(oracle))==0);

    const ZtxEdit protected[]={{0,UINT16_C(0x8000)},{0,UINT16_C(0x8000)}};
    const ZtxEdit invalid[]={{0,1},{ZPT_COUNT,1}};
    uint64_t base=s.tx.revision,issued=s.tx.issued;
    CHECK(!zbr_stage(&s,base,0,0,ZTX_CANONICAL,protected,2) &&
          !zbr_stage(&s,base,0,0,ZTX_CANONICAL,invalid,2) &&
          !zbr_stage(&s,base,0,0,ZTX_CANONICAL,big,ZBR_MAX+1) &&
          !zbr_stage(&s,0,0,0,ZTX_CANONICAL,NULL,0) &&
          !zbr_stage(&s,base,1025,0,ZTX_CANONICAL,NULL,0) &&
          s.tx.issued==issued && s.tx.revision==base && idle_ok());

    /* Attain the 8192-word maximum with two disjoint 4096-word supports. */
    for(unsigned j=0;j<ZBR_MAX;++j) {
        big[j]=(ZtxEdit){1000u+j,1};
        big2[j]=(ZtxEdit){10000u+j,2};
    }
    CHECK(step(0,-256,ZTX_CANONICAL,big,ZBR_MAX,big,ZBR_MAX,1,ZBR_MAX+3,3));
    CHECK(step(128,256,ZTX_CANONICAL,big2,ZBR_MAX,big2,ZBR_MAX,0,2*ZBR_MAX,2));
    CHECK(step(256,0,ZTX_CANONICAL,big2,ZBR_MAX,big2,ZBR_MAX,1,0,0));
    CHECK(step(512,-256,ZTX_CANONICAL,big2,ZBR_MAX,big2,ZBR_MAX,1,0,0));
    CHECK(step(1024,256,ZTX_CANONICAL,big,ZBR_MAX,big,ZBR_MAX,1,2*ZBR_MAX,2));
    CHECK(memcmp(oracle,original,sizeof(oracle))==0 && idle_ok());
    return 1;
}
int main(void) {
    if(!suite()) return 1;
    puts("BRUSH_REGRESSIONS_PASS (CPU replica model only)");
    return 0;
}
#undef CHECK
