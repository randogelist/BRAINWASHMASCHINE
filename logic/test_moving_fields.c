#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "qft_moving_fields.h"

static void check(int ok,const char *label) {
    if (!ok) {
        fprintf(stderr,"Moving fields test: %s\n",label);
        exit(EXIT_FAILURE);
    }
}

static void reciprocal_point(const QftMovingField *f,double x,double y,double *u,double *v) {
    const QftFieldSource a=f->source[0],b=f->source[1];
    double ax=x-a.x,ay=y-a.y,bx=x-b.x,by=y-b.y;
    double ap=(.66+.68*f->shape)/(ax*ax+ay*ay+.055);
    double bp=(.40+.42*f->shape)/(bx*bx+by*by+.055);
    *u=x+ap*ax+bp*by;
    *v=y-ap*ay+bp*bx;
}

static void check_layer(QftMovingField driver) {
    const double h=0x1p-16,x=.27,y=-.84;
    for (unsigned kind=0;kind<5;++kind) {
        driver.kind=kind;
        QftLayeredField layer={.driver=driver,.strength=1.07,.x_section=-.32,.y_section=.24};
        double xl=x-h,yl=y,xr=x+h,yr=y,xb=x,yb=y-h,xt=x,yt=y+h;
        qft_field_layer(&layer,&xl,&yl);
        qft_field_layer(&layer,&xr,&yr);
        qft_field_layer(&layer,&xb,&yb);
        qft_field_layer(&layer,&xt,&yt);
        double det=((xr-xl)*(yt-yb)-(xt-xb)*(yr-yl))/(4.*h*h);
        check(fabs(det-1.)<2e-6,"the coupled shears preserve area");
        double px=x,py=y;
        qft_field_layer(&layer,&px,&py);
        check(fabs(px-x)+fabs(py-y)>.01,"the driver displaces the sample");
        layer.strength=0.;
        px=x;py=y;
        qft_field_layer(&layer,&px,&py);
        check(px==x && py==y,"exact zero coupling");
    }
}

static void check_orbit(void) {
    QftOrbitField map={.kick={{-.65,.24,.63,.76,.9,.72},{.52,-.72,.69,.58,-.8,-1.2}}};
    QftFieldSource a={.x=-1.,.y=.5},b={.x=1.,.y=-.5};
    qft_orbit_separate(&a,&b,.5);
    check(a.x==-1.5 && b.x==1.5 && a.y==.75 && b.y==-.75,"kick separation preserves the midpoint");
    check(qft_orbit_kick_gain(.75,0,1.)==1.5 && qft_orbit_kick_gain(.75,1,1.)==0. &&
          qft_orbit_kick_gain(.75,0,-1.)==0. && qft_orbit_kick_gain(.75,1,-1.)==-1.5,
          "kick balance can isolate either kick");
    const double x=.31,y=-.35,h=0x1p-16;
    double px=x,py=y;
    qft_field_orbit(&map,0,&px,&py);
    check(px==x && py==y,"exact zero iterations");
    qft_field_orbit(&map,2,&px,&py);
    check(fabs(px-x)+fabs(py-y)>.01,"the composed kicks move the sample");
    QftOrbitField reversed=map;
    reversed.kick[0]=map.kick[1];
    reversed.kick[1]=map.kick[0];
    double rx=x,ry=y;
    qft_field_orbit(&reversed,2,&rx,&ry);
    check(hypot(rx-px,ry-py)>.01,"changing the kick order changes the orbit");
    double xl=x-h,yl=y,xr=x+h,yr=y,xb=x,yb=y-h,xt=x,yt=y+h;
    qft_field_orbit(&map,6,&xl,&yl);
    qft_field_orbit(&map,6,&xr,&yr);
    qft_field_orbit(&map,6,&xb,&yb);
    qft_field_orbit(&map,6,&xt,&yt);
    double det=((xr-xl)*(yt-yb)-(xt-xb)*(yr-yl))/(4.*h*h);
    check(fabs(det-1.)<2e-6,"iterated shears preserve area");
}

int main(void) {
    const double tau=0x1.921fb54442d18p+2;
    for (int i=-8192;i<=8192;++i) {
        double turn=i/1024.;
        check(fabs(qft_field_sine(turn)-sin(tau*turn))<7e-10,"sine approximation");
    }
    QftMovingField f={.source={{-1.,0.,1.,0.,0.},{1.,0.,1.,0.,0.},{0.,3.,1.,0.,0.},{0.,-3.,1.,0.,0.}},
                      .c=1.,.scale=1.,.shape=.8};
    double r=0.,im=0.;
    const double x=.31,y=-.27,h=0x1p-17;
    for (unsigned i=0;i<3;++i) {
        double dx=x-f.source[i].x,dy=y-f.source[i].y,radius=sqrt(dx*dx+dy*dy+.023);
        double a=tau*radius*(.68+.46*f.shape+.16*i),weight=1./(1.+.38*radius);
        r+=weight*cos(a);
        im+=weight*sin(a);
    }
    check(fabs(qft_moving_field(&f,x,y).primary-.39*(r*r+im*im))<3e-9,"coherent intensity against complex phasors");
    check(fabs(qft_field_wave_intensity(&f,x,y)-(r*r+im*im))<6e-9,"pairwise intensity agrees with complex phasors");

    f.kind=1;
    check(qft_moving_field(&f,-1.,0.).probe>0. && qft_moving_field(&f,1.,0.).probe<0.,
          "cusp separates three-real-root and one-real-root regions");

    f.kind=2;
    double gx=(qft_moving_field(&f,x+h,y).probe-qft_moving_field(&f,x-h,y).probe)/(1.3*h);
    double gy=(qft_moving_field(&f,x,y+h).probe-qft_moving_field(&f,x,y-h).probe)/(1.3*h);
    check(fabs(qft_moving_field(&f,x,y).primary-.22*hypot(gx,gy))<2e-9,"analytic dipole gradient");

    f.kind=3;
    check(qft_moving_field(&f,0.,0.).primary==1.35 && qft_moving_field(&f,.75,0.).primary<.03,
          "front gap vanishes at a meeting line");

    f.kind=4;
    double ul,vl,ur,vr,ub,vb,ut,vt;
    reciprocal_point(&f,x-h,y,&ul,&vl);
    reciprocal_point(&f,x+h,y,&ur,&vr);
    reciprocal_point(&f,x,y-h,&ub,&vb);
    reciprocal_point(&f,x,y+h,&ut,&vt);
    double det=((ur-ul)*(vt-vb)-(ut-ub)*(vr-vl))/(4.*h*h);
    check(fabs(qft_moving_field(&f,x,y).probe-det)<5e-8,"analytic reciprocal-warp determinant");
    check_layer(f);
    check_orbit();
    puts("PASS moving fields: operators, area-preserving shears, zero iterations and kick order");
    return EXIT_SUCCESS;
}
