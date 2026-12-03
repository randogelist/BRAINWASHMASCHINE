#include <stdio.h>
#include <stdlib.h>
#include "qft_dynamic_wave.h"

static void near(long double actual,long double expected,long double tolerance,const char *label) {
    long double error=actual-expected;
    if (!(error>=-tolerance && error<=tolerance)) {
        fprintf(stderr,"%s: %.17g, expected %.17g\n",label,(double)actual,(double)expected);
        exit(1);
    }
}

typedef struct { long double r,i; } Complex;
static Complex mul(Complex a,Complex b) {
    return (Complex){a.r*b.r-a.i*b.i,a.r*b.i+a.i*b.r};
}

/* Gather each incoming channel from a different neighbouring station.
   The production implementation pushes two outgoing channels at once. */
static void reference_ring(const QftDynamicWaveMap *m,unsigned depth,long double a[2][32]) {
    long double next[2][32];
    a[0][7]=.5L; a[0][8]=.5L; a[0][9]=-.5L;
    a[1][21]=.25L; a[1][22]=-.25L; a[1][23]=.25L; a[1][24]=.25L;
    for (unsigned n=0;n<depth;++n) {
        for (unsigned j=0;j<32;++j) for (unsigned port=0;port<2;++port) {
            unsigned src=(j+(port?1u:31u))%32u;
            int defect=qft_dw_station(src);
            long double t=m->scatter+defect*(long double)m->defect+
                          (n%2?m->drive_im:m->drive_re)*(1.L+.5L*defect);
            long double u=a[0][src],v=a[1][src];
            next[port][j]=port?((1.L-t*t)*v+2.L*t*u)/(1.L+t*t):
                                ((1.L-t*t)*u-2.L*t*v)/(1.L+t*t);
        }
        for (unsigned j=0;j<32;++j) for (unsigned port=0;port<2;++port) a[port][j]=next[port][j];
    }
}

/* Direct summation of the finite Fourier window in long-double arithmetic. */
static void check_window(const QftDynamicWaveMap *m,long double a[2][32],double x,double y) {
    QftWalkReadout measured=qft_dynamic_walk_read(m,x,y);
    long double pos=16.L+(long double)(4.8*x),t=.9L*y;
    int station=(int)pos;
    station-=station>pos;
    long double f=pos-station;
    Complex unit={(1.L-t*t)/(1.L+t*t),2.L*t/(1.L+t*t)},reverse={unit.r,-unit.i};
    Complex start=mul(reverse,reverse),ports[2]={{0}};
    for (unsigned port=0;port<2;++port) {
        Complex power=start;
        for (int k=-2;k<=2;++k) {
            unsigned j=(unsigned)(station+k)&31u;
            long double value=(1.L-f)*a[port][j]+f*a[port][(j+1u)&31u];
            int weight=3-(k<0?-k:k);
            ports[port].r+=weight*value*power.r; ports[port].i+=weight*value*power.i;
            power=mul(power,unit);
        }
    }
    Complex r=ports[0],l=ports[1];
    long double pr=r.r*r.r+r.i*r.i,pl=l.r*l.r+l.i*l.i;
    near(measured.intensity,pr+pl,3e-13L,"window intensity");
    near(measured.current,pr-pl,3e-13L,"window current");
    near(measured.coherence,2.L*(r.i*l.r-r.r*l.i),3e-13L,"window coherence");
}

typedef struct { long double w,x,y,z; } Quaternion;
static Quaternion product(Quaternion a,Quaternion b) {
    return (Quaternion){a.w*b.w-a.x*b.x-a.y*b.y-a.z*b.z,
          a.w*b.x+a.x*b.w+a.y*b.z-a.z*b.y,
          a.w*b.y-a.x*b.z+a.y*b.w+a.z*b.x,
          a.w*b.z+a.x*b.y-a.y*b.x+a.z*b.w};
}
static Quaternion rotate(Quaternion q,Quaternion p) {
    long double norm=q.w*q.w+q.x*q.x+q.y*q.y+q.z*q.z;
    Quaternion inv={q.w/norm,-q.x/norm,-q.y/norm,-q.z/norm};
    return product(product(q,p),inv);
}
static void check_spin(const QftDynamicWaveMap *m,double x,double y,unsigned depth) {
    QftSpinReadout observed=qft_dynamic_spin_read(m,x,y,depth);
    QftSpinReadout geometric=qft_dynamic_spin_project(m,x,y,depth,0);
    near(geometric.end.x,observed.end.x,0.L,"both projections share x");
    near(geometric.end.y,observed.end.y,0.L,"both projections share y");
    near(geometric.end.z,observed.end.z,0.L,"both projections share z");
    long double a=.70L*x,b=.70L*y,r2=a*a+b*b,den=1.L+r2;
    Quaternion p={0.L,2.L*a/den,2.L*b/den,(1.L-r2)/den},start=p;
    Quaternion rigid={1.L,0.L,m->kick_s/(1.L+m->kick_c),0.L};
    long double shear2=0.L;
    for (unsigned i=0;i<depth;++i) {
        p=rotate(rigid,p);
        long double z=p.z,t=m->twist*z+m->offset;
        long double shear=2.L*m->twist*(1.L-z*z)/(1.L+t*t);
        shear2+=shear*shear;
        p=rotate((Quaternion){1.L,0.L,0.L,t},p);
    }
    near(observed.end.x,p.x,3e-9L,"quaternion x");
    near(observed.end.y,p.y,3e-9L,"quaternion y");
    near(observed.end.z,p.z,3e-9L,"quaternion z");
    near(observed.overlap,p.x*start.x+p.y*start.y+p.z*start.z,4e-9L,"spin overlap");
    near(observed.shear2,depth?shear2/depth:0.L,3e-8L,"mean squared tangent shear");
    near(observed.end.x*observed.end.x+observed.end.y*observed.end.y+observed.end.z*observed.end.z,
         1.L,5e-14L,"unit sphere");
}

