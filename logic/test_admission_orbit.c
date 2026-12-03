#include "qft_admission_orbit.h"
#include <complex.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static void check(int ok,const char *label) {
    if(!ok) { fprintf(stderr,"Frozen Witness: %s\n",label); exit(1); }
}

static long double squared(long double complex z) {
    return creall(z)*creall(z)+cimagl(z)*cimagl(z);
}

/* Independent affine-quotient orbit in extended precision. The production
   routine uses a homogeneous pair and an exponent-based rescaling. */
static QftAdmissionOrbit reference(const QftAdmissionOrbitMap *m,double x,double y,unsigned depth) {
    long double complex t=m->time_re+I*(long double)m->time_im;
    long double complex rotation=m->cosine+I*(long double)m->sine;
    long double complex w=x+I*(long double)y;
    QftAdmissionOrbit r={0,1,0.,0.,0.,0.};
    int infinity=0;
    for(unsigned n=0;n<depth;++n) {
        long double radius;
        if(infinity) {
            radius=squared(t)*m->half_quadratic*m->half_quadratic;
            if(radius==0.L) { r.valid=0; return r; }
        } else {
            long double complex a=w+t*(m->half_linear-m->half_quadratic*w*w);
            long double complex b=1.L-t*w;
            long double scale=1.L+squared(w);
            radius=(squared(a)+squared(b))/(scale*scale);
            if(radius==0.L) { r.valid=0; return r; }
            if(squared(b)==0.L) infinity=1;
            else w=rotation*a/b;
        }
        r.margin=(double)(1.L-radius*radius);
        if(radius>=1.L) break;
        ++r.admitted;
    }
    if(infinity) r.z=1.;
    else {
        long double weight=squared(w),inverse=1.L/(1.L+weight);
        r.x=(double)(2.L*creall(w)*inverse);
        r.y=(double)(2.L*cimagl(w)*inverse);
        r.z=(double)((weight-1.L)*inverse);
    }
    return r;
}

static int close_enough(double a,double b) {
    return fabs(a-b)<2e-8*(1.+fabs(b));
}

