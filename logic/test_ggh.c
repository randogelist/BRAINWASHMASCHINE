#include "qft_ggh.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static const long double tau=6.283185307179586476925286766559005768394L;

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"GGH torus: %s\n",label); exit(1); }
}

static void close_to(double actual,long double expected,double tolerance,const char *label) {
    if (!(fabsl(actual-expected)<=tolerance*(1.+fabsl(expected)))) {
        fprintf(stderr,"GGH torus: %s: %.17g, expected %.17Lg\n",label,actual,expected);
        exit(1);
    }
}

/* Compute every signed-frequency pair directly, independently of the unit
   polynomial, the stored multipliers and the angle-doubling recurrence. */
static QftGghAxis spectrum(const QftGghMap *map,unsigned axis,double turn) {
    long double velocity=0.,critical=0.,derivative=0.;
    for (unsigned j=0;j<map->depth;++j) {
        unsigned k=1u<<j;
        long double lambda=tau*k,arg=tau*remainderl((long double)turn*k,1.);
        long double cosine=cosl(arg),sine=sinl(arg);
        QftWave coefficient=map->coefficient[axis][j];
        long double value=coefficient.re*cosine+coefficient.im*sine;
        velocity+=value;
        critical+=sqrtl(lambda)*value;
        derivative+=lambda*(coefficient.im*cosine-coefficient.re*sine);
    }
    return (QftGghAxis){(double)velocity,(double)critical,(double)derivative};
}

static double norm_squared(QftWave coefficient) {
    return coefficient.re*coefficient.re+coefficient.im*coefficient.im;
}

static double shell_energy(const QftGghMap *map,unsigned j) {
    double sum=0.;
    for (unsigned axis=0;axis<3;++axis) sum+=norm_squared(map->coefficient[axis][j]);
    return .5*(double)(tau*(1u<<j))*sum;
}

static void parseval(const QftGghMap *map) {
    double critical=0.,curl=0.,velocity=0.;
    for (unsigned j=0;j<map->depth;++j) {
        double energy=shell_energy(map,j),lambda=(double)(tau*(1u<<j));
        critical+=energy;
        curl+=energy*lambda;
        velocity+=energy/lambda;
    }
    close_to(critical,1.,3e-15,"unit global homogeneous H^(1/2) shell");
    close_to(map->enstrophy_scale,curl,3e-15,"mean enstrophy divisor");
    close_to(map->helicity_scale,sqrt(velocity*curl),3e-15,"helicity scale");
}

/* Independent coordinate assembly of u=(A(y),B(z),C(x)). Numerically
   differentiate all nine Jacobian entries, then take its trace and curl. */
static void field(const QftGghMap *map,const double point[3],double vector[3]) {
    for (unsigned axis=0;axis<3;++axis) vector[(axis+2)%3]=spectrum(map,axis,point[axis]).value;
}

static void geometry(const QftGghMap *map) {
    double point[3]={.0625,.15625,-.3125};
    double jacobian[3][3],v[3];
    field(map,point,v);
    for (unsigned axis=0;axis<3;++axis) {
        double plus[3],minus[3],h=0x1p-22;
        point[axis]+=h; field(map,point,plus);
        point[axis]-=2.*h; field(map,point,minus);
        point[axis]+=h;
        for (unsigned out=0;out<3;++out) jacobian[out][axis]=(plus[out]-minus[out])/(2.*h);
        check(fabs(jacobian[(axis+2)%3][axis])>.01,"field varies in each torus coordinate");
    }
    close_to(jacobian[0][0]+jacobian[1][1]+jacobian[2][2],0.,0.,"solenoidal field");
    double curl[3]={jacobian[2][1]-jacobian[1][2],jacobian[0][2]-jacobian[2][0],
                    jacobian[1][0]-jacobian[0][1]};
    double helicity=0.,enstrophy=0.,density=0.;
    QftGghAxis axes[3];
    for (unsigned a=0;a<3;++a) {
        axes[a]=qft_ggh_axis(map,a,point[a]);
        QftGghAxis reference=spectrum(map,a,point[a]);
        density+=reference.critical*reference.critical;
        helicity+=v[a]*curl[a]; enstrophy+=curl[a]*curl[a];
    }
    close_to(qft_ggh_observe(QFT_GGH_DENSITY,axes[0],axes[1],axes[2]),density,1e-14,"local critical density");
    close_to(qft_ggh_observe(QFT_GGH_HELICITY,axes[0],axes[1],axes[2]),helicity,1e-8,"signed helicity");
    close_to(qft_ggh_observe(QFT_GGH_ENSTROPHY,axes[0],axes[1],axes[2]),enstrophy,1e-8,"local enstrophy");
}

