#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "qft_runner_maps.h"
#include "qft_advanced_maps.h"
#include "qft_geometric_maps.h"
#include "qft_structure_maps.h"

static void check(int ok,const char *label) {
    if (!ok) {
        fprintf(stderr,"Runner map test: %s\n",label);
        exit(EXIT_FAILURE);
    }
}

static void check_extended_maps(void) {
    QftMapPoint start={.36,-.49},p=start;
    QftQuadraticKick lozi={1.61,.27,-.32};
    p=qft_lozi_kick(p,lozi);
    QftMapPoint inverse={p.y+lozi.shift,(p.x-1.+lozi.a*fabs(p.y)-lozi.shift)/lozi.b};
    check(hypot(start.x-inverse.x,start.y-inverse.y)<2e-15,"Lozi branches are invertible");

    p=qft_tinkerbell_kick((QftMapPoint){.25,-.5},(QftTinkerbellKick){.75,-.5,.5,.75,.125});
    check(p.x==.234375 && p.y==-.4375,"quadratic and linear parts act together");

    QftSpiralKick spiral={{-.17,.21},.25,1.31,.84};
    p=qft_spiral_kick(start,spiral);
    double expected=spiral.contraction*hypot(start.x-spiral.center.x,start.y-spiral.center.y);
    check(fabs(hypot(p.x-spiral.center.x-spiral.push,p.y-spiral.center.y)-expected)<1e-15,
          "Cayley kick preserves radius up to the specified contraction");

    const QftCatKick cat={.58,.15,-.13};
    const double h=0x1p-17;
    start=(QftMapPoint){.20,-.12};
    for (unsigned stage=0;stage<2;++stage) {
        p=qft_cat_kick(start,cat,stage);
        QftMapPoint shifted={start.x+2.,start.y-4.};
        shifted=qft_cat_kick(shifted,cat,stage);
        check(hypot(shifted.x-p.x,shifted.y-p.y)<3e-15,"translation by the period respects the torus map");
        QftMapPoint a=qft_cat_kick((QftMapPoint){start.x-h,start.y},cat,stage);
        QftMapPoint b=qft_cat_kick((QftMapPoint){start.x+h,start.y},cat,stage);
        QftMapPoint c=qft_cat_kick((QftMapPoint){start.x,start.y-h},cat,stage);
        QftMapPoint d=qft_cat_kick((QftMapPoint){start.x,start.y+h},cat,stage);
        double jacobian=((b.x-a.x)*(d.y-c.y)-(b.y-a.y)*(d.x-c.x))/(4.*h*h);
        check(fabs(jacobian-1.)<2e-10,"both modular kicks preserve local area");
    }

    QftRelayState state={.125,-.5,.875},shifted={2.125,1.5,2.875};
    const QftRelayKick relay={{.25,.375,.5},{.125,-.125,.375}};
    for (unsigned i=0;i<2;++i) {
        QftRelayState a=qft_relay_kick(state,&relay,i),b=qft_relay_kick(shifted,&relay,i);
        check(a.a==b.a && a.b==b.b && a.c==b.c,"a common relay offset leaves the normalized state invariant");
    }
}

