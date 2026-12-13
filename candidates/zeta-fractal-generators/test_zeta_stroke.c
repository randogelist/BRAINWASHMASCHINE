/* Native C17 stroke coverage and cross-setting undo regression.
 * No window or GPU. Full-frame backing field comparisons are explicit.
 */
#include <stdio.h>
#include "zeta_stroke.h"
static Zstroke s;
static ZbrList canonical;
static uint16_t field[ZPT_COUNT],original[ZPT_COUNT];
static unsigned char visited[ZST_SEEN_BYTES];
#define CHECK(e) do { if(!(e)) { \
    fprintf(stderr,"STROKE_FAIL line=%d expression=%s\n",__LINE__,#e);return 1; \
    } } while(0)
static int unique_and_seen(const Zstroke *z) {
    memset(visited,0,sizeof(visited));
    for(size_t j=0;j<z->covered.n;++j) {
        uint32_t i=z->covered.item[j].index;
        if(i>=ZPT_COUNT || z->covered.item[j].mask!=z->mask) return 0;
        unsigned char bit=(unsigned char)(1u<<(i%8u));
        if((visited[i/8u]&bit) || !(z->seen[i/8u]&bit)) return 0;
        visited[i/8u]|=bit;
    }
    return memcmp(visited,z->seen,sizeof(visited))==0;
}
int main(void) {
    const uint16_t mask=UINT16_C(0x001f);
    CHECK(zst_begin(&s,100,100,2,mask) && s.covered.n==13);
    CHECK(zst_extend(&s,110,100) && s.covered.n==63 && unique_and_seen(&s));
    CHECK(zst_extend(&s,100,100) && s.covered.n==63 && unique_and_seen(&s));
    CHECK(zst_extend(&s,100,100) && s.covered.n==63);
    zst_cancel(&s);
    CHECK(!s.started && s.failed && !s.covered.n && !zst_extend(&s,100,100));
    CHECK(zst_begin(&s,0,0,2,mask) && s.covered.n==6 && unique_and_seen(&s));
    CHECK(zst_begin(&s,100,100,4,mask) && s.covered.n==49);
    CHECK(zst_begin(&s,100,100,8,mask) && s.covered.n==197);
    CHECK(!zst_extend(&s,-1,100) && s.failed && !zst_extend(&s,101,100));
    CHECK(zst_begin(&s,100,100,0,mask) &&
          zst_extend(&s,110,110) && s.covered.n==11 && unique_and_seen(&s));
    CHECK(zst_begin(&s,20,500,8,mask) &&
          !zst_extend(&s,1050,500) && s.failed && s.covered.n==ZBR_MAX);
    CHECK(!zst_extend(&s,21,500));
    zst_cancel(&s);
    CHECK(!s.covered.n);
    CHECK(!zst_begin(&s,100,100,ZST_MAX_RADIUS+1,mask));
    CHECK(!zst_begin(&s,100,100,2,0));

    CHECK(zst_begin(&s,200,300,4,mask) && zst_extend(&s,220,300));
    CHECK(s.covered.n==229 && unique_and_seen(&s));
    for(size_t i=0;i<ZPT_COUNT;++i) field[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
    memcpy(original,field,sizeof(field));
    ZctlState ctrl={0};
    CHECK(zctl_init(&ctrl,field,UINT16_C(0xf800),128,256));
    ZptMap old=ctrl.map;
    CHECK(zbr_normalize(&ctrl,ZTX_DISPLAY,s.covered.item,s.covered.n,&canonical));
    CHECK(canonical.n==s.covered.n);
    for(size_t j=0;j<canonical.n;++j) {
        ZtxEdit a=canonical.item[j];
        size_t p=zpt_index(zpt_forward(&old,zpt_point(a.index)));
        CHECK(s.seen[p/8u]&(1u<<(p%8u)));
        CHECK(zctl_replay(&ctrl,(ZctlEvent){a.index,a.mask}));
    }
    /* Every displayed covered word toggles exactly once. */
    for(size_t i=0;i<ZPT_COUNT;++i) {
        size_t p=zpt_index(zpt_forward(&old,zpt_point(i)));
        uint16_t m=(s.seen[p/8u]&(1u<<(p%8u)))?mask:0;
        CHECK(field[i]==(uint16_t)(original[i]^m));
    }
    CHECK(zctl_set(&ctrl,769,-255));
    for(size_t j=0;j<canonical.n;++j)
        CHECK(zctl_replay(&ctrl,(ZctlEvent){canonical.item[j].index,canonical.item[j].mask}));
    CHECK(memcmp(field,original,sizeof(field))==0);
    puts("STROKE_REGRESSIONS_PASS (CPU coverage and canonical undo only)");
    return 0;
}
#undef CHECK
