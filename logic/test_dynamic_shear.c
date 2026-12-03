#include "qft_dynamic_shear.h"
#include <stdio.h>
#include <stdlib.h>

static const long double tau=6.283185307179586476925286766559005768394L;

static void check(int ok,const char *label) {
    if (!ok) { fprintf(stderr,"Dynamic shear: %s\n",label); exit(1); }
}

static long double wrap(long double t) { return t-floorl(t+.5L); }

typedef struct {
    long double x,y,tx,ty,impulse,return2;
    unsigned return_step,left,right;
} Reference;

static Reference reference(const QftDynamicShearMap *m,long double x,long double y,unsigned n) {
    Reference a={0};
    int rotor=m->variant==QFT_DS_ROTOR;
    if (rotor) { x=wrap(x); y=wrap(y); }
    long double x0=x,y0=y;
    a.ty=1.;
    for (unsigned j=0;j<n;++j) {
        long double g=m->drive[j&3u];
        if (rotor) {
            long double kick=g*sinl(tau*x);
            a.ty+=tau*g*cosl(tau*x)*a.tx;
            a.tx+=a.ty;
            a.impulse+=kick;
            y=wrap(y+kick);
            x=wrap(x+y);
        } else {
            long double center=(j&1u)?m->separation:-m->separation;
            long double rx=x-center,r2=rx*rx+y*y;
            long double angle=2.L*atan2l(g,1.L+m->falloff*r2);
            long double c=cosl(angle),s=sinl(angle);
            x=center+c*rx-s*y;
            y=s*rx+c*y;
            long double u=x+m->separation,v=x-m->separation;
            long double core=(long double)m->separation*m->separation;
            a.left+=u*u+y*y<core;
            a.right+=v*v+y*y<core;
        }
        long double dx=x-x0,dy=y-y0;
        if (rotor) { dx=wrap(dx); dy=wrap(dy); }
        long double d2=dx*dx+dy*dy;
        if (!j || d2<a.return2) { a.return2=d2; a.return_step=j+1u; }
    }
    a.x=x; a.y=y;
    return a;
}

static QftDynamicShearSample evaluate(const QftDynamicShearMap *m,double x,double y,unsigned n,unsigned view) {
    return m->variant==QFT_DS_ROTOR ? qft_ds_rotor(m,x,y,n,view) : qft_ds_vortex(m,x,y,n,view);
}

/* Compare the lifted recurrence directly to both the affine Cayley
   quotient and an independent polar rotation. Include the rectangular
   display extremes, all four gain corners and both branch observers. */
static void check_vortex_lift(void) {
    double worst=0.;
    unsigned branches=0;
    for(unsigned setting=0;setting<4;++setting) {
        double angle=.73*setting;
        QftDynamicShearMap m=qft_dynamic_shear_map(QFT_DS_VORTEX,setting&1?2.:0.,
                                     setting&2?2.:0.,cos(angle),sin(angle),.5*cos(angle),.5*sin(angle));
        for(unsigned j=0;j<19;++j) for(unsigned i=0;i<27;++i) {
            double x=(i+.375)*6./27.-3.,y=(j+.625)*6./19.-3.;
            if(j==0) x*=50.;
            Reference polar=reference(&m,x,y,16);
            double ax=x,ay=y;
            for(unsigned k=0;k<16;++k)
                qft_ds_blink(&ax,&ay,(k&1u)?m.separation:-m.separation,m.drive[k&3u],m.falloff);
            QftDynamicShearSample exchange=qft_ds_vortex(&m,x,y,16,QFT_DS_VORTEX_EXCHANGE);
            QftDynamicShearSample ret=qft_ds_vortex(&m,x,y,16,QFT_DS_VORTEX_RETURN);
            double error=(double)(fabsl(exchange.x-polar.x)+fabsl(exchange.y-polar.y));
            if(error>worst) worst=error;
            check(error<2e-8 && fabs(ax-exchange.x)+fabs(ay-exchange.y)<3e-8,
                  "degree-five lift versus affine quotient and independent polar map");
            check(exchange.left==polar.left && exchange.right==polar.right &&
                  ret.return_step==polar.return_step && fabsl(ret.return2-polar.return2)<2e-8,
                  "homogeneous strict core and closest return order");
            ++branches;
        }
    }
    printf("Vortex lift: %u depth-16 branch comparisons, peak polar error %.3g\n",branches,worst);
}

