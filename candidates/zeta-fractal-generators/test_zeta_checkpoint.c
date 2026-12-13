/* Native C17 checkpoint regression, using dense CPU source replicas.
 * No GPU, display window, or user-file mutation. tmpfile is test-only.
 */
#include <stdio.h>
#include "zeta_checkpoint.h"

static ZbrState source,restored;
static Zjh history,recovered;
static uint16_t host[2][ZPT_COUNT],restore[2][ZPT_COUNT],
    device[2][ZPT_COUNT],initial[ZPT_COUNT],oracle[ZPT_COUNT],
    frame[ZPT_COUNT],frame2[ZPT_COUNT];
static unsigned char encoded[ZCK_MAX],readback[ZCK_MAX+1];
static unsigned active_slot;
#define CHECK(e) do { if(!(e)) { \
    fprintf(stderr,"CHECKPOINT_FAIL line=%d expression=%s\n",__LINE__,#e);return 0; \
    } } while(0)

static int step(ZbrState *s,Zjh *h,ZjhKind kind,unsigned tick,int bend,
        const ZtxEdit *raw,size_t count,int commit) {
    if(kind==ZJH_UNDO || kind==ZJH_REDO) {
        const ZbrList *e=kind==ZJH_UNDO?zjh_undo(h):zjh_redo(h);
        CHECK(e);
        raw=e->item;count=e->n;
    }
    uint64_t t=zbr_stage(s,s->tx.revision,tick,bend,ZTX_CANONICAL,raw,count);
    CHECK(t && zjh_prepare(h,s,t,kind) && !zck_size(s,h));
    int edited=s->edit.n!=0;
    unsigned slot=edited?1u-active_slot:active_slot;
    const uint16_t *target=ztx_pending_source(&s->tx,t);
    size_t cursor=0;
    ZtxRun run;int result;
    while((result=zbr_next_run(s,t,&cursor,&run))==1)
        memcpy(device[slot]+run.first,target+run.first,run.count*sizeof(uint16_t));
    CHECK(result==0 && memcmp(device[slot],target,sizeof(oracle))==0);
    CHECK(ztx_pending_frame(&s->tx,t,frame));
    zpt_gather(&s->tx.staged.map,device[slot],frame2);
    CHECK(memcmp(frame,frame2,sizeof(frame))==0);
    CHECK(zbr_finish_prepared(s,t,commit) && zjh_resolve(h,&s->tx,t,commit));
    if(commit && edited) active_slot=slot;
    CHECK(memcmp(device[active_slot],s->tx.active.canonical,sizeof(oracle))==0 &&
          memcmp(s->tx.active.canonical,s->tx.staged.canonical,sizeof(oracle))==0);
    return 1;
}
static int roundtrip(void) {
    for(size_t i=0;i<ZPT_COUNT;++i) initial[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
    memcpy(host[0],initial,sizeof(initial));
    CHECK(zbr_init(&source,host[0],host[1],UINT16_C(0xf800),128,256));
    memcpy(device[0],initial,sizeof(initial));memcpy(device[1],initial,sizeof(initial));
    for(unsigned j=0;j<34;++j) {
        ZtxEdit e={100u+j,1};
        CHECK(step(&source,&history,ZJH_NEW,j,0,&e,1,1));
    }
    CHECK(history.head==2 && history.cursor==32 && history.length==32);
    CHECK(step(&source,&history,ZJH_UNDO,769,-255,NULL,0,1));
    CHECK(step(&source,&history,ZJH_UNDO,255,193,NULL,0,1));
    CHECK(step(&source,&history,ZJH_REDO,512,0,NULL,0,0)); /* aborted */
    CHECK(history.cursor==30 && source.tx.active.tick==255 && source.tx.active.bend==193);
    memcpy(oracle,source.tx.active.canonical,sizeof(oracle));
    for(size_t i=0;i<ZPT_COUNT;++i)
        CHECK(oracle[i]==(uint16_t)(initial[i]^((i>=100u && i<132u)?1u:0u)));
    size_t bytes=0,n=0;
    CHECK(zck_encode(&source,&history,encoded,sizeof(encoded),&bytes) &&
          bytes==ZCK_HEADER+2u*ZPT_COUNT+32u*7u);
    CHECK(zck_get16(encoded+12)==255 && zck_get16(encoded+14)==449 &&
          zck_get16(encoded+18)==32 && zck_get16(encoded+20)==30);
    CHECK(encoded[ZCK_HEADER]==(unsigned char)initial[0] &&
          encoded[ZCK_HEADER+1]==(unsigned char)(initial[0]>>8));
    FILE *f=tmpfile();
    CHECK(f);
    int ok=zck_write(f,encoded,bytes) && fseek(f,0,SEEK_SET)==0 &&
           zck_read(f,readback,ZCK_MAX,&n);
    int closed=fclose(f);
    CHECK(ok && closed==0 && n==bytes && memcmp(readback,encoded,n)==0);
    CHECK(zck_decode(readback,n,&restored,&recovered,restore[0],restore[1]));
    CHECK(restored.tx.revision==0 && restored.tx.issued==0 && !restored.tx.pending &&
          !restored.debt.n && recovered.head==0 && recovered.length==32 &&
          recovered.cursor==30 && !recovered.pending &&
          restored.tx.active.tick==255 && restored.tx.active.bend==193 &&
          restored.tx.active.protected_mask==UINT16_C(0xf800) &&
          memcmp(restore[0],oracle,sizeof(oracle))==0 &&
          memcmp(restore[1],oracle,sizeof(oracle))==0);
    CHECK(ztx_committed_frame(&source.tx,frame) &&
          ztx_committed_frame(&restored.tx,frame2) &&
          memcmp(frame,frame2,sizeof(frame))==0);
    CHECK(zck_encode(&restored,&recovered,readback,ZCK_MAX,&n) &&
          n==bytes && memcmp(readback,encoded,n)==0);
    /* Both device replicas must be explicitly reinitialized on restore.
     * The old source debt and old tokens must not be used. */
    memcpy(device[0],oracle,sizeof(oracle));memcpy(device[1],oracle,sizeof(oracle));
    active_slot=0;
    for(unsigned j=30;j>0;--j)
        CHECK(step(&restored,&recovered,ZJH_UNDO,1024-j,256,NULL,0,1));
    for(size_t i=0;i<ZPT_COUNT;++i)
        CHECK(restored.tx.active.canonical[i]==(uint16_t)(initial[i]^((i==100u || i==101u)?1u:0u)));
    for(unsigned j=0;j<32;++j)
        CHECK(step(&restored,&recovered,ZJH_REDO,j,-256,NULL,0,1));
    for(size_t i=0;i<ZPT_COUNT;++i)
        CHECK(restored.tx.active.canonical[i]==(uint16_t)(initial[i]^((i>=100u && i<134u)?1u:0u)));
    puts("CHECKPOINT_ROUNDTRIP_AND_EVICTION_PASS");
    return 1;
}
/* Check malformed data cannot mutate the target field or logical header. */
static int rejected(size_t n) {
    uint16_t x=restored.tx.active.canonical[0],y=restored.tx.staged.canonical[0];
    unsigned h=recovered.cursor;
    uint64_t r=restored.tx.revision;
    CHECK(!zck_decode(readback,n,&restored,&recovered,restore[0],restore[1]));
    CHECK(restored.tx.revision==r && recovered.cursor==h &&
          restored.tx.active.canonical[0]==x && restored.tx.staged.canonical[0]==y);
    return 1;
}
static int malformed_and_capacity(void) {
    /* Synthetic maximum-size normalized history. Its 16 applied
       identical contributions cancel, so the chosen field is consistent. */
    memset(&history,0,sizeof(history));history.head=17;history.length=32;history.cursor=16;
    for(unsigned i=0;i<ZJH_CAP;++i) {
        history.entry[i].n=ZBR_MAX;
        for(unsigned j=0;j<ZBR_MAX;++j)
            history.entry[i].item[j]=(ZtxEdit){j,1};
    }
    memcpy(host[0],initial,sizeof(initial));
    CHECK(zbr_init(&source,host[0],host[1],UINT16_C(0xf800),1024,-256));
    size_t n=0;
    CHECK(zck_size(&source,&history)==ZCK_MAX &&
          zck_encode(&source,&history,encoded,sizeof(encoded),&n) && n==ZCK_MAX);
    CHECK(zck_decode(encoded,n,&restored,&recovered,restore[0],restore[1]));
    CHECK(recovered.length==32 && recovered.cursor==16 && restored.tx.active.bend==-256 &&
          memcmp(restore[0],initial,sizeof(initial))==0);
    CHECK(zck_encode(&restored,&recovered,readback,ZCK_MAX,&n) &&
          n==ZCK_MAX && memcmp(encoded,readback,n)==0);
    const size_t entry=ZCK_HEADER+2u*ZPT_COUNT;
    memcpy(readback,encoded,n);CHECK(rejected(n-1));
    readback[n]=0;CHECK(rejected(n+1));
    readback[0]^=1;CHECK(rejected(n));readback[0]^=1;
    zck_put16(readback+8,2);CHECK(rejected(n));zck_put16(readback+8,1);
    zck_put16(readback+10,1079);CHECK(rejected(n));zck_put16(readback+10,ZPT_SIDE);
    zck_put16(readback+12,1025);CHECK(rejected(n));zck_put16(readback+12,1024);
    zck_put16(readback+14,513);CHECK(rejected(n));zck_put16(readback+14,0);
    zck_put16(readback+18,33);CHECK(rejected(n));zck_put16(readback+18,32);
    zck_put16(readback+20,33);CHECK(rejected(n));zck_put16(readback+20,16);
    zck_put16(readback+22,1);CHECK(rejected(n));zck_put16(readback+22,0);
    zck_put16(readback+entry,0);CHECK(rejected(n));zck_put16(readback+entry,ZBR_MAX);
    zck_put40(readback+entry+2,0);CHECK(rejected(n));
    zck_put40(readback+entry+2,UINT64_C(0x8000));CHECK(rejected(n));
    zck_put40(readback+entry+2,((uint64_t)ZPT_COUNT<<16)|1u);CHECK(rejected(n));
    zck_put40(readback+entry+2,1);
    zck_put40(readback+entry+7,1);CHECK(rejected(n)); /* duplicate */
    memcpy(readback,encoded,n);
    size_t unused=123;
    CHECK(!zck_encode(&source,&history,readback,n-1,&unused) && unused==123);
    CHECK(memcmp(readback,encoded,n)==0);
    puts("CHECKPOINT_FORMAT_AND_CAPACITY_PASS");
    return 1;
}
int main(void) {
    if(!roundtrip() || !malformed_and_capacity()) return 1;
    puts("CHECKPOINT_REGRESSIONS_PASS (CPU codec and replica model only)");
    return 0;
}
#undef CHECK
