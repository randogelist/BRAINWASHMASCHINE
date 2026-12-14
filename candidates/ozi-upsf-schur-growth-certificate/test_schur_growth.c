#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#define MOD 11927278273ULL
#define ORDER 2981819568ULL
#define ROOT 10000ULL
#define NSTRUCT 5u
#define NROWS 6u
#define MAXN 6u

static uint64_t add_mod(uint64_t a, uint64_t b, uint64_t m) {
    a %= m; b %= m;
    return a >= m - b ? a - (m - b) : a + b;
}
static uint64_t mul_mod(uint64_t a, uint64_t b, uint64_t m) {
    uint64_t r = 0u;
    if (!m) return 0u;
    a %= m; b %= m;
    while (b) {
        if (b & 1u) r = add_mod(r, a, m);
        b >>= 1u;
        if (b) a = add_mod(a, a, m);
    }
    return r;
}
static uint64_t pow_mod(uint64_t a, uint64_t e, uint64_t m) {
    uint64_t r = m ? 1u % m : 0u;
    if (!m) return 0u;
    a %= m;
    while (e) {
        if (e & 1u) r = mul_mod(r, a, m);
        e >>= 1u;
        if (e) a = mul_mod(a, a, m);
    }
    return r;
}
static uint64_t sub_mod(uint64_t a, uint64_t b, uint64_t m) {
    a %= m; b %= m;
    return a >= b ? a - b : a + m - b;
}
static int is_prime_u64(uint64_t n) {
    if (n < 2u) return 0;
    if (!(n & 1u)) return n == 2u;
    if (n % 3u == 0u) return n == 3u;
    for (uint64_t d = 5u; d <= n / d; d += 6u)
        if (n % d == 0u || n % (d + 2u) == 0u) return 0;
    return 1;
}
static int exact_order(uint64_t root, uint64_t order, uint64_t prime) {
    uint64_t rem = order;
    if (!order || pow_mod(root, order, prime) != 1u) return 0;
    for (uint64_t f = 2u; f <= rem / f; ++f) {
        if (rem % f) continue;
        if (pow_mod(root, order / f, prime) == 1u) return 0;
        while (rem % f == 0u) rem /= f;
    }
    if (rem > 1u && pow_mod(root, order / rem, prime) == 1u) return 0;
    return 1;
}
static int determinant_mod(const uint64_t *input, size_t n, uint64_t p, uint64_t *out) {
    uint64_t a[MAXN * MAXN], det = 1u;
    if (!input || !out || !n || n > MAXN) return 0;
    for (size_t i = 0; i < n * n; ++i) a[i] = input[i] % p;
    for (size_t c = 0; c < n; ++c) {
        size_t pivot = c;
        while (pivot < n && a[pivot*n+c] == 0u) ++pivot;
        if (pivot == n) { *out = 0u; return 1; }
        if (pivot != c) {
            for (size_t j = 0; j < n; ++j) {
                uint64_t t = a[c*n+j]; a[c*n+j] = a[pivot*n+j]; a[pivot*n+j] = t;
            }
            det = det ? p - det : 0u;
        }
        uint64_t pv = a[c*n+c];
        det = mul_mod(det, pv, p);
        uint64_t inv = pow_mod(pv, p - 2u, p);
        for (size_t r = c + 1u; r < n; ++r) {
            uint64_t factor = mul_mod(a[r*n+c], inv, p);
            for (size_t j = c; j < n; ++j)
                a[r*n+j] = sub_mod(a[r*n+j], mul_mod(factor, a[c*n+j], p), p);
        }
    }
    *out = det; return 1;
}
static int inverse_mod(const uint64_t *input, size_t n, uint64_t p, uint64_t *out) {
    uint64_t a[MAXN * (2u * MAXN)];
    size_t width = 2u * n;
    if (!input || !out || !n || n > MAXN) return 0;
    for (size_t r = 0; r < n; ++r) {
        for (size_t c = 0; c < n; ++c) a[r*width+c] = input[r*n+c] % p;
        for (size_t c = 0; c < n; ++c) a[r*width+n+c] = r == c ? 1u : 0u;
    }
    for (size_t c = 0; c < n; ++c) {
        size_t pivot = c;
        while (pivot < n && a[pivot*width+c] == 0u) ++pivot;
        if (pivot == n) return 0;
        if (pivot != c) for (size_t j = 0; j < width; ++j) {
            uint64_t t = a[c*width+j]; a[c*width+j] = a[pivot*width+j]; a[pivot*width+j] = t;
        }
        uint64_t inv = pow_mod(a[c*width+c], p - 2u, p);
        for (size_t j = 0; j < width; ++j) a[c*width+j] = mul_mod(a[c*width+j], inv, p);
        for (size_t r = 0; r < n; ++r) if (r != c) {
            uint64_t factor = a[r*width+c];
            for (size_t j = 0; j < width; ++j)
                a[r*width+j] = sub_mod(a[r*width+j], mul_mod(factor, a[c*width+j], p), p);
        }
    }
    for (size_t r = 0; r < n; ++r)
        for (size_t c = 0; c < n; ++c) out[r*n+c] = a[r*width+n+c];
    return 1;
}
static uint64_t row_mat_col(const uint64_t *row, const uint64_t *mat,
                            const uint64_t *col, size_t n, uint64_t p) {
    uint64_t total = 0u;
    for (size_t i = 0; i < n; ++i) {
        uint64_t inner = 0u;
        for (size_t j = 0; j < n; ++j)
            inner = add_mod(inner, mul_mod(mat[i*n+j], col[j], p), p);
        total = add_mod(total, mul_mod(row[i], inner, p), p);
    }
    return total;
}
static void build_rows(uint64_t values[NROWS][NSTRUCT], uint64_t stars[NROWS][NSTRUCT],
                       uint64_t innovation[NROWS]) {
    static const uint32_t rows[NROWS] = {2u,3u,5u,7u,11u,13u};
    static const uint64_t residues[NROWS] = {
        851948448u,1671129648u,2927912160u,1190274456u,622099716u,1840702955u
    };
    uint64_t i2 = pow_mod(2u, MOD - 2u, MOD), i4 = pow_mod(4u, MOD - 2u, MOD);
    for (size_t r = 0; r < NROWS; ++r) {
        uint64_t z = pow_mod(ROOT, residues[r], MOD), zi = pow_mod(z, MOD - 2u, MOD);
        values[r][0]=1u; values[r][1]=z; values[r][2]=mul_mod(z,z,MOD);
        values[r][3]=rows[r]==3u?MOD-1u:i2;
        values[r][4]=rows[r]==5u?MOD-1u:i4;
        stars[r][0]=1u; stars[r][1]=zi; stars[r][2]=mul_mod(zi,zi,MOD);
        stars[r][3]=values[r][3]; stars[r][4]=values[r][4];
        if (rows[r]==2u) innovation[r]=2u;
        else if (rows[r]==3u || rows[r]==7u) innovation[r]=1u;
        else innovation[r]=MOD-1u;
    }
}
static void build_gram(size_t rows, uint64_t values[NROWS][NSTRUCT],
                       uint64_t stars[NROWS][NSTRUCT], const uint64_t *z,
                       uint64_t *A, uint64_t *cr, uint64_t *cl, uint64_t *d) {
    for (size_t i=0;i<NSTRUCT*NSTRUCT;++i) A[i]=0u;
    for (size_t i=0;i<NSTRUCT;++i) cr[i]=cl[i]=0u;
    *d=0u;
    for (size_t r=0;r<rows;++r) {
        for (size_t i=0;i<NSTRUCT;++i) {
            cr[i]=add_mod(cr[i],mul_mod(stars[r][i],z[r],MOD),MOD);
            cl[i]=add_mod(cl[i],mul_mod(z[r],values[r][i],MOD),MOD);
            for (size_t j=0;j<NSTRUCT;++j)
                A[i*NSTRUCT+j]=add_mod(A[i*NSTRUCT+j],
                    mul_mod(stars[r][i],values[r][j],MOD),MOD);
        }
        *d=add_mod(*d,mul_mod(z[r],z[r],MOD),MOD);
    }
}
int main(void) {
    uint64_t v[NROWS][NSTRUCT],vs[NROWS][NSTRUCT],z[NROWS];
    uint64_t A5[25],A6[25],cr5[5],cl5[5],cr6[5],cl6[5],d5,d6;
    uint64_t invA5[25],invA6[25],detA5,detA6,s5,s6;
    uint64_t ell,den,predr,predl,epsr,epsl,L,Er,El,detG6,lhs,rhs;
    uint64_t aug6[36];
    if (!is_prime_u64(MOD) || !exact_order(ROOT,ORDER,MOD)) return EXIT_FAILURE;
    build_rows(v,vs,z);
    build_gram(5u,v,vs,z,A5,cr5,cl5,&d5);
    build_gram(6u,v,vs,z,A6,cr6,cl6,&d6);
    if (!determinant_mod(A5,5u,MOD,&detA5) || detA5!=1702495825u) return EXIT_FAILURE;
    if (!determinant_mod(A6,5u,MOD,&detA6) || detA6!=2517278601u) return EXIT_FAILURE;
    if (!inverse_mod(A5,5u,MOD,invA5) || !inverse_mod(A6,5u,MOD,invA6)) return EXIT_FAILURE;
    s5=sub_mod(d5,row_mat_col(cl5,invA5,cr5,5u,MOD),MOD);
    s6=sub_mod(d6,row_mat_col(cl6,invA6,cr6,5u,MOD),MOD);
    if (s5!=0u || s6!=4316532376u) return EXIT_FAILURE;
    ell=row_mat_col(v[5],invA5,vs[5],5u,MOD);
    den=add_mod(1u,ell,MOD);
    predr=row_mat_col(v[5],invA5,cr5,5u,MOD);
    predl=row_mat_col(cl5,invA5,vs[5],5u,MOD);
    epsr=sub_mod(z[5],predr,MOD); epsl=sub_mod(z[5],predl,MOD);
    if (ell!=352132391u || den!=352132392u ||
        epsr!=6373241329u || epsl!=7677368939u) return EXIT_FAILURE;
    if (mul_mod(mul_mod(epsl,epsr,MOD),pow_mod(den,MOD-2u,MOD),MOD)!=s6)
        return EXIT_FAILURE;
    L=mul_mod(detA5,den,MOD); Er=mul_mod(detA5,epsr,MOD); El=mul_mod(detA5,epsl,MOD);
    if (L!=detA6 || Er!=4293833317u || El!=7681128544u) return EXIT_FAILURE;
    for (size_t i=0;i<5u;++i) for (size_t j=0;j<5u;++j) aug6[i*6u+j]=A6[i*5u+j];
    for (size_t i=0;i<5u;++i) { aug6[i*6u+5u]=cr6[i]; aug6[5u*6u+i]=cl6[i]; }
    aug6[35]=d6;
    if (!determinant_mod(aug6,6u,MOD,&detG6) || detG6!=2285562588u) return EXIT_FAILURE;
    lhs=mul_mod(detA5,detG6,MOD); rhs=mul_mod(El,Er,MOD);
    if (lhs!=1587391247u || rhs!=lhs) return EXIT_FAILURE;
    puts("PASS Schur growth: zero five-row residual, positive six-row increment, determinant recurrence");
    return EXIT_SUCCESS;
}
