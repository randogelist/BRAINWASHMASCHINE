#ifndef ZG_HANKEL_H
#define ZG_HANKEL_H

/* Candidate 12, host preparation only. Compute once per order N.
   Signed magnitude with 32 integral bits and 384 fractional bits (512 in
   the audit build). Products truncate toward zero, error < 1 unit in the
   last place. Values stay small: ||H||_2 <= trace(H) < 0.22, orthogonal
   factors have norm 1, and all reciprocals here are below 6. */
#include <stdint.h>
#include <math.h>

#ifdef ZG_HANKEL_EXTENDED
enum { ZGH_F = 16 };
#else
enum { ZGH_F = 12 };
#endif
enum { ZGH_MAX = 16, ZGH_MOMENTS = 2*ZGH_MAX-1 };
enum { ZGH_L = ZGH_F+1, ZGH_K = ZGH_F*32-32 };

typedef struct { uint32_t v[ZGH_L]; unsigned neg; } ZghNum;
typedef struct { ZghNum m[ZGH_MAX][ZGH_MAX]; } ZghMatrix;
typedef struct {
    double eigenvalues[ZGH_MAX], trace, max_residual, max_orthogonality, trace_error;
    unsigned sweeps;
} ZghAudit;

static inline ZghNum zgh_bit(unsigned b) {
    ZghNum x = {{0},0};
    x.v[b/32] = UINT32_C(1) << (b%32);
    return x;
}

static inline ZghNum zgh_from_double(double a) {
    ZghNum x = {{0},a<0.};
    a = fabs(a);
    for (int j=ZGH_F;j>=0 && a!=0.;--j) {
        x.v[j]=(uint32_t)a;
        a=(a-x.v[j])*0x1p32;
    }
    return x;
}

/* Round directly to nearest binary64, ties to even. Nonzero fixed-point
   values here are normal doubles. Track the guard bit and lower bits even
   when a conversion via long double could round twice. */
static inline double zgh_float(ZghNum x) {
    int b=ZGH_L*32-1;
    while (b>=0 && !(x.v[b/32]>>(b%32))) --b;
    if (b<0) return 0.;
    int shift=b>52 ? b-52 : 0;
    uint64_t mantissa=0;
    for (;b>=shift;--b)
        mantissa=(mantissa<<1)|((x.v[b/32]>>(b%32))&1u);
    if (b>=0 && ((x.v[b/32]>>(b%32))&1u)) {
        uint32_t sticky=x.v[b/32]&((UINT32_C(1)<<(b%32))-1u);
        for (int j=0;j<b/32;++j) sticky|=x.v[j];
        if (sticky || (mantissa&1u)) ++mantissa;
    }
    double v=ldexp((double)mantissa,shift-32*ZGH_F);
    return x.neg ? -v : v;
}

static inline ZghNum zgh_neg(ZghNum a) {
    a.neg ^= 1u;
    return a;
}

static inline int zgh_cmp_abs(ZghNum x,ZghNum y) {
    for (int j=ZGH_F;j>=0;--j)
        if (x.v[j]!=y.v[j]) return x.v[j]>y.v[j] ? 1 : -1;
    return 0;
}

static inline ZghNum zgh_add(ZghNum x,ZghNum y) {
    uint64_t carry=0;
    if (x.neg==y.neg) {
        for (int i=0;i<ZGH_L;++i) {
            uint64_t w=(uint64_t)x.v[i]+y.v[i]+carry;
            x.v[i]=(uint32_t)w;
            carry=w>>32;
        }
    } else {
        if (zgh_cmp_abs(x,y)<0) {ZghNum t=x; x=y; y=t;}
        for (int i=0;i<ZGH_L;++i) {
            uint64_t w=(uint64_t)x.v[i]-y.v[i]-carry;
            x.v[i]=(uint32_t)w;
            carry=w>>63;
        }
    }
    return x;
}

static inline ZghNum zgh_sub(ZghNum x,ZghNum y) {
    return zgh_add(x,zgh_neg(y));
}

