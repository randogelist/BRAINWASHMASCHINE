#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

#define MAX_PRIMES 32u
#define MAX_MATRIX 6u

typedef struct { uint64_t num, den; } Fraction;

static uint64_t gcd_u64(uint64_t a, uint64_t b) {
    while (b) { uint64_t r=a%b; a=b; b=r; }
    return a;
}

static int checked_mul_u64(uint64_t a, uint64_t b, uint64_t *out) {
    if (!out || (a && b>UINT64_MAX/a)) return 0;
    *out=a*b; return 1;
}

static int pow_u64_checked(uint64_t a, uint32_t e, uint64_t *out) {
    uint64_t r=1u;
    if (!out) return 0;
    while (e) {
        if (e&1u) { if (!checked_mul_u64(r,a,&r)) return 0; }
        e>>=1u;
        if (e && !checked_mul_u64(a,a,&a)) return 0;
    }
    *out=r; return 1;
}

static uint64_t add_mod(uint64_t a, uint64_t b, uint64_t m) {
    a%=m; b%=m;
    return a>=m-b ? a-(m-b) : a+b;
}

static uint64_t mul_mod(uint64_t a, uint64_t b, uint64_t m) {
    uint64_t r=0u;
    if (!m) return 0u;
    a%=m; b%=m;
    while (b) {
        if (b&1u) r=add_mod(r,a,m);
        b>>=1u;
        if (b) a=add_mod(a,a,m);
    }
    return r;
}

static uint64_t pow_mod(uint64_t a, uint64_t e, uint64_t m) {
    uint64_t r=m?1u%m:0u;
    if (!m) return 0u;
    a%=m;
    while (e) {
        if (e&1u) r=mul_mod(r,a,m);
        e>>=1u;
        if (e) a=mul_mod(a,a,m);
    }
    return r;
}

static int is_prime_u64(uint64_t n) {
    if (n<2u) return 0;
    if (!(n&1u)) return n==2u;
    if (n%3u==0u) return n==3u;
    for (uint64_t d=5u; d<=n/d; d+=6u)
        if (n%d==0u || n%(d+2u)==0u) return 0;
    return 1;
}

static size_t primes_leq(uint32_t limit, uint32_t *out, size_t cap) {
    size_t n=0u;
    for (uint32_t x=2u;x<=limit;++x) {
        if (!is_prime_u64(x)) continue;
        if (!out || n>=cap) return 0u;
        out[n++]=x;
    }
    return n;
}

static int phase_k1(uint32_t p, Fraction *out) {
    uint32_t ps[MAX_PRIMES];
    size_t count;
    uint64_t modulus=1u;
    if (!out || !is_prime_u64(p)) return 0;
    count=primes_leq(p,ps,MAX_PRIMES);
    if (!count) return 0;
    for (size_t i=0u;i<count;++i) {
        uint64_t power,factor;
        if (!pow_u64_checked(ps[i],3u,&power) || power<=1u) return 0;
        factor=power-1u;
        if (!checked_mul_u64(modulus,factor,&modulus)) return 0;
    }
    uint64_t numerator=1u%modulus;
    for (size_t i=0u;i<count;++i)
        numerator=mul_mod(numerator,pow_mod(ps[i],3u,modulus),modulus);
    numerator=mul_mod(numerator,p,modulus);
    if (!numerator) { out->num=0u; out->den=1u; return 1; }
    uint64_t g=gcd_u64(numerator,modulus);
    out->num=numerator/g; out->den=modulus/g;
    return 1;
}

static int lcm_u64(uint64_t a, uint64_t b, uint64_t *out) {
    if (!a || !b || !out) return 0;
    return checked_mul_u64(a/gcd_u64(a,b),b,out);
}