int main(void) {
    QftAdmissionOrbitMap neutral=qft_admission_orbit_map(1.,1.,1.,0.,1.,0.);
    QftAdmissionOrbit equality=qft_admission_orbit(&neutral,0.,1.,16);
    check(equality.valid && equality.admitted==0 && equality.margin==0. && equality.y==1.,
          "threshold equality at i exits on the first proposal");
    /* At w=i and L=B=l the raw radius is 1+(l^2-1)/4.
       On the imaginary chart at neutral gains C=-Z(2+Z)/4. Factoring
       these formulas exposes the signed margin one ULP on either side. */
    for(unsigned side=0;side<2;++side) {
        double neighbor=nextafter(1.,side?2.:0.);
        long double epsilon=((long double)neighbor-1.L)*((long double)neighbor+1.L);
        long double delta=epsilon/4.L;
        long double z=epsilon/(2.L+epsilon),c=-z*(2.L+z)/4.L;
        QftAdmissionOrbitMap gains=qft_admission_orbit_map(neighbor,neighbor,1.,0.,1.,0.);
        for(int sign=-1;sign<=1;sign+=2) {
            QftAdmissionOrbit gain_side=qft_admission_orbit(&gains,0.,sign,1);
            QftAdmissionOrbit chart_side=qft_admission_orbit(&neutral,0.,sign*neighbor,1);
            check(gain_side.valid && gain_side.admitted==!side && (gain_side.margin>0.)==!side &&
                  fabsl((long double)gain_side.margin+delta*(2.L+delta))<1e-30L,
                  "one-ULP gain neighbor has the analytic strict sign and margin");
            check(chart_side.valid && chart_side.admitted==side && (chart_side.margin>0.)==side &&
                  fabsl((long double)chart_side.margin+c*(2.L+c))<1e-30L,
                  "one-ULP chart neighbor has the analytic strict sign and margin");
        }
    }
    /* At w=1, L=0, B=2 both components equal -i*Im(tau). Their
       quotient remains exactly one even when their norm rounds to zero. */
    const double imaginary[]={0x1p-500,0x1p-700,0x1p-1000,0x1p-1074};
    const unsigned horizons[]={1,16,31};
    for(unsigned k=0;k<sizeof imaginary/sizeof imaginary[0];++k) {
        QftAdmissionOrbitMap small=qft_admission_orbit_map(0.,2.,1.,0.,1.,imaginary[k]);
        for(unsigned j=0;j<sizeof horizons/sizeof horizons[0];++j) {
            QftAdmissionOrbit r=qft_admission_orbit(&small,1.,0.,horizons[j]);
            check(r.valid && r.admitted==horizons[j] && r.margin==1. &&
                  r.x==1. && r.y==0. && r.z==0.,"nonzero tiny lift retains its projective point");
        }
    }
    QftAdmissionOrbit pole=qft_admission_orbit(&neutral,1.,0.,16);
    check(pole.valid && pole.admitted==16 && pole.margin==.9375 && pole.z==1.,
          "the pole at one and its continuation at infinity");
    QftAdmissionOrbit zero=qft_admission_orbit(&neutral,0.,0.,16);
    check(zero.valid && zero.admitted==0 && zero.margin==-.5625,"w=0 gives raw radius 5/4");
    QftAdmissionOrbitMap singular=qft_admission_orbit_map(0.,2.,1.,0.,1.,0.);
    check(!qft_admission_orbit(&singular,1.,0.,1).valid,"nonremovable simultaneous zero");
    QftAdmissionOrbitMap rotation=qft_admission_orbit_map(2.,0.,0.,1.,0.,0.);
    QftAdmissionOrbit no_kick=qft_admission_orbit(&rotation,0.,1.,5);
    check(no_kick.valid && no_kick.admitted==5 && no_kick.margin==.75 && no_kick.x==-1.,
          "zero duration produces rigid rotations and constant radial slack");
    unsigned compared=0,changed=0,late=0,early=0;
    QftAdmissionOrbitMap moved=qft_admission_orbit_map(1.,1.,1.,0.,1.,.5);
    for(unsigned setting=0;setting<5;++setting) {
        double angle=.34375*setting;
        QftAdmissionOrbitMap m=setting==0 ? neutral : qft_admission_orbit_map(.25+.375*setting,
            1.875-.25*setting,cos(angle),sin(angle),.375+.25*setting,.75-.30*setting);
        for(unsigned j=0;j<39;++j) for(unsigned i=0;i<43;++i) {
            double x=(6.*(i+.375))/43.-3.,y=(6.*(j+.625))/39.-3.;
            if(setting==0) {
                double d=1.+x*x+y*y,xx=2.*x/d,zz=(d-2.)/d;
                double c=(2.-(1.+xx)*(1.+xx)-(1.+zz)*(1.+zz))/4.;
                QftAdmissionOrbit one=qft_admission_orbit(&m,x,y,1);
                check(fabs(one.margin+c*(2.+c))<1e-14,"neutral Bloch circle drift identity");
                QftAdmissionOrbit n=qft_admission_orbit(&m,x,y,16);
                QftAdmissionOrbit t=qft_admission_orbit(&moved,x,y,16);
                changed+=(n.admitted!=t.admitted); late+=(n.admitted>=5); early+=(n.admitted<5);
            }
            for(unsigned n=0;n<=16;++n) {
                QftAdmissionOrbit actual=qft_admission_orbit(&m,x,y,n),ref=reference(&m,x,y,n);
                check(actual.valid==ref.valid && actual.admitted==ref.admitted,"affine first exit");
                check(close_enough(actual.margin,ref.margin),"affine squared witness slack");
                check(close_enough(actual.x,ref.x) && close_enough(actual.y,ref.y) &&
                      close_enough(actual.z,ref.z),"affine endpoint direction");
                ++compared;
            }
        }
    }

    check(changed>100 && late && early,"complex duration moves admission lifetimes");
    printf("PASS frozen witness: %u affine comparisons, %u changed lifetimes, %u late and %u early neutral exits\n",
           compared,changed,late,early);
    return 0;
}