static inline ZghNum zgh_mul(ZghNum x,ZghNum y) {
    uint32_t t[2*ZGH_L]={0};
    for (int i=0;i<ZGH_L;++i) {
        if (!x.v[i]) continue;
        uint64_t carry=0;
        for (int j=0;j<ZGH_L;++j) {
            uint64_t w=(uint64_t)x.v[i]*y.v[j]+t[i+j]+carry;
            t[i+j]=(uint32_t)w;
            carry=w>>32;
        }
        t[i+ZGH_L]=(uint32_t)carry;
    }
    for (int i=0;i<ZGH_L;++i) x.v[i]=t[i+ZGH_F];
    x.neg ^= y.neg;
    return x;
}

static inline ZghNum zgh_scale(ZghNum x,uint32_t k) {
    uint64_t carry=0;
    for (int i=0;i<ZGH_L;++i) {
        uint64_t w=(uint64_t)x.v[i]*k+carry;
        x.v[i]=(uint32_t)w;
        carry=w>>32;
    }
    return x;
}

static inline ZghNum zgh_divide(ZghNum x,uint32_t k) {
    uint64_t rest=0;
    for (int i=ZGH_F;i>=0;--i) {
        uint64_t w=(rest<<32)|x.v[i];
        x.v[i]=(uint32_t)(w/k);
        rest=w%k;
    }
    return x;
}

static inline ZghNum zgh_inverse(ZghNum a) {
    ZghNum r=zgh_from_double(1./zgh_float(a));
    const ZghNum two=zgh_bit(32*ZGH_F+1);
    for (int k=0;k<4;++k) r=zgh_mul(r,zgh_sub(two,zgh_mul(a,r)));
    return r;
}

/* F_s = 2^-s - 3^-s + ... . Euler's K-term transform is the mean
   of the first J-term alternating sums for J ~ Binomial(K,1/2).
   Thus term j (starting at 0) has weight P(J>j), computed exactly here.
   The omitted tail is <= 2^(-K-s): the k-th alternating difference of
   n^-s at 2 lies in [0,2^-s] by complete monotonicity.
   delta = (2^(1-s)-F_s)/(1-2^(1-s)), so no rounded zeta minus 1.
   F_s accumulates at most 4K fixed-point ulps of division error. */
static inline void zgh_moments(unsigned count,ZghNum *moment) {
    const ZghNum one=zgh_bit(32*ZGH_F);
    ZghNum prob=zgh_bit(32*ZGH_F-ZGH_K),w=one;
    for (unsigned j=0;j<count;++j) moment[j]=(ZghNum){{0},0};
    for (unsigned i=0;i<ZGH_K;++i) {
        unsigned n=i+2;
        w=zgh_sub(w,prob);
        prob=zgh_divide(zgh_scale(prob,ZGH_K-i),i+1);
        ZghNum x=zgh_divide(w,n*n*n);
        if (i&1) x=zgh_neg(x);
        for (unsigned j=0;j<count;++j) {
            moment[j]=zgh_add(moment[j],x);
            x=zgh_divide(x,n*n);
        }
    }
    for (unsigned j=0;j<count;++j) {
        ZghNum a=zgh_bit(32*ZGH_F-2*j-2);
        moment[j]=zgh_mul(zgh_sub(a,moment[j]),zgh_inverse(zgh_sub(one,a)));
    }
}

static inline void zgh_rotate(ZghNum *x,ZghNum *y,ZghNum c,ZghNum s) {
    ZghNum a=*x,b=*y;
    *x=zgh_sub(zgh_mul(c,a),zgh_mul(s,b));
    *y=zgh_add(zgh_mul(s,a),zgh_mul(c,b));
}

/* One symmetric Jacobi rotation. A binary64 tangent is enough to shrink
   each pivot. Normalize that tangent at full precision by Newton steps.
   Rotate the full 2x2 block and retain the true off-diagonal remainder. */
