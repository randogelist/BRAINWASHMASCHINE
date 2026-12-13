#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "zg_hankel.h"
#include <stdio.h>
#include <stdlib.h>

#include <float.h>

/* Original v1/v2 binary64 angles, retained as exact literals. */
static const double reference[9][9]={
    {0x1.921fb54442d18p+2},
    {0x1.8f2a31e716883p+2,0x1.7ac1ae9624a9fp-5},
    {0x1.8ee6b5f53b4fcp+2,0x1.9baa649a14137p-5,0x1.aa85d3599f468p-14},
    {0x1.8ee1e0fed90f7p+2,0x1.9df7fadc38e0cp-5,0x1.e3f207b3cb0b6p-14,
     0x1.76a6722658a96p-24},
    {0x1.8ee18f49ebb04p+2,0x1.9e1e670381db4p-5,0x1.e8bec9007e064p-14,
     0x1.b5f67973e5e0cp-24,0x1.2fd6337ed1b11p-35},
    {0x1.8ee18a0f95c06p+2,0x1.9e20d8318cd7dp-5,0x1.e91544de97d29p-14,
     0x1.bbe6fd0e60ba6p-24,0x1.6b231a5876250p-35,0x1.00b04523f3162p-47},
    {0x1.8ee189bb157dfp+2,0x1.9e20ff8ba1824p-5,0x1.e91af486e6c6dp-14,
     0x1.bc57fed02d5e9p-24,0x1.712a89d7fcb98p-35,0x1.380db864b3e1ap-47,
     0x1.ee0102617623ep-61},
    {0x1.8ee189b5c76ecp+2,0x1.9e21020332093p-5,0x1.e91b5189bae7cp-14,
     0x1.bc5f9d2aad63dp-24,0x1.71a1edada2903p-35,0x1.3e066fa54e653p-47,
     0x1.3057fe58e7dc7p-60,0x1.21dbc13798c88p-74},
    {0x1.8ee189b572630p+2,0x1.9e21022ab8a7dp-5,0x1.e91b576876d68p-14,
     0x1.bc601b37c4b2ap-24,0x1.71aa21bcaa6e2p-35,0x1.3e8058bd72986p-47,
     0x1.36d07ad3a5841p-60,0x1.690e36cfa05cfp-74,0x1.b5be09e394d01p-89}
};

/* Independent check using the positive Gram sum with lower and upper
   bounds on the omitted tail. Add terms in increasing magnitude. */
static int check_moments(void) {
    const int cutoff=131072;
    ZghNum h[31];
    zgh_moments(31,h);
    long double sum[31]={0};
    for (int k=cutoff;k>=2;--k) {
        long double t=1.L/k,step=t*t,term=t*step;
        for (int j=0;j<31;++j) {
            sum[j]+=term;
            term*=step;
        }
    }
    for (int j=0;j<31;++j) {
        int p=2*j+2;
        long double lo=sum[j]+powl(cutoff+1.L,-p)/p;
        long double hi=sum[j]+powl((long double)cutoff,-p)/p;
        long double eps=32.L*DBL_EPSILON*hi;
        double result=zgh_float(h[j]);
        if (!(result>=lo-eps && result<=hi+eps)) return 0;
    }
    return 1;
}

/* Independent moment check. Build the alternating sum by successive
   half differences instead of the solver's binomial weights. Each row
   contributes <1 ulp of truncation per element and each difference row
   is nonexpanding. The Euler remainder is <= 2^(-K-s). After scaling
   by 1/(1-a) <= 4/3 the absolute moment error is below 2^-K, including
   the O(K^2) truncations in units of 2^(-K-32). */
static ZghNum gram[31],tau;

static ZghNum arctan_reciprocal(unsigned d) {
    ZghNum term=zgh_divide(zgh_bit(32*ZGH_F),d),sum={{0},0};
    for (unsigned i=1;i<=ZGH_K;i+=2) {
        sum=zgh_add(sum,zgh_divide(term,i));
        term=zgh_neg(zgh_divide(term,d*d));
    }
    return sum;
}