static void check_advanced_maps(void) {
    const QftMapPoint p={.31,-.42},memory={.25,.78},c={-.48,.26},a={.38,-.13};
    QftMapPoint next=qft_complex_henon_step(p,memory,c,a);
    QftMapPoint square=qft_complex_product(p,p);
    QftMapPoint residual={square.x+c.x-next.x,square.y+c.y-next.y};
    QftMapPoint recovered=qft_complex_product(residual,(QftMapPoint){a.x,-a.y});
    double mass=a.x*a.x+a.y*a.y;
    check(hypot(recovered.x/mass-memory.x,recovered.y/mass-memory.y)<2e-15,"complex Henon recovers its memory");

    QftTraceTriple t={.37,.25,.42};
    double invariant=qft_fricke_invariant(t);
    for (unsigned i=0;i<32;++i) {
        t=qft_trace_step(t);
        check(fabs(qft_fricke_invariant(t)-invariant)<7e-15,"Fibonacci trace map preserves the Fricke invariant");
    }

    const double h=0x1p-16;
    QftLensPlane lens={{.18,-.34},.92,.26,.16};
    QftMapPoint center=p,xl={p.x-h,p.y},xr={p.x+h,p.y},yb={p.x,p.y-h},yt={p.x,p.y+h};
    QftMapJacobian j=qft_lens_step(&center,&lens);
    qft_lens_step(&xl,&lens);
    qft_lens_step(&xr,&lens);
    qft_lens_step(&yb,&lens);
    qft_lens_step(&yt,&lens);
    check(fabs(j.xx-(xr.x-xl.x)/(2.*h))<1e-8 && fabs(j.xy-(yt.x-yb.x)/(2.*h))<1e-8 &&
          fabs(j.yx-(xr.y-xl.y)/(2.*h))<1e-8 && fabs(j.yy-(yt.y-yb.y)/(2.*h))<1e-8,
          "lens Jacobian matches the centered derivative");

    QftMapQuaternion u=qft_map_cayley(.52,.33,-.16),v=qft_map_cayley(-.34,.42,.29);
    QftMapQuaternion loop=qft_map_commutator(u,v),back=qft_map_commutator(v,u);
    QftMapQuaternion literal=qft_map_quaternion_product(qft_map_quaternion_product(u,v),
                                                        qft_map_quaternion_inverse(qft_map_quaternion_product(v,u)));
    check(fabs(loop.w-literal.w)+fabs(loop.x-literal.x)+fabs(loop.y-literal.y)+fabs(loop.z-literal.z)<2e-15,
          "reduced commutator agrees with the full quaternion product");
    check(fabs(loop.w-back.w)+fabs(loop.x+back.x)+fabs(loop.y+back.y)+fabs(loop.z+back.z)<2e-15,
          "reversing the loop reverses its rotation");
    double nx=u.y*v.z-u.z*v.y,ny=u.z*v.x-u.x*v.z,nz=u.x*v.y-u.y*v.x;
    check(fabs(1.-loop.w-2.*(nx*nx+ny*ny+nz*nz))<2e-15,"commutator trace measures nonparallel rotation axes");

    const QftResonanceStage shear={3.71,-4.12,.21,-.37};
    QftMapPoint seed=p;
    j=(QftMapJacobian){1.,0.,0.,1.};
    for (unsigned i=0;i<6;++i) {
        qft_resonance_step(&seed,&j,&shear);
        check(fabs(j.xx*j.yy-j.xy*j.yx-1.)<2e-11,"coupled shears preserve local area");
    }

    for (unsigned kind=QFT_ADV_HENON;kind<=QFT_ADV_RESONANCE;++kind) {
        QftAdvancedMap one=qft_advanced_map(kind,0.,1.,0.,0.,0.);
        QftAdvancedMap two=qft_advanced_map(kind,17.,2.,4.,.75,1.);
        unsigned diff=0;
        for (int iy=-8;iy<=8;++iy) for (int ix=-8;ix<=8;++ix) {
            double x=ix*.37,y=iy*.37;
            QftMapReading d=qft_advanced_read(kind,&one,x,y,4),e=qft_advanced_read(kind,&two,x,y,6);
            check(isfinite(d.intensity) && isfinite(d.polarity) && isfinite(d.level) &&
                  isfinite(e.intensity) && isfinite(e.polarity) && isfinite(e.level),"finite advanced portrait sample");
            diff+=d.intensity!=e.intensity || d.polarity!=e.polarity || d.level!=e.level;
        }
        check(diff>100,"the advanced controls change the portrait");
    }
}

