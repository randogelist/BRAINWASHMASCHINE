/* zeta-fractal-generators-v1 / standalone reference renderer.
 * C17, standard library only. Not an active logic/HIP evaluator.
 * The 192-bit phase preparation is integer arithmetic; coordinates are
 * binary64 and SVG output is decimal-rounded. See REFERENCE.md.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <errno.h>
#include <float.h>

#define MAX_D 9
#define MAX_J (2*MAX_D-1)
#define K 176
#define LIMBS 7
#define FRAC 192
#define MAX_SEG (32u*6u*(1u<<(MAX_D-1)))
static const double PI=3.14159265358979323846264338327950288;
static const double LAMBDA=0.695, ROOT=0.55;

typedef struct { uint32_t v[LIMBS]; } U;
typedef struct { double x,y; } Z;
typedef struct { Z a,b,c,d; } Mat;
typedef struct { Z a,b; unsigned level; } Segment;
static Segment segments[MAX_SEG];
static size_t used;
static U delta_fixed[MAX_J+1];
static double delta[MAX_J+1], theta[MAX_J+1], spectral[MAX_D+1];

static U one(void) { U a={{0}}; a.v[6]=1; return a; }
static int cmp(U a,U b) {
    for(int i=LIMBS-1;i>=0;--i) {
        if(a.v[i]<b.v[i]) return -1;
        if(a.v[i]>b.v[i]) return 1;
    }
    return 0;
}
static U add(U a,U b) {
    uint64_t carry=0;
    for(int i=0;i<LIMBS;++i) {
        uint64_t x=(uint64_t)a.v[i]+b.v[i]+carry;
        a.v[i]=(uint32_t)x; carry=x>>32;
    }
    return a;
}
static U sub(U a,U b) { /* caller ensures a >= b */
    uint64_t borrow=0;
    for(int i=0;i<LIMBS;++i) {
        uint64_t x=a.v[i], y=(uint64_t)b.v[i]+borrow;
        a.v[i]=(uint32_t)(x-y); borrow=x<y;
    }
    return a;
}
static U shr(U a,unsigned k) {
    U q={{0}}; unsigned whole=k/32, rest=k%32;
    for(unsigned i=0;i<LIMBS;++i) {
        unsigned src=i+whole;
        if(src>=LIMBS) break;
        q.v[i]=a.v[src]>>rest;
        if(rest && src+1<LIMBS) q.v[i]|=a.v[src+1]<<(32-rest);
    }
    return q;
}
static U div_small(U a,uint32_t n) {
    uint64_t rem=0;
    for(int i=LIMBS-1;i>=0;--i) {
        uint64_t x=(rem<<32)|a.v[i];
        a.v[i]=(uint32_t)(x/n); rem=x%n;
    }
    return a;
}
static U mul_mod(U a,uint32_t n) { /* modulo 2^192 */
    uint64_t carry=0;
    for(int i=0;i<6;++i) {
        uint64_t x=(uint64_t)a.v[i]*n+carry;
        a.v[i]=(uint32_t)x; carry=x>>32;
    }
    a.v[6]=0;
    return a;
}
static double as_double(U a) {
    double x=0;
    for(int i=0;i<LIMBS;++i) x+=ldexp((double)a.v[i],32*i-FRAC);
    return x;
}

/* Euler acceleration of eta(s). g[k,m] = 2^-k * Delta^k (m+1)^-s
 * with Delta f(m)=f(m)-f(m+1). Every exact g is nonnegative.
 * Each stored g differs from its exact value by <= (k+1)*2^-192;
 * truncating 176 terms of eta costs <= 2^-176.
 * Division by (1-2^(1-s)) is a finite geometric sum of shifts.
 */
