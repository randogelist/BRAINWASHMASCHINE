#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qft_five_body.h"
#include "qft_n_body.h"

static void check(int ok,const char *label) {
    if (!ok) {
        fprintf(stderr,"Five-body test: %s\n",label);
        exit(EXIT_FAILURE);
    }
}

static void check_cloud_density(void) {
    const double mass=1.27,eps=QFT_FIVE_BODY_SOFTENING,pi=0x1.921fb54442d18p+1;
    const double center=qft_five_body_surface_density(mass,0.);
    check(fabs(center*pi*eps*eps-mass)<1e-14,"projected density at the center");
    check(qft_five_body_surface_density(mass,eps*eps)==.25*center,"projected density at the scale radius");
    const double markers[]={.5,1.,2.,8.};
    for (unsigned i=0;i<sizeof markers/sizeof markers[0];++i) {
        double r=eps*markers[i],h=eps/65536.;
        double left=(r-h)*(r-h),right=(r+h)*(r+h);
        double enclosed_left=mass*left/(left+eps*eps),enclosed_right=mass*right/(right+eps*eps);
        double annular_density=(enclosed_right-enclosed_left)/(pi*(right-left));
        double expected=qft_five_body_surface_density(mass,r*r);
        check(fabs(annular_density-expected)<1e-8*expected,"density agrees with projected mass in a thin annulus");
    }
    puts("PASS Plummer surface density and enclosed mass");
}

static void check_variable_count(void) {
    QftNBodyOrbit *orbit=calloc(1,sizeof *orbit),*replay=calloc(1,sizeof *replay);
    check(orbit && replay,"variable-count history allocation");
    const unsigned counts[]={1,2,5,QFT_N_BODY_DEFAULT_COUNT,QFT_N_BODY_MAX_COUNT};
    for (unsigned i=0;i<sizeof counts/sizeof counts[0];++i) {
        unsigned count=counts[i];
        check(qft_n_body_seek(orbit,123,count,0.,0.),"seed variable body count");
        const QftFiveBodyState *initial=orbit->history[0];
        double energy=qft_n_body_potential(count,orbit->mass,initial)+qft_n_body_kinetic(count,orbit->mass,initial);
        double total=0.;
        for (unsigned j=0;j<count;++j) total+=orbit->mass[j];
        check(total>=3.25 && total<=6.75,"mass scale follows the five-body scale");
        check(qft_n_body_seek(orbit,123,count,3.125,1.72),"integrate through the history wrap");
        check(qft_n_body_seek(replay,123,count,3.125,1.72),"seek the same seed and body count independently");
        for (unsigned j=0;j<count;++j) {
            double time=3.125-1.72;
            QftFiveBodyPoint a=qft_n_body_position(orbit,j,time),b=qft_n_body_position(replay,j,time);
            check(a.x==b.x && a.y==b.y,"the retained trail agrees across skipped frames");
        }
        check(qft_n_body_seek(orbit,123,count,3.1,1.72) && orbit->index==replay->index,
              "an in-history seek reuses the trajectory");
        const QftFiveBodyState *state=orbit->history[qft_n_body_history_slot(count,orbit->index)];
        QftFiveBodyPoint center={0.,0.},momentum={0.,0.};
        for (unsigned j=0;j<count;++j) {
            center.x+=orbit->mass[j]*state[j].position.x;
            center.y+=orbit->mass[j]*state[j].position.y;
            momentum.x+=orbit->mass[j]*state[j].velocity.x;
            momentum.y+=orbit->mass[j]*state[j].velocity.y;
        }
        double final=qft_n_body_potential(count,orbit->mass,state)+qft_n_body_kinetic(count,orbit->mass,state);
        check(fabs(final-energy)<1e-3*(1.+fabs(energy)),"bounded variable-count energy drift");
        check(hypot(center.x,center.y)<1e-10 && hypot(momentum.x,momentum.y)<1e-11,
              "variable count conserves center of mass and momentum");
        if (count==1) check(state[0].position.x==0. && state[0].position.y==0. &&
                            state[0].velocity.x==0. && state[0].velocity.y==0.,"one mass stays at the center");
        check(qft_n_body_seek(orbit,123,count,0.,0.) && orbit->index==1,"restart regenerates expired samples");
    }
    check(!qft_n_body_seek(orbit,123,0,0.,0.) && !qft_n_body_seek(orbit,123,QFT_N_BODY_MAX_COUNT+1,0.,0.),
          "reject invalid body counts");
    free(replay);
    free(orbit);
    puts("PASS N-body counts, conserved quantities, retained trails and deterministic restart");
}