/* On this 2-D torus section each coordinate (including z=x+y+offset)
   covers the exact same N-point cycle. N>twice the largest frequency,
   so finite Fourier orthogonality integrates all squared modes exactly. */
static void sampled_means(const QftGghMap *map) {
    enum { N=64 };
    QftGghAxis row[N],column[N],diagonal[N];
    double means[3]={0.,0.,0.};
    for (unsigned i=0;i<N;++i) {
        row[i]=qft_ggh_axis(map,0,(double)i/N);
        column[i]=qft_ggh_axis(map,1,(double)i/N);
        diagonal[i]=qft_ggh_axis(map,2,(double)i/N+map->z_offset);
        means[0]+=row[i].value; means[1]+=column[i].value; means[2]+=diagonal[i].value;
    }
    for (unsigned a=0;a<3;++a) close_to(means[a]/N,0.,1e-14,"mean zero");
    double density=0.,curl=0.;
    for (unsigned i=0;i<N;++i) for (unsigned j=0;j<N;++j) {
        QftGghAxis z=diagonal[(i+j)%N];
        density+=qft_ggh_observe(QFT_GGH_DENSITY,row[i],column[j],z);
        curl+=qft_ggh_observe(QFT_GGH_ENSTROPHY,row[i],column[j],z);
    }
    close_to(density/(N*N),1.,1e-14,"sampled unit critical density");
    close_to(curl/(N*N),map->enstrophy_scale,1e-14,"sampled mean enstrophy");
}

int main(void) {
    QftGghMap base=qft_ggh_map(5,1.,1.,.6,.8,.25,-.375);
    geometry(&base);
    sampled_means(&base);
    const unsigned depths[]={0,1,2,5,12,16,24};
    const double turns[]={-2.125,-.3125,0.,.09375,.30615234375,.125+0x1p-35};
    for (unsigned i=0;i<sizeof(depths)/sizeof(*depths);++i)
        for (unsigned rail=0;rail<4;++rail) {
            double radius=rail/3.;
            QftGghMap map=qft_ggh_map(depths[i],2.*radius,2.*radius,-.8,.6,.6*radius,-.8*radius);
            unsigned expected=depths[i]==0 ? 1 : depths[i]>16 ? 16 : depths[i];
            check(map.depth==expected,"fundamental and upper cutoff");
            parseval(&map);
            for (unsigned axis=0;axis<3;++axis)
                for (unsigned p=0;p<sizeof(turns)/sizeof(*turns);++p) {
                    QftGghAxis got=qft_ggh_axis(&map,axis,turns[p]),direct=spectrum(&map,axis,turns[p]);
                    close_to(got.value,direct.value,1e-11,"velocity Fourier reference");
                    close_to(got.critical,direct.critical,1e-10,"fractional multiplier Fourier reference");
                    close_to(got.derivative,direct.derivative,2e-9,"derivative Fourier reference");
                    QftGghAxis period=qft_ggh_axis(&map,axis,turns[p]+1.);
                    close_to(got.value,period.value,1e-11,"periodic velocity");
                    close_to(got.critical,period.critical,1e-10,"periodic density factor");
                    close_to(got.derivative,period.derivative,2e-9,"periodic curl factor");
                }
        }
    QftGghMap opposite=qft_ggh_map(5,1.,1.,.6,.8,-.25,.375);
    double first=shell_energy(&base,0),last=shell_energy(&opposite,0);
    check(fabs(first-last)>.01,"complex-time evolution changes shell energy; translations preserve it");
    QftGghMap shallow=qft_ggh_map(1,1.,1.,.6,.8,.25,-.375);
    QftGghMap shallow_opposite=qft_ggh_map(1,1.,1.,.6,.8,-.25,.375);
    check(fabs(norm_squared(shallow.coefficient[0][0])-norm_squared(shallow_opposite.coefficient[0][0]))>.01,
          "fundamental alone changes directional mode energy");
    printf("PASS GGH torus: global H^(1/2) squared = 1; first-shell share %.8f -> %.8f\n",first,last);
    return 0;
}