static int make_delta(unsigned j,U *out) {
    U g[K], eta={{0}}, zeta={{0}}, scale=one();
    unsigned s=2*j+1, step=2*j;
    for(unsigned m=0;m<K;++m) {
        g[m]=scale;
        for(unsigned i=0;i<s;++i) g[m]=div_small(g[m],m+1);
    }
    for(unsigned k=0;k<K;++k) {
        eta=add(eta,shr(g[0],1));
        for(unsigned m=0;m+1<K-k;++m) {
            U diff={{0}};
            if(cmp(g[m],g[m+1])>=0) diff=sub(g[m],g[m+1]);
            g[m]=shr(diff,1);
        }
    }
    for(unsigned q=0;q<=FRAC;q+=step) zeta=add(zeta,shr(eta,q));
    if(cmp(zeta,scale)<=0) return 0;
    *out=sub(zeta,scale);
    return 1;
}
static double graded_phase(unsigned j,unsigned n) {
    U q=delta_fixed[j];
    for(unsigned k=0;k<j;++k) q=mul_mod(q,n);
    return as_double(q);
}
static Z plus(Z a,Z b) { return (Z){a.x+b.x,a.y+b.y}; }
static Z scale_z(Z a,double b) { return (Z){a.x*b,a.y*b}; }
static Z times(Z a,Z b) { return (Z){a.x*b.x-a.y*b.y,a.x*b.y+a.y*b.x}; }
static Z unit(double a) { return (Z){cos(a),sin(a)}; }
static Z divide_z(Z a,Z b) {
    double d=b.x*b.x+b.y*b.y;
    return (Z){(a.x*b.x+a.y*b.y)/d,(a.y*b.x-a.x*b.y)/d};
}
static Mat compose(Mat p,Mat q) {
    return (Mat){
        plus(times(p.a,q.a),times(p.b,q.c)),
        plus(times(p.a,q.b),times(p.b,q.d)),
        plus(times(p.c,q.a),times(p.d,q.c)),
        plus(times(p.c,q.b),times(p.d,q.d))
    };
}
static int emit(Z a,Z b,unsigned level) {
    if(used>=MAX_SEG || !isfinite(a.x) || !isfinite(a.y) ||
        !isfinite(b.x) || !isfinite(b.y)) return 0;
    segments[used++]=(Segment){a,b,level}; return 1;
}

/* 01 / 10 / 12: same prefix tree, three different angular laws. */
static int tree(unsigned id,unsigned d,unsigned j,unsigned n,Z z,double a,double L) {
    if(j>d) return 1;
    for(unsigned b=0;b<2;++b) {
        unsigned h=2*n+b;
        double angle=theta[j];
        if(id==10) angle=PI/7+(PI/5)*sin(2*PI*graded_phase(j,h));
        if(id==12) angle=spectral[j];
        double next=a+(b?angle:-angle);
        Z child=plus(z,scale_z(unit(next),L));
        if(!emit(z,child,j) || !tree(id,d,j+1,h,child,next,L*LAMBDA)) return 0;
    }
    return 1;
}

/* 09: R=7, 32 intervals per highest retained Fourier period. */
static Z wreath(double t,unsigned d) {
    double r=7.0, L=1.0; unsigned freq=6;
    for(unsigned j=1;j<=d;++j) {
        r+=L*ldexp(delta[j],(int)(2*j+1))*cos(freq*t);
        L*=LAMBDA; freq*=2;
    }
    return scale_z(unit(t),r);
}
static int make_wreath(unsigned d) {
    unsigned count=32u*6u*(1u<<(d-1));
    Z first=wreath(0,d), prev=first;
    for(unsigned k=1;k<=count;++k) {
        Z next=k==count?first:wreath(2*PI*k/count,d);
        if(!emit(prev,next,1)) return 0;
        prev=next;
    }
    return used==count;
}

/* 11: ordered prefix composition P <- P F, not forward iteration.
 * Draw six rotated copies about the common origin.
 */
static int mobius(unsigned d,unsigned j,Mat p,Z z,Z rotation) {
    if(j>d) return 1;
    for(int sign=-1;sign<=1;sign+=2) {
        Z a={(double)sign*delta[j]/2,0};
        Z w=scale_z(unit(sign*theta[j]),LAMBDA);
        Mat f={w,times(w,a),a,{1,0}};
        Mat q=compose(p,f);
        double den=q.d.x*q.d.x+q.d.y*q.d.y;
        if(!(den>0) || !isfinite(den)) return 0;
        Z child=times(rotation,divide_z(q.b,q.d));
        if(!emit(z,child,j) || !mobius(d,j+1,q,child,rotation)) return 0;
    }
    return 1;
}

/* 12: finite symmetric Jacobi diagonalization. Absolute reconstruction,
 * orthogonality and trace diagnostics. The exact small eigenvalues can
 * be below binary64 resolution; tiny negative approximations are logged,
 * set to zero for display ONLY, and the display angles renormalized.
 */