static inline void zgh_step(unsigned n,ZghMatrix *a,ZghMatrix *v,unsigned p,unsigned q) {
    double d=0.5*zgh_float(zgh_sub(a->m[q][q],a->m[p][p]));
    double b=zgh_float(a->m[p][q]);
    double u=b/(d+copysign(hypot(d,b),d));
    ZghNum t=zgh_from_double(u),one=zgh_bit(32*ZGH_F);
    ZghNum g=zgh_add(one,zgh_mul(t,t)),three=zgh_scale(one,3);
    ZghNum c=zgh_from_double(1./sqrt(1.+u*u));
    for (int k=0;k<4;++k) {
        ZghNum correction=zgh_sub(three,zgh_mul(g,zgh_mul(c,c)));
        c=zgh_divide(zgh_mul(c,correction),2);
    }
    ZghNum s=zgh_mul(c,t);
    for (unsigned i=0;i<n;++i) {
        zgh_rotate(&v->m[i][p],&v->m[i][q],c,s);
        if (i==p || i==q) continue;
        zgh_rotate(&a->m[i][p],&a->m[i][q],c,s);
        a->m[p][i]=a->m[i][p]; a->m[q][i]=a->m[i][q];
    }
    ZghNum x=a->m[p][p],y=a->m[p][q],z=y,h=a->m[q][q];
    zgh_rotate(&x,&y,c,s); zgh_rotate(&z,&h,c,s);
    zgh_rotate(&x,&z,c,s); zgh_rotate(&y,&h,c,s);
    a->m[p][p]=x; a->m[q][q]=h;
    a->m[p][q]=a->m[q][p]=y;
}

static inline int zgh_solve(unsigned n,double *angles,ZghAudit *audit) {
    if (!angles || n<1 || n>ZGH_MAX) return 0;
    ZghNum h[ZGH_MOMENTS],trace={{0},0},one=zgh_bit(32*ZGH_F);
    ZghMatrix a={0},v={0};
    ZghAudit r={0};
    zgh_moments(2*n-1,h);
    for (unsigned i=0;i<n;++i) {
        v.m[i][i]=one;
        trace=zgh_add(trace,h[i+i]);
        for (unsigned j=0;j<n;++j) a.m[i][j]=h[i+j];
    }
    r.trace=zgh_float(trace);
    if (!(r.trace>0.20 && r.trace<0.22)) return 0;
    const ZghNum threshold=zgh_bit(32);
    for (r.sweeps=0;r.sweeps<32;++r.sweeps) {
        unsigned changed=0;
        for (unsigned p=0;p<n;++p) for (unsigned q=p+1;q<n;++q) {
            if (zgh_cmp_abs(a.m[p][q],threshold)<=0) continue;
            zgh_step(n,&a,&v,p,q);
            ++changed;
        }
        if (!changed) break;
    }
    if (r.sweeps==32) return 0;
    ZghNum values[ZGH_MAX],total={{0},0};
    for (unsigned i=0;i<n;++i) {
        ZghNum e=a.m[i][i];
        total=zgh_add(total,e);
        for (unsigned j=0;j<n;++j) {
            ZghNum err=zgh_neg(zgh_mul(e,v.m[j][i]));
            ZghNum orth={{0},0};
            for (unsigned k=0;k<n;++k) {
                err=zgh_add(err,zgh_mul(h[j+k],v.m[k][i]));
                orth=zgh_add(orth,zgh_mul(v.m[k][i],v.m[k][j]));
            }
            if (i==j) orth=zgh_sub(orth,one);
            r.max_residual=fmax(r.max_residual,fabs(zgh_float(err)));
            r.max_orthogonality=fmax(r.max_orthogonality,fabs(zgh_float(orth)));
        }
        if (e.neg || zgh_cmp_abs(e,threshold)<=0) return 0;
        unsigned j=i;
        for (;j && zgh_cmp_abs(e,values[j-1])>0;--j) values[j]=values[j-1];
        values[j]=e;
    }
    r.trace_error=fabs(zgh_float(zgh_sub(total,trace)));
    double limit=0x1p8*zgh_float(threshold);
    if (r.trace_error>limit || r.max_residual>limit || r.max_orthogonality>limit)
        return 0;
    /* The least value must dominate the residual, orthogonality error
       and moment truncation by a wide margin. No clipping. */
    if (!(zgh_float(values[n-1])>1024.*limit)) return 0;
    static const uint32_t pi_fraction[16]={
        0x243f6a88u,0x85a308d3u,0x13198a2eu,0x03707344u,0xa4093822u,
        0x299f31d0u,0x082efa98u,0xec4e6c89u,0x452821e6u,0x38d01377u,
        0xbe5466cfu,0x34e90c6cu,0xc0ac29b7u,0xc97c50ddu,0x3f84d5b5u,0xb5470917u
    };
    ZghNum pi=zgh_scale(one,3);
    for (int i=0;i<ZGH_F;++i) pi.v[ZGH_F-1-i]=pi_fraction[i];
    ZghNum factor=zgh_mul(zgh_scale(pi,2),zgh_inverse(trace));
    for (unsigned i=0;i<n;++i) {
        r.eigenvalues[i]=zgh_float(values[i]);
        angles[i]=zgh_float(zgh_mul(factor,values[i]));
    }
    if (audit) *audit=r;
    return 1;
}