static int independent_moments(void) {
    ZghNum h[31],row[ZGH_K];
    zgh_moments(31,h);
    /* Machin identity, alternating series with ratio <= 1/25. */
    tau=zgh_sub(zgh_scale(arctan_reciprocal(5),32),zgh_scale(arctan_reciprocal(239),8));
    for (unsigned j=0;j<31;++j) {
        for (unsigned i=0;i<ZGH_K;++i) {
            row[i]=zgh_bit(32*ZGH_F);
            for (unsigned p=0;p<2*j+3;++p) row[i]=zgh_divide(row[i],i+2);
        }
        ZghNum f={{0},0};
        for (unsigned left=ZGH_K;left;--left) {
            f=zgh_add(f,zgh_divide(row[0],2));
            for (unsigned i=1;i<left;++i)
                row[i-1]=zgh_divide(zgh_sub(row[i-1],row[i]),2);
        }
        ZghNum a=zgh_bit(32*ZGH_F-2*j-2),t=zgh_sub(a,f);
        gram[j]=t;
        uint32_t divisor=UINT32_C(1)<<(j+1);
        for (unsigned k=2*j+2;k<32*ZGH_F;k+=2*j+2) {
            t=zgh_divide(zgh_divide(t,divisor),divisor);
            gram[j]=zgh_add(gram[j],t);
        }
        ZghNum eps=zgh_bit(32);
        if (zgh_cmp_abs(zgh_sub(h[j],gram[j]),zgh_bit(33))>0 ||
            zgh_float(h[j])!=zgh_float(zgh_sub(gram[j],eps)) ||
            zgh_float(h[j])!=zgh_float(zgh_add(gram[j],eps))) return 0;
    }
    return 1;
}

/* Signed long division on two fixed-point integers. Unlike the Jacobi
   solver this needs no reciprocal approximation for very small pivots.
   Track an integer upper bound for the largest multiplier in this column. */
static int quotient(ZghNum x,ZghNum d,ZghNum *out,unsigned *bound) {
    unsigned sign=x.neg^d.neg,whole=0;
    x.neg=d.neg=0;
    while (zgh_cmp_abs(x,d)>=0) {
        if (++whole>=16) return 0;
        x=zgh_sub(x,d);
    }
    if (whole+1>*bound) *bound=whole+1;
    ZghNum q={{0},sign};
    q.v[ZGH_F]=whole;
    for (int bit=32*ZGH_F-1;bit>=0;--bit) {
        x=zgh_scale(x,2);
        if (zgh_cmp_abs(x,d)>=0) {
            x=zgh_sub(x,d);
            q.v[bit/32]|=UINT32_C(1)<<(bit%32);
        }
    }
    *out=q;
    return 1;
}

/* The negative inertia of H-tI counts eigenvalues below t. For angles
   use 2*pi*H-t*trace(H)*I. Test both exact binary64 rounding midpoints
   of each reported number. Pivot symmetrically on the largest diagonal.
   Entrywise error E starts at 2^(8-K), covering up to 16 moment errors
   in trace, t<=7, the Machin tail, and both fixed-point products.
   If |d|>2E and |x/d|,|y/d|<=m, the error in a-xy/d is bounded by
   2(1+m)^2 E plus 17 ulps for the truncated quotient and multiplication
   when |y|<16. Reject a pivot unless its sign is unambiguous. */
static double least_pivot_margin=DBL_MAX;
static int inertia(unsigned n,ZghNum t,int angle) {
    ZghMatrix matrix;
    ZghNum (*a)[ZGH_MAX]=matrix.m;
    ZghNum trace={{0},0},err=zgh_bit(40);
    for (unsigned i=0;i<n;++i) trace=zgh_add(trace,gram[2*i]);
    if (angle) t=zgh_mul(trace,t);
    for (unsigned i=0;i<n;++i) for (unsigned j=0;j<n;++j) {
        a[i][j]=angle ? zgh_mul(tau,gram[i+j]) : gram[i+j];
        if (i==j) a[i][j]=zgh_sub(a[i][j],t);
    }
    int negative=0;
    for (unsigned k=0;k<n;++k) {
        unsigned p=k;
        for (unsigned i=k+1;i<n;++i)
            if (zgh_cmp_abs(a[i][i],a[p][p])>0) p=i;
        if (p!=k) {
            for (unsigned i=k;i<n;++i) {
                ZghNum tmp=a[p][i]; a[p][i]=a[k][i]; a[k][i]=tmp;
            }
            for (unsigned i=k;i<n;++i) {
                ZghNum tmp=a[i][p]; a[i][p]=a[i][k]; a[i][k]=tmp;
            }
        }
        ZghNum d=a[k][k];
        if (zgh_cmp_abs(d,zgh_scale(err,2))<=0) return -1;
        least_pivot_margin=fmin(least_pivot_margin,fabs(zgh_float(d))/zgh_float(err));
        negative+=(int)d.neg;
        unsigned bound=0;
        for (unsigned i=k+1;i<n;++i) {
            ZghNum mult;
            if (a[i][k].v[ZGH_F]>=16 || !quotient(a[i][k],d,&mult,&bound)) return -1;
            for (unsigned j=i;j<n;++j) {
                a[i][j]=zgh_sub(a[i][j],zgh_mul(mult,a[j][k]));
                a[j][i]=a[i][j];
            }
        }
        err=zgh_add(zgh_scale(err,2*(bound+1)*(bound+1)),zgh_bit(5));
    }
    return negative;
}

