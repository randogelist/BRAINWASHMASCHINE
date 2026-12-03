#include "qft_talbot.h"
#include <stdio.h>
#include <stdlib.h>

static const long double tau=6.283185307179586476925286766559005768394L;
static void check(int ok,const char *label) {
    if (!ok) {fprintf(stderr,"Talbot diffraction: %s\n",label);exit(1);}
}

typedef struct {long double re,im;} Exact;
typedef struct {Exact wave,dx,dy;} ExactSample;

/* Evaluate each signed Fourier mode with its own wave vector. The test
   does not use either recurrence or the grouped standing-wave expression. */
static ExactSample direct(double x,double y,double time,unsigned depth,double linear,double quadratic,double phase) {
    (void)linear;
    ExactSample out={{.4375L,0.L},{0.L,0.L},{0.L,0.L}};
    long double ax=.875L+.25L*sinl(phase),ay=.6875L+.25L*cosl(phase);
    long double dg=-.8125L+.1875L*sinl(phase),decay=.46875L+.09375L*(quadratic-1.);
    long double weight=1.L;
    const int dirs[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,-1},{1,-1},{-1,1}};
    for (unsigned j=0;j<depth;j++,weight*=decay) {
        long double k=1u<<j;
        for (int d=0;d<8;d++) {
            long double kx=dirs[d][0]*k,ky=dirs[d][1]*k;
            long double space=remainderl(kx*x+ky*y,1.L),clock=remainderl((kx*kx+ky*ky)*time,1.L);
            long double arg=tau*(space-clock),amp=weight*(d<2?.5L*ax:d<4?.5L*ay:.25L*dg);
            long double re=amp*cosl(arg),im=amp*sinl(arg);
            out.wave.re+=re;out.wave.im+=im;
            out.dx.re-=kx*im;out.dx.im+=kx*re;
            out.dy.re-=ky*im;out.dy.im+=ky*re;
        }
    }
    return out;
}

static void compare(QftWave a,Exact b,long double tolerance,const char *label) {
    check(fabsl(a.re-b.re)<=tolerance*(1.L+fabsl(b.re)) &&
          fabsl(a.im-b.im)<=tolerance*(1.L+fabsl(b.im)),label);
}

typedef struct {double mass,mode;} Density;
static Density density(double t) {
    enum {N=64,D=4};
    QftTalbotMap map=qft_talbot_map(1.,1.,1.,0.,t);
    long double sum=0.,re=0.,im=0.;
    for (unsigned i=0;i<N;i++) for(unsigned j=0;j<N;j++) {
        double x=(double)i/N,y=(double)j/N;
        QftWave p=qft_talbot_evaluate(&map,x,y,D,0).wave;
        long double rho=p.re*(long double)p.re+p.im*(long double)p.im;
        sum+=rho;re+=rho*cosl(tau*x);im-=rho*sinl(tau*x);
    }
    long double predicted=.4375L*.4375L,w=1.L;
    for (unsigned i=0;i<D;i++,w*=.46875L)
        predicted+=w*w*(.5L*(.875L*.875L+.9375L*.9375L)+.25L*.8125L*.8125L);
    long double norm=(long double)N*N;
    check(fabsl(sum/norm-predicted)<2.e-13L,"resolved-grid Parseval mass");
    return (Density){(double)(sum/norm),(double)(hypotl(re,im)/norm)};
}

int main(void) {
    for (unsigned i=0;i<97;i++) {
        double x=((int)(i*11%97)-48)/71.,y=((int)(i*37%97)-44)/83.;
        double time=((int)(i*29%97)-40)/103.,phase=((int)i-50)/19.;
        unsigned d=i%17;
        double quadratic=(i%9)*.25;
        QftTalbotMap map=qft_talbot_map(1.25,quadratic,cos(phase),sin(phase),time);
        QftTalbotSample p=qft_talbot_evaluate(&map,x,y,d,1);
        ExactSample expected=direct(x,y,time,d,1.25,quadratic,phase);
        compare(p.wave,expected.wave,4.e-12L,"independent dispersive Fourier sum");
        compare(p.dx,expected.dx,2.e-9L,"analytic x derivative");
        compare(p.dy,expected.dy,2.e-9L,"analytic y derivative");
        QftTalbotSample flip=qft_talbot_evaluate(&map,-x,-y,d,1);
        check(p.wave.re==flip.wave.re && p.wave.im==flip.wave.im &&
              p.dx.re==-flip.dx.re && p.dx.im==-flip.dx.im && p.dy.re==-flip.dy.re &&
              p.dy.im==-flip.dy.im,"exact spatial reflection");
        QftTalbotMap reverse=qft_talbot_map(1.25,quadratic,cos(phase),sin(phase),-time);
        QftWave q=qft_talbot_evaluate(&reverse,x,y,d,0).wave;
        check(q.re==p.wave.re && q.im==-p.wave.im,"time reversal");
    }
    QftTalbotMap initial=qft_talbot_map(1.,1.,1.,0.,0.),revived=qft_talbot_map(1.,1.,1.,0.,1.);
    for (unsigned j=0;j<16;j++) {
        check(initial.bands[j].axis.re==revived.bands[j].axis.re &&
              initial.bands[j].diagonal.re==revived.bands[j].diagonal.re &&
              !revived.bands[j].axis.im && !revived.bands[j].diagonal.im,"exact full revival");
    }
    QftTalbotMap quarter=qft_talbot_map(1.,1.,1.,0.,.25);
    check(quarter.bands[0].axis.re==0. && quarter.bands[0].axis.im==-1. &&
          quarter.bands[0].diagonal.re==.8125 && !quarter.bands[0].diagonal.im &&
          quarter.bands[1].axis.re==.46875 && !quarter.bands[1].axis.im,"axial/diagonal phase dispersion");
    QftTalbotSample dc=qft_talbot_evaluate(&quarter,.31,-.42,0,1);
    check(dc.wave.re==.4375 && !dc.wave.im && !dc.dx.re && !dc.dy.im,"DC-only depth");
    Density a=density(0.),b=density(.09375),c=density(1.);
    check(fabs(a.mass-b.mass)<2.e-13 && fabs(a.mode-b.mode)>.05 && a.mode==c.mode,
          "intensity mode changes magnitude under evolution and revives");
    printf("PASS Talbot: mass %.12f, |density mode (1,0)| %.12f -> %.12f -> %.12f\n",
           a.mass,a.mode,b.mode,c.mode);
    return 0;
}