static void check_geometric_maps(void) {
    const QftMapPoint start={.71,1.23};
    double initial=qft_lyness_invariant(start,1.);
    QftMapPoint p=start;
    for (unsigned i=0;i<5;++i) {
        p=qft_lyness_step(p,1.);
        check(fabs(qft_lyness_invariant(p,1.)-initial)<9e-15,"unit Lyness invariant");
    }
    check(hypot(p.x-start.x,p.y-start.y)<1e-15,"unit Lyness orbit returns after five steps");

    QftHarperMap uniform={.phase_cos=1.,.hop2={1.,1.}};
    QftMapReading center=qft_harper_read(&uniform,0.,0.,5);
    QftMapReading upper=qft_harper_read(&uniform,0.,2.,5);
    QftMapReading lower=qft_harper_read(&uniform,0.,-2.,5);
    check(fabs(center.polarity-1./3.)<1e-15 && upper.polarity==1. &&
          fabs(lower.polarity+2./3.)<1e-15,"Sturm counts on a uniform open chain");

    QftMapPoint n={1.,0.},ray={-.8,.6};
    double critical;
    check(qft_snell(&ray,n,.67,&critical) && fabs(ray.y-.402)<2e-15 &&
          fabs(qft_map_norm2(ray)-1.)<2e-15,"Snell transmission preserves the unit ray and scaled tangent");
    ray=(QftMapPoint){-.8,.6};
    check(!qft_snell(&ray,n,2.,&critical) && critical<0. && ray.x==.8 && ray.y==.6,
          "negative Snell discriminant gives total internal reflection");
    p=(QftMapPoint){1.,0.};
    ray=(QftMapPoint){-.8,.6};
    for (unsigned i=0;i<6;++i) {
        p.x+=1.6*ray.x;p.y+=1.6*ray.y;
        double cosine=p.x*ray.x+p.y*ray.y;
        check(fabs(qft_map_norm2(p)-1.)<2e-14 && fabs(cosine-.8)<2e-14,
              "successive circular reflections preserve incidence and chord length");
        ray.x-=1.6*p.x;ray.y-=1.6*p.y;
    }

    QftGeometricMap m=qft_geometric_map(QFT_GEOM_MOBIUS,7.,1.4,.2,.4,-.3,6);
    QftDiskTransform transform=m.rule.disk.end;
    check(fabs(qft_map_norm2(transform.a)-qft_map_norm2(transform.b)-1.)<2e-14,"disk cascade lies in SU(1,1)");
    QftMapPoint seed={.32,-.44};
    double stretch;
    p=qft_disk_apply(transform,seed,&stretch);
    double metric=(1.-qft_map_norm2(p))/(1.-qft_map_norm2(seed));
    check(fabs(metric-stretch)<2e-14 && qft_map_norm2(p)<1.,"disk derivative agrees with the hyperbolic metric");

    m=qft_geometric_map(QFT_GEOM_GRASSMANN,13.,1.,.3,-.25,.36,6);
    double plucker[6];
    qft_grassmann_read(&m.rule.grassmann,.51,.29,plucker);
    double relation=plucker[0]*plucker[5]-plucker[1]*plucker[4]+plucker[2]*plucker[3];
    check(fabs(relation)<2e-13,"transported two-plane satisfies the Plucker relation");

    for (unsigned kind=QFT_GEOM_LYNESS;kind<=QFT_GEOM_GRASSMANN;++kind) {
        QftGeometricMap opening=qft_geometric_map(kind,0.,1.,0.,0.,0.,4);
        QftGeometricMap changed=qft_geometric_map(kind,17.,2.,4.,.75,1.,6);
        unsigned different=0;
        for (int iy=-8;iy<=8;++iy) for (int ix=-8;ix<=8;++ix) {
            double x=ix*.37,y=iy*.37;
            QftMapReading a=qft_geometric_read(kind,&opening,x,y,4),b=qft_geometric_read(kind,&changed,x,y,6);
            check(isfinite(a.intensity) && isfinite(a.polarity) && isfinite(a.level) &&
                  isfinite(b.intensity) && isfinite(b.polarity) && isfinite(b.level),"finite geometric portrait sample");
            different+=a.intensity!=b.intensity || a.polarity!=b.polarity || a.level!=b.level;
        }
        check(different>100,"the geometric driving controls change the portrait");
    }
}