static void check_control_limits(void) {
    const double orientation[][2]={{1.,0.},{0.,1.},{-1.,0.},{0.,-1.}};
    const double loop[][2]={{0.,0.},{1.,0.},{0.,1.},{-1.,0.},{0.,-1.},{.6,.8},{-.6,-.8}};
    const double seeds[][2]={{0.,0.},{3.,3.},{-3.,-3.},{.375,-1.},{1536.,-768.}};
    const unsigned depths[]={0,1,16};
    for (unsigned gains=0;gains<4;++gains) for (unsigned phase=0;phase<4;++phase) {
        for (unsigned time=0;time<7;++time) for (unsigned n=0;n<3;++n) {
            double lin=(gains&1u)?2.:0.,quad=(gains&2u)?2.:0.;
            QftDynamicWaveMap m=qft_dynamic_wave_map(0,lin,quad,orientation[phase][0],orientation[phase][1],
                                                     loop[time][0],loop[time][1]);
            qft_dynamic_wave_prepare(&m,depths[n]);
            for (unsigned i=0;i<5;++i) {
                double x=seeds[i][0],y=seeds[i][1];
                QftWalkReadout w=qft_dynamic_walk_read(&m,x,y);
                double limit=w.intensity+1e-13;
                if (!(w.intensity>=0. && w.intensity<19.000001 && w.current>=-limit && w.current<=limit &&
                      w.coherence>=-limit && w.coherence<=limit)) {
                    fputs("wave control endpoint violates projection bounds\n",stderr);
                    exit(1);
                }
                QftSpinReadout s=qft_dynamic_spin_read(&m,x,y,depths[n]);
                near(s.end.x*s.end.x+s.end.y*s.end.y+s.end.z*s.end.z,1.,6e-14L,"endpoint sphere");
                if (!(s.overlap>=-1.-1e-13 && s.overlap<=1.+1e-13 && s.shear2>=0. &&
                      s.shear2<=4.*m.twist*m.twist+1e-12)) {
                    fputs("spin control endpoint violates geometric bounds\n",stderr);
                    exit(1);
                }
            }
        }
    }
}

int main(void) {
    check_control_limits();
    QftDynamicWaveMap wave=qft_dynamic_wave_map(0,1.15,.85,.6,.8,-.25,.375);
    QftDynamicWaveMap spin=qft_dynamic_wave_map(1,1.15,.85,.6,.8,-.25,.375);
    for (unsigned depth=0;depth<=16;++depth) {
        qft_dynamic_wave_prepare(&wave,depth);
        long double ref[2][32]={{0}},energy=0.L;
        reference_ring(&wave,depth,ref);
        for (unsigned j=0;j<32;++j) {
            QftWalkPorts ports=wave.ring[j];
            near(ports.r,ref[0][j],3e-15L,"right-moving field");
            near(ports.l,ref[1][j],3e-15L,"left-moving field");
            energy+=ports.r*ports.r+ports.l*ports.l;
        }
        near(energy,1.L,1e-14L,"ring energy");
        for (int j=-3;j<=3;++j) {
            double x=j*1.371,y=(j+1.25)*.703125;
            check_window(&wave,ref,x,y);
            check_spin(&spin,x,y,depth);
        }
    }
    QftDynamicWaveMap other=qft_dynamic_wave_map(0,1.15,.85,.6,.8,.25,-.375);
    qft_dynamic_wave_prepare(&other,16);
    double peak[2]={0};
    for (unsigned j=0;j<32;++j) {
        QftWalkPorts a=wave.ring[j],b=other.ring[j];
        double p=a.r*a.r+a.l*a.l,q=b.r*b.r+b.l*b.l;
        if (p>peak[0]) peak[0]=p;
        if (q>peak[1]) peak[1]=q;
    }
    if (peak[0]-peak[1]<.001 && peak[1]-peak[0]<.001) return 1;
    puts("PASS lossless two-port ring, complex window projections and quaternion kicked top.");
    return 0;
}