static int common_residues(const Fraction *f, size_t n, uint64_t *D, uint64_t *r) {
    uint64_t d=1u;
    if (!f || !n || !D || !r) return 0;
    for (size_t i=0u;i<n;++i) if (!lcm_u64(d,f[i].den,&d)) return 0;
    for (size_t i=0u;i<n;++i) {
        uint64_t scale=d/f[i].den;
        if (!checked_mul_u64(f[i].num,scale,&r[i])) return 0;
        r[i]%=d;
    }
    *D=d; return 1;
}

static int exact_order(uint64_t root, uint64_t order, uint64_t prime) {
    if (!order || pow_mod(root,order,prime)!=1u) return 0;
    uint64_t rem=order;
    for (uint64_t f=2u; f<=rem/f; ++f) {
        if (rem%f) continue;
        if (pow_mod(root,order/f,prime)==1u) return 0;
        while (rem%f==0u) rem/=f;
    }
    if (rem>1u && pow_mod(root,order/rem,prime)==1u) return 0;
    return 1;
}

static int determinant_mod(const uint64_t *input, size_t n, uint64_t p, uint64_t *det_out) {
    uint64_t a[MAX_MATRIX*MAX_MATRIX];
    uint64_t det=1u;
    if (!input || !det_out || !n || n>MAX_MATRIX || !is_prime_u64(p)) return 0;
    for (size_t i=0u;i<n*n;++i) a[i]=input[i]%p;
    for (size_t c=0u;c<n;++c) {
        size_t pivot=c;
        while (pivot<n && a[pivot*n+c]==0u) ++pivot;
        if (pivot==n) { *det_out=0u; return 1; }
        if (pivot!=c) {
            for (size_t j=c;j<n;++j) {
                uint64_t t=a[c*n+j]; a[c*n+j]=a[pivot*n+j]; a[pivot*n+j]=t;
            }
            det=det? p-det:0u;
        }
        uint64_t pv=a[c*n+c];
        det=mul_mod(det,pv,p);
        uint64_t inv=pow_mod(pv,p-2u,p);
        for (size_t row=c+1u;row<n;++row) {
            uint64_t factor=mul_mod(a[row*n+c],inv,p);
            for (size_t j=c;j<n;++j) {
                uint64_t sub=mul_mod(factor,a[c*n+j],p);
                uint64_t value=a[row*n+j];
                a[row*n+j]=value>=sub?value-sub:value+p-sub;
            }
        }
    }
    *det_out=det; return 1;
}

static uint64_t inv_mod(uint64_t a, uint64_t p) { return pow_mod(a,p-2u,p); }

static void build_mixed5(const uint32_t *rows, const uint64_t *res, uint64_t root,
                         uint64_t p, uint64_t *out) {
    uint64_t i2=inv_mod(2u,p),i4=inv_mod(4u,p);
    for (size_t i=0u;i<5u;++i) {
        uint64_t z=pow_mod(root,res[i],p);
        out[i*5u+0u]=1u;
        out[i*5u+1u]=z;
        out[i*5u+2u]=mul_mod(z,z,p);
        out[i*5u+3u]=rows[i]==3u?p-1u:i2;
        out[i*5u+4u]=rows[i]==5u?p-1u:i4;
    }
}

static void build_formal6(const uint32_t *rows, const uint64_t *res, uint64_t root,
                          uint64_t p, uint64_t x2, uint64_t x3, uint64_t *out) {
    uint64_t i2=inv_mod(2u,p),i4=inv_mod(4u,p);
    for (size_t i=0u;i<6u;++i) {
        uint64_t z=pow_mod(root,res[i],p), innovation;
        if (rows[i]==2u) innovation=(x3+p-1u)%p;
        else if (rows[i]==3u || rows[i]==7u) innovation=(x2+p-1u)%p;
        else innovation=p-1u;
        out[i*6u+0u]=1u;
        out[i*6u+1u]=z;
        out[i*6u+2u]=mul_mod(z,z,p);
        out[i*6u+3u]=rows[i]==3u?p-1u:i2;
        out[i*6u+4u]=rows[i]==5u?p-1u:i4;
        out[i*6u+5u]=innovation;
    }
}

