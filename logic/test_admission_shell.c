#include "qft_admission_shell.h"
#include <stdio.h>
#include <stdlib.h>

static const long double tau=6.283185307179586476925286766559005768394L;

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Shear Witness Lens: %s\n",label); exit(1); }
}

static long double coefficient(const QftAdmissionShellMap *m,long double p,long double q,unsigned j) {
    long double phi=tau*m->freq_p*(p+m->warp*q*q);
    long double psi=tau*m->freq_q*q*(1.L+m->warp*(p-.5L));
    return m->amp[j-1]*sinl(j*phi)*sinl(j*psi);
}

/* Sample Lambda^(1/2) a in physical space. At frequency k,
   Lambda^(1/2)/sqrt(pi*k) = sqrt(2). The trapezoid on 64 points
   is exact for squared polynomials of highest frequency 2*17. */
static long double physical_norm(const QftAdmissionShellMap *m,long double p,long double q,
                                 unsigned depth,int shifted) {
    long double modes[16]={0.};
    for (unsigned j=1;j<=depth;++j) modes[j-1]=coefficient(m,p,q,j);
    long double mean=0.;
    for (unsigned l=0;l<64;++l) {
        long double angle=tau*l/64.L;
        long double field=(p-(long double)shifted)*cosl(angle)+q*sinl(angle);
        for (unsigned j=1;j<=depth;++j) field+=modes[j-1]*cosl((j+1)*angle);
        mean+=field*field;
    }
    return mean/32.L;
}

int main(void) {
    QftAdmissionShellMap map=qft_admission_shell_map(.8125,1.1875,.8,.6,.35,-.65);
    const double points[][2]={{0.,0.},{1.,0.},{.5,0.},{.75,0.},{-.5,0.},{2.,0.},{2.5,0.},
                              {.215,.438},{-.31,.22},{.665,-.523},{1.125,.25},{.48,-.9}};
    unsigned classes=0;
    for (unsigned d=0;d<=16;++d) {
        for (unsigned i=0;i<sizeof points/sizeof points[0];++i) {
            double p=points[i][0],q=points[i][1];
            QftAdmissionShellSample sample=qft_admission_shell_evaluate(&map,p,q,d);
            long double ref0=physical_norm(&map,p,q,d,0),ref1=physical_norm(&map,p,q,d,1);
            check(fabsl(sample.rho0-ref0)<2.e-12L && fabsl(sample.rho1-4.L*ref1)<8.e-12L,
                  "two physical-space quadratures match Hilbert distances");
            unsigned crossing=d+1u;
            long double head0=(long double)p*p+(long double)q*q;
            long double head1=((long double)p-1.)*((long double)p-1.)+(long double)q*q;
            if (head0>=1. && head1>=.25L) crossing=0;
            for (unsigned j=1;j<=d;++j) {
                long double c=coefficient(&map,p,q,j);
                head0+=c*c; head1+=c*c;
                if (crossing>d && head0>=1. && head1>=.25L) crossing=j;
            }
            check(crossing==sample.cutoff,"first failed finite shell");
            int projected=sample.rho0>0. && 2.L-2.L*p/sqrtl(sample.rho0)<.25L;
            check(qft_admission_shell_handoff(p,sample.rho0)==projected,"radial projection rescue");
            classes|=1u<<((sample.rho0<1.)+2*(sample.rho1<1.));
        }
        QftAdmissionShellSample boundary=qft_admission_shell_evaluate(&map,1.,0.,d);
        check(boundary.rho0==1. && boundary.rho1==0. && boundary.cutoff==d+1u,
              "first ball exactly critical, second ball strictly inside");
    }
    check(classes==15u,"overlap, two single-witness regions, and exterior");
    check(!qft_admission_shell_handoff(.875,1.) && qft_admission_shell_handoff(.875,1.-0x1p-52)
          && !qft_admission_shell_handoff(-1.,1.) && !qft_admission_shell_handoff(0.,0.),
          "strict projected threshold and undefined origin");
    QftAdmissionShellMap later=qft_admission_shell_map(.8125,1.1875,.8,.6,-.65,-.35);
    unsigned changed=0,late_stages=0;
    for (int i=-45;i<75;++i) {
        for (int j=-42;j<42;++j) {
            double p=i/48.,q=j/48.;
            QftAdmissionShellSample a=qft_admission_shell_evaluate(&map,p,q,16);
            QftAdmissionShellSample b=qft_admission_shell_evaluate(&later,p,q,16);
            changed+=(a.rho0<1.)!=(b.rho0<1.) || (a.rho1<1.)!=(b.rho1<1.);
            late_stages+=a.cutoff>=4 && a.cutoff<=16;
        }
    }
    check(changed>100 && late_stages>100,"loop changes strict regions and higher shells contribute");
    printf("Shear Witness Lens passed, 4 strict regions, %u changed grid labels, %u late cutoffs\n",
           changed,late_stages);
    return 0;
}