static void check_potential_field(void) {
    const double eps2=QFT_FIVE_BODY_SOFTENING*QFT_FIVE_BODY_SOFTENING;
    const QftNBodySource pair[]={{{-1.,0.},1.},{{1.,0.},2.}};
    double center=qft_n_body_field_potential(pair,2,0.,0.,eps2);
    double at_mass=qft_n_body_field_potential(pair,2,1.,0.,eps2);
    double far=qft_n_body_field_potential(pair,2,100.,0.,eps2);
    check(fabs(center+3./sqrt(1.+eps2))<1e-14,"potential adds contributions from both masses");
    check(fabs(at_mass+2./sqrt(eps2)+1./sqrt(4.+eps2))<1e-14,"softening leaves a finite well at a body");
    check(at_mass<center && center<far && far<0.,"the signed potential vanishes far from the system");
    const double eps=QFT_FIVE_BODY_SOFTENING;
    check(qft_n_body_herglotz(pair,2,0.,0.,0.,eps)==center,"Herglotz boundary reproduces the original potential");
    check(qft_n_body_herglotz(pair,2,0.,0.,1.,eps)>center,"potential depth decreases with altitude");
    const double x=.31,y=.27,z=.74,h=0x1p-10;
    double mid=qft_n_body_herglotz(pair,2,x,y,z,eps);
    double laplace=qft_n_body_herglotz(pair,2,x-h,y,z,eps)+qft_n_body_herglotz(pair,2,x+h,y,z,eps)+
                   qft_n_body_herglotz(pair,2,x,y-h,z,eps)+qft_n_body_herglotz(pair,2,x,y+h,z,eps)+
                   qft_n_body_herglotz(pair,2,x,y,z-h,eps)+qft_n_body_herglotz(pair,2,x,y,z+h,eps)-6.*mid;
    check(fabs(laplace/(h*h))<1e-5,"Herglotz extension is harmonic above the plane");
}