static int check_phases(const uint32_t *rows, size_t n, const uint64_t *nums,
                        const uint64_t *dens, uint64_t expected_D,
                        const uint64_t *expected_res) {
    Fraction f[6]; uint64_t res[6],D;
    for (size_t i=0u;i<n;++i) {
        if (!phase_k1(rows[i],&f[i]) || f[i].num!=nums[i] || f[i].den!=dens[i]) return 0;
    }
    if (!common_residues(f,n,&D,res) || D!=expected_D) return 0;
    for (size_t i=0u;i<n;++i) if (res[i]!=expected_res[i]) return 0;
    return 1;
}

int main(void) {
    static const uint32_t rows5[5]={2u,3u,5u,7u,11u};
    static const uint64_t nums5[5]={2u,51u,2770u,6113u,121409u};
    static const uint64_t dens5[5]={7u,91u,2821u,15314u,581932u};
    static const uint64_t res5[5]={1163864u,2282964u,3999880u,1626058u,849863u};
    static const uint32_t rows6[6]={2u,3u,5u,7u,11u,13u};
    static const uint64_t nums6[6]={2u,51u,2770u,6113u,121409u,20227505u};
    static const uint64_t dens6[6]={7u,91u,2821u,15314u,581932u,32767248u};
    static const uint64_t res6[6]={851948448u,1671129648u,2927912160u,1190274456u,622099716u,1840702955u};
    uint64_t m5[25],m5star[25],m6[36];
    uint64_t det5,det5star,detg5,c,a,b,t;

    if (!check_phases(rows5,5u,nums5,dens5,4073524u,res5)) return EXIT_FAILURE;
    if (!is_prime_u64(12220573u) || !exact_order(8u,4073524u,12220573u)) return EXIT_FAILURE;
    build_mixed5(rows5,res5,8u,12220573u,m5);
    build_mixed5(rows5,res5,inv_mod(8u,12220573u),12220573u,m5star);
    if (!determinant_mod(m5,5u,12220573u,&det5) || det5!=4848546u) return EXIT_FAILURE;
    if (!determinant_mod(m5star,5u,12220573u,&det5star) || det5star!=3850853u) return EXIT_FAILURE;
    detg5=mul_mod(mul_mod(det5,det5star,12220573u),
                  inv_mod(pow_mod(5u,5u,12220573u),12220573u),12220573u);
    if (detg5!=6278579u) return EXIT_FAILURE;

    if (!check_phases(rows6,6u,nums6,dens6,2981819568u,res6)) return EXIT_FAILURE;
    if (!is_prime_u64(11927278273u) || !exact_order(10000u,2981819568u,11927278273u)) return EXIT_FAILURE;
    build_formal6(rows6,res6,10000u,11927278273u,0u,0u,m6);
    if (!determinant_mod(m6,6u,11927278273u,&c) || c!=0u) return EXIT_FAILURE;
    build_formal6(rows6,res6,10000u,11927278273u,1u,0u,m6);
    if (!determinant_mod(m6,6u,11927278273u,&t)) return EXIT_FAILURE;
    a=(t+11927278273u-c)%11927278273u;
    build_formal6(rows6,res6,10000u,11927278273u,0u,1u,m6);
    if (!determinant_mod(m6,6u,11927278273u,&t)) return EXIT_FAILURE;
    b=(t+11927278273u-c)%11927278273u;
    if (a!=7959225385u || b!=3077576999u) return EXIT_FAILURE;
    build_formal6(rows6,res6,10000u,11927278273u,2u,3u,m6);
    if (!determinant_mod(m6,6u,11927278273u,&t) || t!=1296625221u) return EXIT_FAILURE;
    if ((mul_mod(2u,a,11927278273u)+mul_mod(3u,b,11927278273u))%11927278273u!=t)
        return EXIT_FAILURE;

    puts("PASS mixed growth/log symbols: 5-row full rank and 6-row determinant polynomial");
    return EXIT_SUCCESS;
}