static int make_spectral(unsigned n) {
    double H[MAX_D][MAX_D]={{0}}, A[MAX_D][MAX_D]={{0}}, Q[MAX_D][MAX_D]={{0}};
    double eig[MAX_D], tr=0;
    for(unsigned i=0;i<n;++i) {
        Q[i][i]=1;
        for(unsigned j=0;j<n;++j) A[i][j]=H[i][j]=delta[i+j+1];
        tr+=H[i][i];
    }
    unsigned it;
    for(it=0;it<10000;++it) {
        unsigned p=0,q=0; double mx=0;
        for(unsigned i=0;i<n;++i) for(unsigned j=i+1;j<n;++j)
            if(fabs(A[i][j])>mx) { mx=fabs(A[i][j]);p=i;q=j; }
        if(mx<=1e-18) break;
        double a=A[p][p], b=A[q][q], x=A[p][q];
        double tau=(b-a)/(2*x);
        double t=copysign(1.0,tau)/(fabs(tau)+hypot(1.0,tau));
        double c=1/sqrt(1+t*t), s=t*c;
        A[p][p]=a-t*x; A[q][q]=b+t*x; A[p][q]=A[q][p]=0;
        for(unsigned k=0;k<n;++k) {
            if(k!=p && k!=q) {
                double u=A[k][p],v=A[k][q];
                A[k][p]=A[p][k]=c*u-s*v;
                A[k][q]=A[q][k]=s*u+c*v;
            }
            double u=Q[k][p],v=Q[k][q];
            Q[k][p]=c*u-s*v; Q[k][q]=s*u+c*v;
        }
    }
    if(it==10000 || !(tr>0)) return 0;
    double res=0, ortho=0, eigsum=0;
    for(unsigned i=0;i<n;++i) { eig[i]=A[i][i]; eigsum+=eig[i]; }
    for(unsigned i=0;i<n;++i) for(unsigned j=0;j<n;++j) {
        double x=0,y=0;
        for(unsigned k=0;k<n;++k) {
            x+=Q[i][k]*eig[k]*Q[j][k];
            y+=Q[k][i]*Q[k][j];
        }
        res=fmax(res,fabs(x-H[i][j]));
        ortho=fmax(ortho,fabs(y-(i==j?1.0:0.0)));
    }
    fprintf(stderr,"Hankel reconstruction_max=%.17g orthogonality_max=%.17g trace_error=%.17g\n",
        res,ortho,fabs(eigsum-tr));
    if(!isfinite(res) || !isfinite(ortho) || !isfinite(eigsum) ||
        res>1e-12 || ortho>1e-12 || fabs(eigsum-tr)>1e-12) return 0;
    unsigned clipped=0; double sum=0;
    for(unsigned i=0;i<n;++i) {
        if(!isfinite(eig[i]) || eig[i]<-1e-12) return 0;
        if(eig[i]<0) { ++clipped; eig[i]=0; }
        sum+=eig[i];
    }
    if(!(sum>0)) return 0;
    for(unsigned i=0;i<n;++i) for(unsigned j=i+1;j<n;++j)
        if(eig[j]>eig[i]) { double x=eig[i];eig[i]=eig[j];eig[j]=x; }
    for(unsigned i=0;i<n;++i) spectral[i+1]=2*PI*eig[i]/sum;
    fprintf(stderr,"Hankel display_only_clipped=%u angle_sum_target=%.17g\n",clipped,2*PI);
    return 1;
}
static int generate(unsigned id,unsigned d) {
    used=0;
    if(id==9) return make_wreath(d);
    if(id==12 && !make_spectral(d)) return 0;
    for(unsigned r=0;r<6;++r) {
        double a=2*PI*r/6; Z u=unit(a);
        if(id==11) {
            Mat I={{1,0},{0,0},{0,0},{1,0}};
            if(!mobius(d,1,I,(Z){0,0},u)) return 0;
        } else if(!tree(id,d,1,0,scale_z(u,ROOT),a,1.0)) return 0;
    }
    return used==6u*((1u<<(d+1))-2u);
}

/* Coordinate evaluation is independent of palette and viewport.
 * Auto-fit a single square to the completed segment geometry.
 */