/* Frozen binary64 radians. The triangular table is the exact hexadecimal
   output of test_zg_hankel.c at 512 fractional bits. The test recomputes
   all 136 values and independently brackets the ordered eigenangles.
   One small copy per order keeps the eigensolver out of renderer startup.
   The caller supplies n doubles. No trailing entries are written. */
static inline int zg_hankel_angles(unsigned n,double *angles) {
    static const double radians[]={
        /* N=1 */
        0x1.921fb54442d18p+2,
        /* N=2 */
        0x1.8f2a31e716883p+2,0x1.7ac1ae9624a9fp-5,
        /* N=3 */
        0x1.8ee6b5f53b4fcp+2,0x1.9baa649a14137p-5,0x1.aa85d3599f468p-14,
        /* N=4 */
        0x1.8ee1e0fed90f7p+2,0x1.9df7fadc38e0cp-5,0x1.e3f207b3cb0b6p-14,
        0x1.76a6722658a96p-24,
        /* N=5 */
        0x1.8ee18f49ebb04p+2,0x1.9e1e670381db4p-5,0x1.e8bec9007e064p-14,
        0x1.b5f67973e5e0cp-24,0x1.2fd6337ed1b11p-35,
        /* N=6 */
        0x1.8ee18a0f95c06p+2,0x1.9e20d8318cd7dp-5,0x1.e91544de97d29p-14,
        0x1.bbe6fd0e60ba6p-24,0x1.6b231a5876250p-35,0x1.00b04523f3162p-47,
        /* N=7 */
        0x1.8ee189bb157dfp+2,0x1.9e20ff8ba1824p-5,0x1.e91af486e6c6dp-14,
        0x1.bc57fed02d5e9p-24,0x1.712a89d7fcb98p-35,0x1.380db864b3e1ap-47,
        0x1.ee0102617623ep-61,
        /* N=8 */
        0x1.8ee189b5c76ecp+2,0x1.9e21020332093p-5,0x1.e91b5189bae7cp-14,
        0x1.bc5f9d2aad63dp-24,0x1.71a1edada2903p-35,0x1.3e066fa54e653p-47,
        0x1.3057fe58e7dc7p-60,0x1.21dbc13798c88p-74,
        /* N=9 */
        0x1.8ee189b572630p+2,0x1.9e21022ab8a7dp-5,0x1.e91b576876d68p-14,
        0x1.bc601b37c4b2ap-24,0x1.71aa21bcaa6e2p-35,0x1.3e8058bd72986p-47,
        0x1.36d07ad3a5841p-60,0x1.690e36cfa05cfp-74,0x1.b5be09e394d01p-89,
        /* N=10 */
        0x1.8ee189b56d111p+2,0x1.9e21022d3171bp-5,0x1.e91b57c6ca6a4p-14,
        0x1.bc602336dab2cp-24,0x1.71aaaaab3778ap-35,0x1.3e88d931d919cp-47,
        0x1.3757c84a075e7p-60,0x1.71619f82d473fp-74,0x1.1316a510d69c5p-88,
        0x1.bc397e90d8313p-104,
        /* N=11 */
        0x1.8ee189b56cbbfp+2,0x1.9e21022d59010p-5,0x1.e91b57ccb286dp-14,
        0x1.bc6023b7a5ef3p-24,0x1.71aab36408a9cp-35,0x1.3e89681b59263p-47,
        0x1.376154b5bdb2ep-60,0x1.72131ca5ad3ddp-74,0x1.19dade703f116p-88,
        0x1.1944e5b74faedp-103,0x1.39edfc7b77ae0p-119,
        /* N=12 */
        0x1.8ee189b56cb6ap+2,0x1.9e21022d5b7a0p-5,0x1.e91b57cd111d2p-14,
        0x1.bc6023bfb8b9cp-24,0x1.71aab3f0c578fp-35,0x1.3e89713d433eep-47,
        0x1.3761f6222435cp-60,0x1.721fc28bfdffcp-74,0x1.1a6d6d2791d04p-88,
        0x1.208fa1f64475ep-103,0x1.901709fadaa5ep-119,0x1.3e58a7a9f7843p-135,
        /* N=13 */
        0x1.8ee189b56cb64p+2,0x1.9e21022d5ba19p-5,0x1.e91b57cd17071p-14,
        0x1.bc6023c03a11dp-24,0x1.71aab3f999cb3p-35,0x1.3e8971d0d7e29p-47,
        0x1.37620079e9d01p-60,0x1.72209960b9ee9p-74,0x1.1a77f483f55c7p-88,
        0x1.212faf4c18e92p-103,0x1.9aeccb43f157dp-119,0x1.97f4b370d3721p-135,
        0x1.db1efcd242d3cp-152,
        /* N=14 */
        0x1.8ee189b56cb64p+2,0x1.9e21022d5ba41p-5,0x1.e91b57cd1765bp-14,
        0x1.bc6023c042289p-24,0x1.71aab3fa274d4p-35,0x1.3e8971da1bb2ep-47,
        0x1.3762012141f8fp-60,0x1.7220a72c549c8p-74,0x1.1a78a80ec435dp-88,
        0x1.213b430edffd3p-103,0x1.9bdd502f84f27p-119,0x1.a36b03e265073p-135,
        0x1.31e37b6bb21d1p-151,0x1.0aa528dc4939bp-168,
        /* N=15 */
        0x1.8ee189b56cb64p+2,0x1.9e21022d5ba43p-5,0x1.e91b57cd176bap-14,
        0x1.bc6023c042aa0p-24,0x1.71aab3fa30271p-35,0x1.3e8971dab03b4p-47,
        0x1.3762012bc4e76p-60,0x1.7220a80bc340fp-74,0x1.1a78b39bc8af4p-88,
        0x1.213c0924f2337p-103,0x1.9beed02d9f547p-119,0x1.a46bf021538f6p-135,
        0x1.3ac1f94593a54p-151,0x1.58c7ef02a6171p-168,0x1.cac104be61d4dp-186,
        /* N=16 */
        0x1.8ee189b56cb64p+2,0x1.9e21022d5ba43p-5,0x1.e91b57cd176c0p-14,
        0x1.bc6023c042b22p-24,0x1.71aab3fa30b4cp-35,0x1.3e8971dab985ep-47,
        0x1.3762012c6d768p-60,0x1.7220a819cdc1ap-74,0x1.1a78b45706acbp-88,
        0x1.213c15e89af69p-103,0x1.9beffc790fd7ep-119,0x1.a47eba02ce4bdp-135,
        0x1.3b8a74d8fcb77p-151,0x1.630daf30b3475p-168,0x1.29b17ea0ef488p-185,
        0x1.337eccceddc9fp-203
    };
    _Static_assert(sizeof radians/sizeof *radians==ZGH_MAX*(ZGH_MAX+1)/2,"Hankel angle count");
    if (!angles || n<1 || n>ZGH_MAX) return 0;
    for (unsigned j=0;j<n;++j) angles[j]=radians[n*(n-1)/2+j];
    return 1;
}

#endif