static void check_structure_maps(void) {
    const double a=-.60,b=.90;
    const QftCurvePoint p={.34,sqrt(qft_curve_value(.34,a,b)),0};
    const QftCurvePoint q={.72,sqrt(qft_curve_value(.72,a,b)),0};
    const QftCurvePoint inverse={q.x,-q.y,0};
    QftCurvePoint sum=qft_curve_add(p,q,a),twice=qft_curve_add(p,p,a);
    check(!sum.infinity && fabs(sum.y*sum.y-qft_curve_value(sum.x,a,b))<1e-12,"a chord sum stays on the cubic");
    check(!twice.infinity && fabs(twice.y*twice.y-qft_curve_value(twice.x,a,b))<1e-12,"elliptic doubling stays on the cubic");
    QftCurvePoint recovered=qft_curve_add(sum,inverse,a);
    check(fabs(recovered.x-p.x)+fabs(recovered.y-p.y)<1e-12,"inverse addition recovers the first point");
    check(qft_curve_add(q,inverse,a).infinity,"opposite elliptic branches meet at infinity");

    QftSymmetric3 m={.52,-.35,.49,.28,-.43,.31};
    double trace=m.d0+m.d1+m.d2,energy=qft_symmetric_energy(m);
    qft_jacobi_rotate(&m.d0,&m.d1,&m.e01,&m.e02,&m.e12,1.);
    check(fabs(m.e01)<1e-14,"a full Jacobi step annihilates its pivot");
    qft_jacobi_rotate(&m.d1,&m.d2,&m.e12,&m.e01,&m.e02,.55);
    qft_jacobi_rotate(&m.d0,&m.d2,&m.e02,&m.e01,&m.e12,.61);
    check(fabs(m.d0+m.d1+m.d2-trace)<1e-14 && fabs(qft_symmetric_energy(m)-energy)<1e-14,
          "Jacobi rotations preserve trace and Frobenius energy");

    const QftUmbilicStage stage={{.32,-.18},{.38,.26},.81};
    const double h=0x1p-17;
    QftMapPoint center={.54,.19},left={.54-h,.19},right={.54+h,.19},below={.54,.19-h},above={.54,.19+h};
    QftMapJacobian jacobian=qft_umbilic_step(&center,&stage);
    qft_umbilic_step(&left,&stage);
    qft_umbilic_step(&right,&stage);
    qft_umbilic_step(&below,&stage);
    qft_umbilic_step(&above,&stage);
    check(fabs((right.x-left.x)/(2.*h)-jacobian.xx)<1e-9 &&
          fabs((right.y-left.y)/(2.*h)-jacobian.yx)<1e-9 &&
          fabs((above.x-below.x)/(2.*h)-jacobian.xy)<1e-9 &&
          fabs((above.y-below.y)/(2.*h)-jacobian.yy)<1e-9,"the umbilic Jacobian agrees with a two-axis difference");

    const QftHyperbolicMirror mirror={{1.34,0.},1.34*1.34-1.};
    const QftMapPoint original={.66,.13};
    QftMapPoint reflection=qft_hyperbolic_invert(original,&mirror);
    QftMapPoint returned=qft_hyperbolic_invert(reflection,&mirror);
    check(qft_map_norm2(reflection)<1. && fabs(returned.x-original.x)+fabs(returned.y-original.y)<1e-14,
          "a geodesic inversion stays in the disk and squares to identity");

    double coefficients[7];
    const double walls[]={.31,.45,.53};
    qft_yang_coefficients(coefficients,walls,6);
    for (unsigned i=0;i<7;++i)
        check(fabs(coefficients[i]-coefficients[6-i])<2e-14,"Ising spin reversal pairs the partition coefficients");
    qft_yang_coefficients(coefficients,walls,2);
    check(coefficients[0]==1. && coefficients[2]==1. && fabs(coefficients[1]-2.*walls[0]*walls[1])<1e-14,
          "the two-site ring counts both unlike-spin bonds");
    QftMapPoint derivative;
    QftMapPoint value=qft_yang_polynomial(coefficients,2,(QftMapPoint){.2,.3},&derivative);
    check(fabs(value.x-(.95+.2*coefficients[1]))<1e-14 && fabs(value.y-(.12+.3*coefficients[1]))<1e-14 &&
          fabs(derivative.x-(.4+coefficients[1]))<1e-14 && fabs(derivative.y-.6)<1e-14,
          "complex Horner evaluation and its derivative agree with the two-site polynomial");

    for (unsigned kind=QFT_STRUCT_ELLIPTIC;kind<=QFT_STRUCT_YANG;++kind) {
        QftStructureField opening=qft_structure_map(kind,0.,1.,0.,0.,0.,4);
        QftStructureField changed=qft_structure_map(kind,17.,1.60,.53,-.42,.61,6);
        unsigned different=0;
        for (int iy=-8;iy<=8;++iy) for (int ix=-8;ix<=8;++ix) {
            double x=ix*.37,y=iy*.37;
            QftMapReading first=qft_structure_read(kind,&opening,x,y,4);
            QftMapReading second=qft_structure_read(kind,&changed,x,y,6);
            check(isfinite(first.intensity) && isfinite(first.polarity) && isfinite(first.level) &&
                  isfinite(second.intensity) && isfinite(second.polarity) && isfinite(second.level),
                  "the structure maps produce finite portrait samples");
            different+=first.intensity!=second.intensity || first.polarity!=second.polarity || first.level!=second.level;
        }
        check(different>100,"changing the structure maps changes their portraits");
    }
}

