/* Independent headless native C17 control checks, no GPU or window. */
#include <stdio.h>
#include <string.h>
#include "zeta_control.h"

static uint16_t canonical[ZPT_COUNT],original[ZPT_COUNT],
    frame[ZPT_COUNT],desired[ZPT_COUNT],delta[ZPT_COUNT],scratch[ZPT_COUNT];

#define CHECK(expr) do { if(!(expr)) { \
    fprintf(stderr,"CONTROL_FAIL line=%d expression=%s\n",__LINE__,#expr); \
    return 1; } } while(0)

int main(void) {
    ZctlState s={0};
    const uint16_t protect=UINT16_C(0xf800);
    for(size_t i=0;i<ZPT_COUNT;++i)
        original[i]=(uint16_t)(i*40503u+17u*(i/ZPT_SIDE));
    memcpy(canonical,original,sizeof(canonical));
    CHECK(zctl_init(&s,canonical,protect,128,256));
    CHECK(zctl_render(&s,frame));
    CHECK(!zctl_set(&s,1025,0) && s.tick==128 && s.bend==256);
    CHECK(zctl_render(&s,scratch));
    CHECK(memcmp(frame,scratch,sizeof(frame))==0);

    /* Independent forward fixture (-540,-540) -> (30,-494). */
    ZptPoint source={-540,-540},visible={30,-494};
    size_t i=zpt_index(source),p=zpt_index(visible);
    ZctlEvent e={0,0};
    CHECK(zctl_xor_at(&s,p,UINT16_C(0x003f),&e));
    CHECK(e.canonical_index==i && e.xor_mask==UINT16_C(0x003f));
    CHECK(canonical[i]==(uint16_t)(original[i]^UINT16_C(0x003f)));
    CHECK(zctl_render(&s,scratch));
    for(size_t j=0;j<ZPT_COUNT;++j)
        CHECK(scratch[j]==(uint16_t)(frame[j]^(j==p?UINT16_C(0x003f):0)));
    CHECK(!zctl_xor_at(&s,p,UINT16_C(0x8000),&e));
    CHECK(e.canonical_index==i && e.xor_mask==UINT16_C(0x003f));
    CHECK(!zctl_xor_at(&s,ZPT_COUNT,1,&e));
    CHECK(!zctl_replay(&s,(ZctlEvent){ZPT_COUNT,1}));

    /* Time/bend may change; a retained canonical event still undoes. */
    CHECK(zctl_set(&s,769,-255));
    CHECK(zctl_replay(&s,e));
    CHECK(memcmp(canonical,original,sizeof(canonical))==0);

    /* Incremental transport must agree with the baseline-render path. */
    CHECK(zctl_render(&s,frame));
    ZptMap old=s.map;
    CHECK(zctl_set(&s,255,193));
    CHECK(zctl_reframe(&old,&s.map,frame,scratch));
    CHECK(zctl_render(&s,frame));
    CHECK(memcmp(frame,scratch,sizeof(frame))==0);

    /* Arbitrary full target with identical protected bits. */
    for(size_t j=0;j<ZPT_COUNT;++j) {
        uint16_t a=(uint16_t)((j*25173u+17u)&UINT16_C(0x07ff));
        desired[j]=(uint16_t)(frame[j]^a);
        delta[j]=UINT16_C(0xa55a);
    }
    desired[ZPT_COUNT-1]^=UINT16_C(0x8000);
    CHECK(!zctl_prepare_target(&s,desired,delta));
    CHECK(memcmp(canonical,original,sizeof(canonical))==0);
    for(size_t j=0;j<ZPT_COUNT;++j) CHECK(delta[j]==UINT16_C(0xa55a));
    desired[ZPT_COUNT-1]^=UINT16_C(0x8000);
    CHECK(zctl_prepare_target(&s,desired,delta));
    delta[ZPT_COUNT-1]^=UINT16_C(0x8000);
    CHECK(!zctl_apply_delta(&s,delta));
    CHECK(memcmp(canonical,original,sizeof(canonical))==0);
    delta[ZPT_COUNT-1]^=UINT16_C(0x8000);
    CHECK(zctl_apply_delta(&s,delta));
    CHECK(zctl_render(&s,frame));
    CHECK(memcmp(frame,desired,sizeof(frame))==0);
    for(size_t j=0;j<ZPT_COUNT;++j)
        CHECK((canonical[j]&protect)==(original[j]&protect));

    /* Full-field undo after arbitrary control changes. */
    CHECK(zctl_set(&s,512,-256));
    CHECK(zctl_set(&s,1024,256));
    CHECK(zctl_apply_delta(&s,delta));
    CHECK(memcmp(canonical,original,sizeof(canonical))==0);
    CHECK(zctl_render(&s,frame));
    CHECK(memcmp(frame,original,sizeof(frame))==0);

    puts("CONTROL_REGRESSIONS_PASS (full CPU fields; not a GPU/timing pass)");
    return 0;
}