static int bracket(unsigned n,unsigned j,double value,int angle) {
    /* Both neighboring midpoints are exactly representable with F>=384. */
    if (!(value>=0x1p-300 && value<7.)) return 0;
    for (int side=0;side<=1;++side) {
        double next=nextafter(value,side?INFINITY:0.);
        ZghNum mid=zgh_divide(zgh_add(zgh_from_double(next),zgh_from_double(value)),2);
        int expected=(int)(n-1-j)+side;
        int actual=inertia(n,mid,angle);
        if (actual!=expected) {
            fprintf(stderr,"N=%u index=%u %s side=%d inertia=%d expected=%d\n",
                    n,j,angle?"angle":"eigenvalue",side,actual,expected);
            return 0;
        }
    }
    return 1;
}

static void measure_lookup(void) {
    LARGE_INTEGER hz,a,b;
    if (!QueryPerformanceFrequency(&hz)) return;
    int (*volatile lookup)(unsigned,double *)=zg_hankel_angles;
    double out[16];
    const unsigned runs=100000;
    QueryPerformanceCounter(&a);
    for (unsigned r=0;r<runs;++r)
        for (unsigned n=1;n<=16;++n) lookup(n,out);
    QueryPerformanceCounter(&b);
    printf("Angle table, all 16 orders: %.3f us per complete set (%u repetitions)\n",
           1e6*(double)(b.QuadPart-a.QuadPart)/hz.QuadPart/runs,runs);
}

int main(void) {
    if (!check_moments() || !independent_moments()) return EXIT_FAILURE;
    measure_lookup();
    printf("precision=%u fractional bits, Euler terms=%u\n",ZGH_F*32,ZGH_K);
    double angles[16];
    if (zg_hankel_angles(0,angles) || zg_hankel_angles(17,angles) ||
        zg_hankel_angles(1,NULL)) return EXIT_FAILURE;
    LARGE_INTEGER hz,t0,t1;
    QueryPerformanceFrequency(&hz);
    LONGLONG solver_ticks=0;
    for (unsigned n=1;n<=16;++n) {
        ZghAudit a;
        QueryPerformanceCounter(&t0);
        if (!zgh_solve(n,angles,&a)) {
            fprintf(stderr,"Order %u failed\n",n);
            return EXIT_FAILURE;
        }
        QueryPerformanceCounter(&t1);
        solver_ticks+=t1.QuadPart-t0.QuadPart;
        printf("N=%u sweeps=%u max|HV-VD|=%.4e max|V^TV-I|=%.4e trace_error=%.4e min_eigen=%.17g\n",
               n,a.sweeps,a.max_residual,a.max_orthogonality,a.trace_error,a.eigenvalues[n-1]);
        double theta=0.,trace=0.,actual[16];
        for (unsigned i=0;i<16;++i) actual[i]=-1.;
        if (!zg_hankel_angles(n,actual)) return EXIT_FAILURE;
        for (unsigned i=n;i<16;++i) if (actual[i]!=-1.) return EXIT_FAILURE;
        for (unsigned i=0;i<n;++i)
            if ((n<=9 && actual[i]!=reference[n-1][i]) || actual[i]!=angles[i]) return EXIT_FAILURE;
        for (unsigned i=0;i<n;++i) {
            if (!(angles[i]>0.) || (i && !(angles[i]<angles[i-1]))) return EXIT_FAILURE;
            if (!bracket(n,i,a.eigenvalues[i],0) || !bracket(n,i,angles[i],1)) return EXIT_FAILURE;
            theta+=angles[i]; trace+=a.eigenvalues[i];
            printf("%a%s",angles[i],i+1==n?"\n":", ");
        }
        if (fabs(theta-2.*acos(-1.))>4e-15 || fabs(trace-a.trace)>2e-16) return EXIT_FAILURE;
    }
    printf("Jacobi recomputation, all 16 orders: %.3f ms. Least |pivot|/error %.5g\n",
           1e3*(double)solver_ticks/hz.QuadPart,least_pivot_margin);
    puts("PASS 31 moments, all 136 eigenvalues and angles bracketed, 45 legacy angles unchanged");
    return EXIT_SUCCESS;
}