int main(void) {
    check_structure_maps();
    check_extended_maps();
    check_geometric_maps();
    check_advanced_maps();
    QftMapPoint p={.36,-.49},start=p;
    QftQuadraticKick henon={1.21,.27,-.32};
    p=qft_henon_kick(p,henon);
    QftMapPoint inverse={p.y+henon.shift,(p.x-henon.a+p.y*p.y-henon.shift)/henon.b};
    check(hypot(start.x-inverse.x,start.y-inverse.y)<2e-15,"quadratic map is invertible when b is nonzero");

    QftMcMillanKick kick={1.7,-.21};
    p=start;
    double initial=qft_mcmillan_invariant(p,kick);
    for (unsigned i=0;i<32;++i) {
        p=qft_mcmillan_kick(p,kick);
        check(fabs(qft_mcmillan_invariant(p,kick)-initial)<2e-13,"one fixed McMillan stage preserves its invariant");
    }

    const double axis=.65,inv_axis2=1./(axis*axis);
    p=(QftMapPoint){.6,.8*axis};
    QftMapPoint direction={-.42,-.33};
    double speed2=direction.x*direction.x+direction.y*direction.y;
    for (unsigned i=0;i<24;++i) {
        check(qft_ellipse_reflect(&p,&direction,inv_axis2)>0.,"billiard flight is forward");
        check(fabs(p.x*p.x+inv_axis2*p.y*p.y-1.)<2e-13,"specular hit stays on the ellipse");
        check(fabs(direction.x*direction.x+direction.y*direction.y-speed2)<2e-13,"specular reflection preserves speed");
    }

    double a=.27,b=.41,c=.32;
    const QftCyclicRates rates={.78,.65,.49};
    for (unsigned i=0;i<24;++i) {
        qft_cyclic_kick(&a,&b,&c,rates);
        check(a>=0. && b>=0. && c>=0. && fabs(a+b+c-1.)<2e-14,"cyclic kick preserves nonnegative total occupancy");
    }

    const double edges[]={.78,.81,.74};
    const QftMapPoint outside[]={{1.32,.11},{-.61,1.3},{-.55,-1.34}};
    for (unsigned i=0;i<3;++i) {
        p=outside[i];
        check(qft_mirror_fold(&p,edges)==i+1,"mirror walk chooses the violated side");
        check(qft_mirror_fold(&p,edges)==0,"reflection puts the chosen sample inside the triangle");
    }

    for (unsigned kind=QFT_MAP_HENON;kind<=QFT_MAP_RELAY;++kind) {
        const QftRunnerMap opening=qft_runner_map(kind,0.,1.,0.,0.,0.);
        const QftRunnerMap changed=qft_runner_map(kind,17.,2.,4.,.75,1.);
        unsigned diff=0;
        for (int iy=-8;iy<=8;++iy) for (int ix=-8;ix<=8;++ix) {
            double x=ix*.37,y=iy*.37;
            QftMapReading d,e;
            if (kind<=QFT_MAP_MIRROR) {
                d=qft_runner_read(&opening,x,y,4);
                e=qft_runner_read(&changed,x,y,6);
            } else {
                d=qft_extended_map_read(&opening,x,y,4);
                e=qft_extended_map_read(&changed,x,y,6);
            }
            check(isfinite(d.intensity) && isfinite(d.polarity) && isfinite(d.level) &&
                  isfinite(e.intensity) && isfinite(e.polarity) && isfinite(e.level),"finite portrait sample");
            diff+=d.intensity!=e.intensity || d.polarity!=e.polarity || d.level!=e.level;
        }
        check(diff>100,"the driven map changes the sampled portrait");
    }
    puts("PASS runner maps: algebraic, spectral, optical and geometric invariants");
    return EXIT_SUCCESS;
}
