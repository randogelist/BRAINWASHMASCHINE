/* Windows filesystem checkpoint regression. Run only in fresh work dir.
 * Leaves all test artifacts, never replaces or removes a file.
 */
#include "checkpoint_files.h"

static ZbrState source,restored;
static Zjh history,recovered;
static uint16_t a[ZPT_COUNT],b[ZPT_COUNT],c[ZPT_COUNT],d[ZPT_COUNT];
static unsigned char encoded[ZCK_MAX],changed[ZCK_MAX],readback[ZCK_MAX];
#define CHECK(e) do { if(!(e)) { \
    fprintf(stderr,"CHECKPOINT_FILES_FAIL line=%d expression=%s\n",__LINE__,#e);return 1; \
    } } while(0)
static int absent(const char *path) {
    return GetFileAttributesA(path)==INVALID_FILE_ATTRIBUTES && GetLastError()==ERROR_FILE_NOT_FOUND;
}
static int raw_new(const char *path,const unsigned char *data,DWORD n) {
    HANDLE f=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE) return 0;
    DWORD wrote=0;
    int ok=WriteFile(f,data,n,&wrote,NULL) && wrote==n && FlushFileBuffers(f);
    if(!CloseHandle(f)) ok=0;
    return ok;
}
int main(void) {
    for(size_t i=0;i<ZPT_COUNT;++i) a[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
    CHECK(zbr_init(&source,a,b,UINT16_C(0xf800),255,193));
    /* Valid two-entry history with one applied entry and one redo. */
    history.length=2;history.cursor=1;
    history.entry[0].n=1;history.entry[0].item[0]=(ZtxEdit){100,1};
    history.entry[1].n=1;history.entry[1].item[0]=(ZtxEdit){100,2};
    a[100]^=1;b[100]^=1;
    size_t n=0,got=0,m=0;
    CHECK(zck_encode(&source,&history,encoded,ZCK_MAX,&n));
    CHECK(absent("saved.zck") && absent("saved.zck.partial"));
    CHECK(zcf_publish_new("saved.zck",encoded,n,readback,ZCK_MAX));
    CHECK(absent("saved.zck.partial") &&
          zcf_load("saved.zck",readback,ZCK_MAX,&got) && got==n &&
          memcmp(encoded,readback,n)==0);
    CHECK(zck_decode(readback,got,&restored,&recovered,c,d) &&
          restored.tx.revision==0 && !restored.debt.n &&
          recovered.length==2 && recovered.cursor==1 &&
          restored.tx.active.tick==255 && restored.tx.active.bend==193 &&
          memcmp(a,c,sizeof(a))==0 && memcmp(a,d,sizeof(a))==0);

    a[0]^=1;b[0]^=1;
    CHECK(zck_encode(&source,&history,changed,ZCK_MAX,&m) && m==n &&
          memcmp(encoded,changed,n)!=0);
    /* Existing destination must remain byte-identical. */
    CHECK(!zcf_publish_new("saved.zck",changed,m,readback,ZCK_MAX));
    CHECK(absent("saved.zck.partial") &&
          zcf_load("saved.zck",readback,ZCK_MAX,&got) && got==n &&
          memcmp(encoded,readback,n)==0);
    /* Pre-existing candidate is not overwritten or renamed. */
    CHECK(absent("blocked.zck") && raw_new("blocked.zck.partial",encoded,(DWORD)n));
    CHECK(!zcf_publish_new("blocked.zck",changed,m,readback,ZCK_MAX) &&
          absent("blocked.zck") &&
          zcf_load("blocked.zck.partial",readback,ZCK_MAX,&got) && got==n &&
          memcmp(encoded,readback,n)==0);
    /* Invalid input never creates a candidate. */
    changed[0]^=1;
    CHECK(!zcf_publish_new("invalid.zck",changed,m,readback,ZCK_MAX) &&
          absent("invalid.zck") && absent("invalid.zck.partial"));
    CHECK(raw_new("malformed.zck",changed,(DWORD)m));
    got=17;
    CHECK(!zcf_load("malformed.zck",readback,ZCK_MAX,&got) && got==17);
    CHECK(raw_new("truncated.zck",encoded,(DWORD)(n-1)));
    CHECK(!zcf_load("truncated.zck",readback,ZCK_MAX,&got) && got==17);
    CHECK(!zcf_load("missing.zck",readback,ZCK_MAX,&got) && got==17);
    CHECK(zcf_load("saved.zck",readback,ZCK_MAX,&got) &&
          got==n && memcmp(readback,encoded,n)==0);
    puts("CHECKPOINT_FILES_REGRESSIONS_PASS (local Windows file publication)");
    return 0;
}
#undef CHECK
