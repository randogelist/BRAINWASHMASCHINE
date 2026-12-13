/* Native C17 canonical history regression. Device replicas are dense
 * independent CPU buffers; no GPU or window is involved.
 */
#include <stdio.h>
#include "zeta_history.h"
static Zjh history;
static ZbrState brush;
static uint16_t host[2][ZPT_COUNT],device[2][ZPT_COUNT],
    original[ZPT_COUNT],oracle[ZPT_COUNT],target[ZPT_COUNT];
static unsigned active_slot;
#define CHECK(e) do { if(!(e)) { \
    fprintf(stderr,"HISTORY_FAIL line=%d expression=%s\n",__LINE__,#e);return 0; \
    } } while(0)
static int idle_ok(void) {
    CHECK(!history.pending && !brush.tx.pending && !brush.edit.n && !brush.repair.n);
    CHECK(history.cursor<=history.length && history.length<=ZJH_CAP);
    CHECK(memcmp(host[0],oracle,sizeof(oracle))==0 &&
          memcmp(host[1],oracle,sizeof(oracle))==0 &&
          memcmp(device[active_slot],oracle,sizeof(oracle))==0);
    size_t j=0;
    for(size_t i=0;i<ZPT_COUNT;++i) {
        uint16_t d=0;
        if(j<brush.debt.n && brush.debt.item[j].index==i)
            d=brush.debt.item[j++].mask;
        CHECK(device[1u-active_slot][i]==(uint16_t)(oracle[i]^d));
        CHECK((oracle[i]&UINT16_C(0xf800))==(original[i]&UINT16_C(0xf800)));
    }
    CHECK(j==brush.debt.n);
    return 1;
}
static int reset(void) {
    memset(&history,0,sizeof(history));active_slot=0;
    for(size_t i=0;i<ZPT_COUNT;++i) original[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
    memcpy(host[0],original,sizeof(original));memcpy(oracle,original,sizeof(original));
    memcpy(device[0],original,sizeof(original));memcpy(device[1],original,sizeof(original));
    CHECK(zbr_init(&brush,host[0],host[1],UINT16_C(0xf800),128,256));
    return idle_ok();
}
/* Oracle receives the independent expected canonical masks even when
 * the actual input is displayed coordinates or a selected history entry.
 */
static int step(ZjhKind kind,unsigned tick,int bend,ZtxSpace space,
        const ZtxEdit *raw,size_t count,const ZtxEdit *expected,size_t n,
        int commit,unsigned undo,unsigned redo) {
    CHECK(idle_ok());
    if(kind==ZJH_UNDO || kind==ZJH_REDO) {
        const ZbrList *e=kind==ZJH_UNDO?zjh_undo(&history):zjh_redo(&history);
        CHECK(e);
        raw=e->item;count=e->n;space=ZTX_CANONICAL;
    }
    memcpy(target,oracle,sizeof(target));
    for(size_t j=0;j<n;++j) target[expected[j].index]^=expected[j].mask;
    int changed=memcmp(target,oracle,sizeof(target))!=0;
    uint64_t base=brush.tx.revision,t=zbr_stage(&brush,base,tick,bend,space,raw,count);
    CHECK(t && brush.tx.view_only==!changed &&
          memcmp(ztx_pending_source(&brush.tx,t),target,sizeof(target))==0);
    CHECK(!zjh_prepare(&history,&brush,t+1,kind));
    if(changed) CHECK(!zjh_prepare(&history,&brush,t,ZJH_VIEW));
    CHECK(zjh_prepare(&history,&brush,t,kind));
    CHECK(!zjh_prepare(&history,&brush,t,kind) && !zjh_undo(&history) && !zjh_redo(&history));
    CHECK(!zjh_resolve(&history,&brush.tx,t,commit)); /* cannot precede brush resolution */
    unsigned slot=changed?1u-active_slot:active_slot;
    size_t cursor=0;ZtxRun run;int result;
    while((result=zbr_next_run(&brush,t,&cursor,&run))==1)
        memcpy(device[slot]+run.first,ztx_pending_source(&brush.tx,t)+run.first,
               run.count*sizeof(uint16_t));
    CHECK(result==0 && memcmp(device[slot],target,sizeof(target))==0);
    CHECK(memcmp(device[active_slot],oracle,sizeof(oracle))==0);
    CHECK(zbr_finish_prepared(&brush,t,commit));
    CHECK(!zjh_resolve(&history,&brush.tx,t+1,commit) &&
          !zjh_resolve(&history,&brush.tx,t,!commit));
    CHECK(zjh_resolve(&history,&brush.tx,t,commit) &&
          !zjh_resolve(&history,&brush.tx,t,commit));
    if(commit) {
        if(changed) active_slot=slot;
        memcpy(oracle,target,sizeof(oracle));
        CHECK(brush.tx.revision==t);
    } else CHECK(brush.tx.revision==base);
    CHECK(history.cursor==undo && history.length-history.cursor==redo);
    CHECK((zjh_undo(&history)!=NULL)==(undo!=0) &&
          (zjh_redo(&history)!=NULL)==(redo!=0));
    return idle_ok();
}
static int suite(void) {
    CHECK(reset());
    const ZtxEdit a[]={{0,1},{5,2}}, b[]={{5,4},{9,8}}, c[]={{5,2},{10,16}};
    ZtxEdit shown[2];
    for(size_t j=0;j<2;++j) shown[j]=(ZtxEdit){
        (uint32_t)zpt_index(zpt_forward(&brush.tx.active.map,zpt_point(a[j].index))),a[j].mask};
    CHECK(shown[0].index==zpt_index((ZptPoint){30,-494}));
    CHECK(step(ZJH_NEW,769,-255,ZTX_DISPLAY,shown,2,a,2,1,1,0));
    CHECK(step(ZJH_NEW,255,193,ZTX_CANONICAL,b,2,b,2,1,2,0));
    CHECK(step(ZJH_VIEW,512,0,ZTX_CANONICAL,NULL,0,NULL,0,1,2,0));
    CHECK(step(ZJH_UNDO,0,0,ZTX_CANONICAL,NULL,0,b,2,0,2,0));
    CHECK(step(ZJH_UNDO,1024,256,ZTX_CANONICAL,NULL,0,b,2,1,1,1));
    CHECK(step(ZJH_REDO,128,-256,ZTX_CANONICAL,NULL,0,b,2,0,1,1));
    CHECK(step(ZJH_REDO,257,193,ZTX_CANONICAL,NULL,0,b,2,1,2,0));
    CHECK(step(ZJH_UNDO,511,-255,ZTX_CANONICAL,NULL,0,b,2,1,1,1));
    const ZtxEdit canceled[]={{7,1},{7,1}};
    CHECK(step(ZJH_NEW,512,0,ZTX_CANONICAL,canceled,2,canceled,2,1,1,1));
    CHECK(step(ZJH_NEW,769,256,ZTX_CANONICAL,c,2,c,2,0,1,1));
    CHECK(step(ZJH_NEW,1023,0,ZTX_CANONICAL,c,2,c,2,1,2,0));
    CHECK(step(ZJH_UNDO,128,256,ZTX_CANONICAL,NULL,0,c,2,1,1,1));
    CHECK(step(ZJH_UNDO,0,0,ZTX_CANONICAL,NULL,0,a,2,1,0,2));
    CHECK(memcmp(oracle,original,sizeof(oracle))==0);
    puts("HISTORY_BRANCH_ABORT_PASS");
    CHECK(reset());
    /* Two more committed edits than the fixed capacity; evict the oldest
       two logical entries while leaving their contributions in the field. */
    for(unsigned j=0;j<ZJH_CAP+2u;++j) {
        ZtxEdit e={100u+j,1};
        unsigned n=j+1u<ZJH_CAP?j+1u:ZJH_CAP;
        CHECK(step(ZJH_NEW,j,0,ZTX_CANONICAL,&e,1,&e,1,1,n,0));
    }
    CHECK(history.head==2 && history.length==ZJH_CAP);
    for(unsigned j=ZJH_CAP;j>0;--j) {
        ZtxEdit e={100u+j+1u,1};
        CHECK(step(ZJH_UNDO,1024-j,256,ZTX_CANONICAL,NULL,0,&e,1,1,j-1u,ZJH_CAP-j+1u));
    }
    for(size_t i=0;i<ZPT_COUNT;++i)
        CHECK(oracle[i]==(uint16_t)(original[i]^((i==100u || i==101u)?1u:0u)));
    CHECK(!zjh_undo(&history));
    for(unsigned j=0;j<ZJH_CAP;++j) {
        ZtxEdit e={102u+j,1};
        CHECK(step(ZJH_REDO,j,-256,ZTX_CANONICAL,NULL,0,&e,1,1,j+1u,ZJH_CAP-j-1u));
    }
    CHECK(!zjh_redo(&history));
    for(size_t i=0;i<ZPT_COUNT;++i)
        CHECK(oracle[i]==(uint16_t)(original[i]^((i>=100u && i<100u+ZJH_CAP+2u)?1u:0u)));
    puts("HISTORY_RING_EVICTION_PASS");
    return 1;
}
int main(void) {
    if(!suite()) return 1;
    puts("HISTORY_REGRESSIONS_PASS (CPU replica model only)");
    return 0;
}
#undef CHECK