int main(void) {
    check_cloud_density();
    check_potential_field();
    check_variable_count();
    const uint64_t seeds[]={0,1,UINT64_MAX,UINT64_C(0x8000000000000000),UINT64_C(0x87ce35a91dd46f20)};
    QftFiveBodyOrbit *orbit=malloc(sizeof *orbit),*repeat=malloc(sizeof *repeat);
    check(orbit && repeat,"trajectory allocation");
    double peak_energy=0.,peak_momentum=0.,peak_angular=0.,peak_center=0.,peak_refinement=0.;
    for (size_t s=0;s<sizeof seeds/sizeof seeds[0];++s) {
        qft_five_body_simulate(seeds[s],orbit);
        qft_five_body_simulate(seeds[s],repeat);
        check(!memcmp(orbit,repeat,sizeof *orbit),"seed reproduces the complete orbit");
        const double *mass=orbit->mass;
        double initial_energy=qft_five_body_kinetic(mass,orbit->sample[0])+qft_five_body_potential(mass,orbit->sample[0]);
        double initial_angular=0.;
        check(initial_energy<0.,"seed starts bound in total energy");
        for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
            check(mass[i]>=.65 && mass[i]<=1.35,"positive seeded mass");
            QftFiveBodyState b=orbit->sample[0][i];
            initial_angular+=mass[i]*(b.position.x*b.velocity.y-b.position.y*b.velocity.x);
        }
        for (unsigned k=0;k<QFT_FIVE_BODY_SAMPLES;++k) {
            const QftFiveBodyState *state=orbit->sample[k];
            double x=0.,y=0.,px=0.,py=0.,angular=0.;
            for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
                QftFiveBodyState b=state[i];
                x+=mass[i]*b.position.x;y+=mass[i]*b.position.y;
                px+=mass[i]*b.velocity.x;py+=mass[i]*b.velocity.y;
                angular+=mass[i]*(b.position.x*b.velocity.y-b.position.y*b.velocity.x);
            }
            double energy=qft_five_body_kinetic(mass,state)+qft_five_body_potential(mass,state);
            check(isfinite(energy) && isfinite(angular),"finite trajectory");
            peak_energy=fmax(peak_energy,fabs(energy-initial_energy)/fabs(initial_energy));
            peak_center=fmax(peak_center,hypot(x,y));
            peak_momentum=fmax(peak_momentum,hypot(px,py));
            peak_angular=fmax(peak_angular,fabs(angular-initial_angular));
        }

        QftFiveBodyState fine[QFT_FIVE_BODY_COUNT];
        QftFiveBodyPoint acc[QFT_FIVE_BODY_COUNT];
        memcpy(fine,orbit->sample[0],sizeof fine);
        const double refined=.5*QFT_FIVE_BODY_STEP;
        qft_five_body_acceleration(mass,fine,acc);
        for (unsigned step=0;step<(unsigned)(1./refined);++step)
            qft_five_body_step(mass,fine,acc,refined);
        for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
            QftFiveBodyPoint coarse=orbit->sample[QFT_FIVE_BODY_SAMPLES_PER_SECOND][i].position;
            peak_refinement=fmax(peak_refinement,hypot(coarse.x-fine[i].position.x,coarse.y-fine[i].position.y));
        }
    }
    qft_five_body_simulate(0,orbit);
    QftFiveBodyCursor playback={0},replay={0};
    QftFiveBodyPoint before[QFT_FIVE_BODY_COUNT],after[QFT_FIVE_BODY_COUNT];
    check(qft_five_body_sample(&playback,0,15.999,before),"continuous sample before the old boundary");
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        QftFiveBodyPoint p=qft_five_body_position(orbit,i,15.999);
        check(p.x==before[i].x && p.y==before[i].y,"continuous playback agrees with the original integrator");
    }
    check(qft_five_body_sample(&playback,0,16.001,after),"continuous sample after the old boundary");
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i)
        check(hypot(before[i].x-after[i].x,before[i].y-after[i].y)<.03,"trajectory is continuous across time 16");
    check(qft_five_body_sample(&playback,0,64.25,before) && qft_five_body_sample(&replay,0,64.25,after) &&
          !memcmp(before,after,sizeof before),"replay is independent of intermediate render requests");
    check(qft_five_body_sample(&playback,0,0.,after),"restart");
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        QftFiveBodyPoint p=orbit->sample[0][i].position;
        check(p.x==after[i].x && p.y==after[i].y,"restart preserves the seed and restores the initial state");
    }
    check(!qft_five_body_sample(&playback,0,-1.,after) && !qft_five_body_sample(&playback,0,INFINITY,after),
          "reject invalid playback time");
    puts("PASS continuous five-body playback, skipped frames, and restart");
    qft_five_body_simulate(UINT64_C(0x8000000000000000),repeat);
    check(memcmp(orbit->sample[0],repeat->sample[0],sizeof orbit->sample[0])!=0,"the high seed bit changes the initial state");
    QftFiveBodyPoint a=qft_five_body_position(orbit,0,-1.);
    QftFiveBodyPoint b=qft_five_body_position(orbit,0,QFT_FIVE_BODY_SECONDS+1.);
    check(a.x==orbit->sample[0][0].position.x && b.y==orbit->sample[QFT_FIVE_BODY_SAMPLES-1][0].position.y,
          "playback sampling clamps at both ends");
    printf("Five seeds over 16 units: energy drift %.9g, momentum %.9g, angular momentum drift %.9g, center moment %.9g\n",
           peak_energy,peak_momentum,peak_angular,peak_center);
    printf("One-unit step refinement, maximum position difference %.9g\n",peak_refinement);
    check(peak_energy<1e-3,"relative energy drift stays below 0.1 percent");
    check(peak_momentum<1e-11 && peak_angular<1e-11 && peak_center<1e-10,"linear and angular momentum are conserved");
    check(peak_refinement<1e-3,"first time unit agrees with half-step simulation");
    free(repeat);free(orbit);
    puts("PASS five-body seed, fixed-step trajectory, invariants and refinement");
    return EXIT_SUCCESS;
}
