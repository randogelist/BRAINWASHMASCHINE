/* zeta-pixel-hip-v1. Standalone AMD device source. No includes, math,
 * interpolation, or floating point. Host supplies four signed-16 tables.
 * Each inverse map is exactly equivalent to the C17 reference.
 */
static __attribute__((device)) inline int center(int a) {
    // All callers have -1408 <= a <= 1408.
    if(a < -540) return a+1080;
    if(a >= 540) return a-1080;
    return a;
}
static __attribute__((device)) inline unsigned inverse_index(unsigned i,
        const short *table,unsigned q) {
    unsigned row=i/1080u,col=i-row*1080u;
    int x=(int)col-540, y=row?540-(int)row:-540;
    x=center(x+table[y+540]); // k-h if q=0, otherwise k
    if(q==1) {
        int old=x;x=y;y=center(-old);
    } else if(q==2) {
        x=center(-x);y=center(-y);
    } else if(q==3) {
        int old=x;x=center(-y);y=old;
    }
    if(q) x=center(x-table[1080+y+540]); // -h
    y=center(y-table[2160+x+540]);       // -v
    x=center(x-table[3240+y+540]);       // -(h+k)
    unsigned r=(unsigned)(540-y);
    if(r==1080u) r=0;
    return r*1080u+(unsigned)(x+540);
}
extern "C" __attribute__((global))
void zpt_index_probe(const short *table,unsigned q,unsigned *indices) {
    unsigned i=128u*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if(i<1166400u) indices[i]=inverse_index(i,table,q);
}
extern "C" __attribute__((global))
void zpt_gather565(const short *table,unsigned q,const unsigned short *src,
                   unsigned short *dst) {
    unsigned i=128u*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if(i<1166400u) dst[i]=src[inverse_index(i,table,q)];
}

/* Sparse absolute repair: exactly one lane owns each distinct aligned
 * pair. The host validates the sorted, unique pair list. The probe is
 * a separate kernel on the same stream, after all stores complete.
 */
static_assert(sizeof(unsigned long long)==8 && sizeof(unsigned short)==2,
              "packed RGB565 repair ABI");
extern "C" __attribute__((global))
void zpt_pair_patch(const unsigned long long *records,unsigned count,
                    unsigned short *source) {
    unsigned i=128u*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if(i>=count) return;
    unsigned long long r=records[i];
    unsigned j=(unsigned)(r>>32);
    if(j>=583200u) return;
    source[2u*j]=(unsigned short)r;
    source[2u*j+1u]=(unsigned short)(r>>16);
}
extern "C" __attribute__((global))
void zpt_pair_probe(const unsigned long long *records,unsigned count,
                    const unsigned short *source,unsigned long long *observed) {
    unsigned i=128u*__builtin_amdgcn_workgroup_id_x()+__builtin_amdgcn_workitem_id_x();
    if(i>=count) return;
    unsigned j=(unsigned)(records[i]>>32);
    if(j>=583200u) {observed[i]=~0ull;return;}
    observed[i]=((unsigned long long)j<<32) |
        ((unsigned long long)source[2u*j+1u]<<16) |
        (unsigned long long)source[2u*j];
}