int main(void) {
    check_vortex_lift();
    double max_orbit=0.,max_tangent=0.,max_det=0.;
    for (int i=-4096;i<=4096;++i) {
        double q=i/8192.,z=qft_ds_fold(q),z2=z*z;
        check(fabsl(qft_ds_sine(q,z,z2)-sinl(tau*q))<7.e-16L &&
              fabsl(qft_ds_cosine(q,z2)-cosl(tau*q))<7.e-16L,"folded trigonometric reference");
    }
    const double seeds[][2]={{-.324,.122},{.237,.448},{.123,-.237},{-.081,-.282},
                              {.019,.001},{.623,-.781},{1.25,1.09375}};
    for (unsigned variant=0;variant<2;++variant) {
        QftDynamicShearMap m=qft_dynamic_shear_map(variant,.82,1.24,.8,.6,.72,-.44);
        QftDynamicShearMap later=qft_dynamic_shear_map(variant,.82,1.24,.8,.6,-.44,-.72);
        for (unsigned i=0;i<sizeof seeds/sizeof seeds[0];++i) {
            double x=seeds[i][0],y=seeds[i][1];
            for (unsigned d=0;d<=16;++d) {
                Reference ref=reference(&m,x,y,d);
                for (unsigned view=0;view<3;++view) {
                    QftDynamicShearSample s=evaluate(&m,x,y,d,view);
                    double err=(double)(fabsl(s.x-ref.x)+fabsl(s.y-ref.y));
                    if (err>max_orbit) max_orbit=err;
                    check(err<2.e-8,"iterated trajectory against long-double reference");
                    if (variant==QFT_DS_ROTOR && view==QFT_DS_ROTOR_STRETCH) {
                        err=(double)((fabsl(s.tx-ref.tx)+fabsl(s.ty-ref.ty))/
                                     (1.L+fabsl(ref.tx)+fabsl(ref.ty)));
                        if (err>max_tangent) max_tangent=err;
                        check(err<2.e-8,"tangent cocycle");
                    }
                    if (variant==QFT_DS_ROTOR && view==QFT_DS_ROTOR_TRANSPORT)
                        check(fabsl(s.impulse-ref.impulse)<2.e-8L,"net momentum without wrap loss");
                    if (variant==QFT_DS_VORTEX && view==QFT_DS_VORTEX_EXCHANGE)
                        check(s.left==ref.left && s.right==ref.right,"disjoint core residence");
                    if ((variant==QFT_DS_ROTOR && view==QFT_DS_ROTOR_RETURN) ||
                        (variant==QFT_DS_VORTEX && view==QFT_DS_VORTEX_RETURN))
                        check(s.return_step==ref.return_step && fabsl(s.return2-ref.return2)<2.e-8L,
                              "closest return and its iteration");
                }
            }
        }
        double x=.113,y=-.238,h=0x1p-22;
        QftDynamicShearSample xp=evaluate(&m,x+h,y,4,0),xm=evaluate(&m,x-h,y,4,0);
        QftDynamicShearSample yp=evaluate(&m,x,y+h,4,0),ym=evaluate(&m,x,y-h,4,0);
        double det=((xp.x-xm.x)*(yp.y-ym.y)-(yp.x-ym.x)*(xp.y-xm.y))/(4.*h*h);
        if (fabs(det-1.)>max_det) max_det=fabs(det-1.);
        check(fabs(det-1.)<2.e-6,"four-step area preservation");
        if (variant==QFT_DS_ROTOR) {
            QftDynamicShearSample r=evaluate(&m,x,y,4,0);
            check(fabs((yp.x-ym.x)/(2.*h)-r.tx)+fabs((yp.y-ym.y)/(2.*h)-r.ty)<2.e-6,
                  "tangent equals derivative of the orbit");
            QftDynamicShearSample ax=evaluate(&m,0.,0.,16,0);
            check(ax.x==0. && ax.y==0.,"phase-pinned fixed point");
        }
        QftDynamicShearSample s0=evaluate(&m,.27,-.11,4,0),t0=evaluate(&later,.27,-.11,4,0);
        QftDynamicShearSample s1=evaluate(&m,-.18,.07,4,0),t1=evaluate(&later,-.18,.07,4,0);
        check(fabs((t1.x-s1.x)-(t0.x-s0.x))+fabs((t1.y-s1.y)-(t0.y-s0.y))>.025,
              "loop deformation differs at distinct seeds");
    }
    double x=.17,y=-.14,rx=x+.73,r2=rx*rx+y*y;
    qft_ds_blink(&x,&y,-.73,2.1,1.7);
    check(fabs((x+.73)*(x+.73)+y*y-r2)<2.e-15,"single blink preserves radius");
    qft_ds_blink(&x,&y,-.73,-2.1,1.7);
    check(fabs(x-.17)+fabs(y+.14)<1.e-14,"reverse pulse undo");
    double ax=x,ay=y,bx=x,by=y;
    qft_ds_blink(&ax,&ay,-.73,2.1,1.7); qft_ds_blink(&ax,&ay,.73,-1.7,1.7);
    qft_ds_blink(&bx,&by,.73,-1.7,1.7); qft_ds_blink(&bx,&by,-.73,2.1,1.7);
    check(fabs(ax-bx)+fabs(ay-by)>.1,"two blinking centers do not commute");
    printf("Rotor and vortex passed. Maximum orbit error %.3g, relative tangent error %.3g, Jacobian determinant error %.3g\n",
           max_orbit,max_tangent,max_det);
    return 0;
}