static int write_svg(const char *path,unsigned id,unsigned depth) {
    static const char *colors[]={"#ffd166","#ff946a","#f565a0","#c782ff",
        "#878aff","#59b9ff","#33d4de","#83f3db","#d5fff3"};
    double rad=0;
    for(size_t i=0;i<used;++i) {
        Z a=segments[i].a,b=segments[i].b;
        rad=fmax(rad,fmax(fmax(fabs(a.x),fabs(a.y)),fmax(fabs(b.x),fabs(b.y))));
    }
    if(!(rad>0) || !isfinite(rad)) return 0;
    double zoom=500/rad;
    FILE *f=fopen(path,"wx");
    if(!f) { fprintf(stderr,"Cannot create %s (existing file or IO error): %s\n",path,strerror(errno)); return 0; }
    fprintf(f,"<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1080\" height=\"1080\" viewBox=\"0 0 1080 1080\">\n"
        "<title>Zeta candidate %02u, depth %u</title>\n"
        "<desc>Finite reference; fixed-point phase, binary64 geometry, auto-fit viewport.</desc>\n"
        "<rect width=\"1080\" height=\"1080\" fill=\"#070b19\"/>\n"
        "<g fill=\"none\" stroke-linecap=\"round\">\n",id,depth);
    for(size_t i=0;i<used;++i) {
        Segment s=segments[i]; unsigned k=s.level-1;
        double width=id==9?1.15:fmax(0.65,3.8*pow(0.77,(double)k));
        fprintf(f,"<path d=\"M %.6f %.6f L %.6f %.6f\" stroke=\"%s\" stroke-width=\"%.3f\"/>\n",
            540+zoom*s.a.x,540-zoom*s.a.y,540+zoom*s.b.x,540-zoom*s.b.y,colors[k%9],width);
    }
    fputs("</g></svg>\n",f);
    int ok=!ferror(f);
    if(fclose(f)!=0) ok=0;
    if(!ok) fprintf(stderr,"Incomplete output: %s\n",path);
    return ok;
}

int main(int argc,char **argv) {
    unsigned d=9;
    if(argc>2) { fprintf(stderr,"Usage: reference_renderer [depth 1..9]\n");return 2; }
    if(argc==2) {
        char *end=NULL; errno=0; long v=strtol(argv[1],&end,10);
        if(errno || end==argv[1] || *end || v<1 || v>MAX_D) {
            fprintf(stderr,"Depth must be 1..9\n"); return 2;
        }
        d=(unsigned)v;
    }
    if(FLT_RADIX!=2 || DBL_MANT_DIG!=53 || DBL_MAX_EXP!=1024) {
        fprintf(stderr,"Binary64 double is required.\n");return 2;
    }
    for(unsigned j=1;j<=2*d-1;++j) {
        if(!make_delta(j,&delta_fixed[j])) { fprintf(stderr,"Zeta tail preparation failed at %u\n",j);return 1; }
        delta[j]=as_double(delta_fixed[j]);
        theta[j]=PI/7+PI/5*delta[j];
        if(!(delta[j]>0) || (j>1 && !(delta[j]<delta[j-1]))) return 1;
    }
    if(fabs(delta[1]-0.2020569031595942854)>2e-15 ||
        (d>1 && fabs(delta[2]-0.0369277551433699263)>2e-15) ||
        graded_phase(1,0)!=0 ||
        fabs(graded_phase(1,1)-delta[1])>2e-15) {
        fprintf(stderr,"Zeta/phase smoke check failed.\n");return 1;
    }
    const unsigned ids[]={1,9,10,11,12};
    const char *paths[]={"zeta-01-torus.svg","zeta-09-fourier.svg","zeta-10-graded.svg",
        "zeta-11-mobius.svg","zeta-12-hankel.svg"};
    for(unsigned i=0;i<sizeof(ids)/sizeof(ids[0]);++i) {
        if(!generate(ids[i],d) || !write_svg(paths[i],ids[i],d)) {
            fprintf(stderr,"Stopped at candidate %02u\n",ids[i]); return 1;
        }
        printf("%s segments=%zu depth=%u\n",paths[i],used,d);
    }
    puts("REFERENCE_RENDER_COMPLETE (not a HIP or frame-budget pass)");
    return 0;
}
