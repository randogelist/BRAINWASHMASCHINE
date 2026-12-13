/* Native Windows two-owner headless publication regression.
 * Event barriers force publications while an older frame is leased.
 * No live window, GPU or timing claim.
 */
#include <stdio.h>
#include "zeta_publication.h"

static uint16_t bank_a[ZPT_COUNT],bank_b[ZPT_COUNT];
static uint16_t frame_a[ZPT_COUNT],frame_b[ZPT_COUNT],frame_c[ZPT_COUNT];
static Zpub pub;
static ZtxState tx;
static HANDLE phase_one,continue_two;
static const size_t edited=123456u;

static uint16_t initial(size_t i) {
    return (uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
}
static ZpubMeta expected_meta(uint64_t rev) {
    if(!rev) return (ZpubMeta){0,128,256};
    return (ZpubMeta){rev,(unsigned)((rev*257u)%1024u),
        (int)((rev*137u)%513u)-256};
}
static int frame_ok(const ZpubRead *r,uint64_t rev) {
    ZpubMeta m=expected_meta(rev);
    ZptMap map;
    if(!zpub_meta_equal(r->meta,m) || !zpt_prepare(&map,m.tick,m.bend)) return 0;
    for(size_t i=0;i<ZPT_COUNT;++i) {
        size_t k=zpt_index(zpt_inverse(&map,zpt_point(i)));
        uint16_t expected=initial(k);
        if(rev && ((rev-1u)&1u) && k==edited) expected^=1;
        if(r->pixels[i]!=expected) {
            fprintf(stderr,"SNAPSHOT_WORD_MISMATCH revision=%llu index=%zu\n",
                (unsigned long long)rev,i);return 0;
        }
    }
    return 1;
}
static DWORD WINAPI producer(LPVOID ignored) {
    (void)ignored;
    for(uint64_t r=2;r<=5;++r) {
        ZpubMeta m=expected_meta(r);
        ZtxEdit edit={(uint32_t)edited,1};
        uint64_t t=ztx_stage(&tx,tx.revision,m.tick,m.bend,ZTX_CANONICAL,&edit,1);
        ZpubWrite w,duplicate,wrong;
        if(t!=r || !zpub_reserve(&pub,&tx,t,&w) ||
            zpub_reserve(&pub,&tx,t,&duplicate) ||
            !ztx_pending_frame(&tx,t,w.pixels)) goto fail;
        ZpubRead test={w.slot,0,w.meta,w.pixels};
        if(!frame_ok(&test,r)) goto fail;
        wrong=w;wrong.meta.tick=(wrong.meta.tick+1u)%1024u;
        if(zpub_commit_verified(&pub,&tx,&wrong) ||
            !zpub_commit_verified(&pub,&tx,&w) ||
            zpub_commit_verified(&pub,&tx,&w) || zpub_abort(&pub,&tx,&w)) goto fail;
        if(r==3) {
            if(!SetEvent(phase_one) ||
               WaitForSingleObject(continue_two,120000)!=WAIT_OBJECT_0) goto fail;
        }
    }
    return 0;
fail:
    fputs("PRODUCER_FAILED\n",stderr);
    (void)SetEvent(phase_one);
    return 1;
}
#define CHECK(e) do { if(!(e)) { \
    fprintf(stderr,"PUBLICATION_FAIL line=%d expression=%s\n",__LINE__,#e); \
    goto done; } } while(0)

int main(void) {
    HANDLE worker=NULL;
    int rc=1;
    DWORD result=1;
    ZpubRead old={0},mid={0},last={0},extra={0};
    ZpubWrite aborted={0};
    for(size_t i=0;i<ZPT_COUNT;++i) bank_a[i]=initial(i);
    CHECK(ztx_init(&tx,bank_a,bank_b,UINT16_C(0xf800),128,256));
    CHECK(ztx_committed_frame(&tx,frame_a));
    CHECK(zpub_init(&pub,frame_a,frame_b,frame_c,128,256));
    CHECK(zpub_acquire(&pub,&old) && frame_ok(&old,0));
    CHECK(!zpub_acquire(&pub,&extra));
    uint64_t t=ztx_stage(&tx,0,512,0,ZTX_CANONICAL,NULL,0);
    CHECK(t==1 && zpub_reserve(&pub,&tx,t,&aborted));
    CHECK(ztx_pending_frame(&tx,t,aborted.pixels));
    CHECK(zpub_abort(&pub,&tx,&aborted));
    CHECK(!zpub_commit_verified(&pub,&tx,&aborted));
    CHECK(!zpub_reserve(&pub,&tx,t,&aborted));
    CHECK(frame_ok(&old,0));
    phase_one=CreateEventW(NULL,TRUE,FALSE,NULL);
    continue_two=CreateEventW(NULL,TRUE,FALSE,NULL);
    CHECK(phase_one && continue_two);
    worker=CreateThread(NULL,0,producer,NULL,0,NULL);
    CHECK(worker);
    /* Rev 0 remains pinned during publication of revisions 2 and 3. */
    CHECK(WaitForSingleObject(phase_one,120000)==WAIT_OBJECT_0);
    CHECK(frame_ok(&old,0));
    CHECK(zpub_release(&pub,&old) && !zpub_release(&pub,&old));
    CHECK(zpub_acquire(&pub,&mid) && frame_ok(&mid,3));
    CHECK(!zpub_release(&pub,&old)); /* stale release must not unpin mid */
    extra=mid;extra.meta.tick=(extra.meta.tick+1u)%1024u;
    CHECK(!zpub_release(&pub,&extra));
    CHECK(SetEvent(continue_two));
    /* Rev 3 remains pinned during publication of revisions 4 and 5. */
    CHECK(WaitForSingleObject(worker,120000)==WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(worker,&result) && result==0);
    CHECK(frame_ok(&mid,3));
    CHECK(zpub_release(&pub,&mid));
    CHECK(zpub_acquire(&pub,&last) && frame_ok(&last,5));
    CHECK(zpub_release(&pub,&last));
    CHECK(tx.revision==5 && tx.pending==0);
    CHECK(memcmp(tx.active.canonical,bank_a,(size_t)ZPT_COUNT*sizeof(uint16_t))==0);
    for(size_t i=0;i<ZPT_COUNT;++i) CHECK(tx.active.canonical[i]==initial(i));
    puts("PUBLICATION_REGRESSIONS_PASS (two native owners; full immutable frame checks)");
    rc=0;
done:
    /* Let a waiting producer retire before handles/static buffers go away. */
    if(continue_two) (void)SetEvent(continue_two);
    if(worker) { (void)WaitForSingleObject(worker,INFINITE);CloseHandle(worker); }
    if(continue_two) CloseHandle(continue_two);
    if(phase_one) CloseHandle(phase_one);
    return rc;
}
#undef CHECK
