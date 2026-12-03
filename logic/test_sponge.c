#include "qft_sponge.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static int fail(const char *object) { fprintf(stderr,"Menger check failed: %s\n",object); return 1; }

static unsigned direct_level(unsigned x,unsigned y,unsigned z,unsigned depth) {
    unsigned level=0;
    for (unsigned j=depth;j;j--) {
        unsigned count=(x%3==1)+(y%3==1)+(z%3==1);
        if (count>=2) level=j;
        x/=3;y/=3;z/=3;
    }
    return level;
}

static QftSpongeSample section(QftSpongeMap m,double x,double y) {
    x*=m.scale;y*=m.scale;
    return qft_sponge_evaluate(x+.5,y+.5,m.height+m.tilt_x*x+m.tilt_y*y,8);
}

int main(void) {
    unsigned side=1,expected=1,carpet=1,dust=1;
    for (unsigned depth=0;depth<=3;++depth) {
        unsigned keep=0,base=0,mid=0;
        for (unsigned x=0;x<side;++x) for (unsigned y=0;y<side;++y) {
            double u=(x+.5)/side,v=(y+.5)/side;
            base+=!qft_sponge_evaluate(u,v,0.,depth).mask;
            mid+=!qft_sponge_evaluate(u,v,.5,depth).mask;
            for (unsigned z=0;z<side;++z) {
                QftSpongeSample p=qft_sponge_evaluate(u,v,(z+.5)/side,depth);
                if (!p.inside || p.level!=direct_level(x,y,z,depth)) return fail("voxel address");
                if (!p.mask) ++keep;
            }
        }
        if (keep!=expected || base!=carpet || mid!=dust) return fail("voxel and slice counts");
        side*=3;expected*=20;carpet*=8;dust*=4;
    }
    if (qft_sponge_evaluate(1.,.2,.3,2).inside || qft_sponge_evaluate(-.1,.2,.3,2).inside)
        return fail("half-open bounds");
    QftSpongeSample two=qft_sponge_evaluate(.5,.5,.1,1),three=qft_sponge_evaluate(.5,.5,.5,1);
    if (two.mask!=3 || two.wall2!=.25 || three.mask!=7 || three.wall2!=.5) return fail("cut walls");
    QftSpongeMap a=qft_sponge_map(1.,1.,1.,0.,.5,0.),b=qft_sponge_map(1.,1.,1.,0.,0.,.5);
    unsigned changed=0;
    for (int i=0;i<64;++i) for (int j=0;j<64;++j) {
        double x=(i+.5)/12.-2.6,y=(j+.5)/12.-2.6;
        QftSpongeSample first=section(a,x,y),second=section(b,x,y);
        changed+=first.mask!=second.mask || first.level!=second.level;
    }
    if (a.tilt_x==b.tilt_x || a.tilt_y==b.tilt_y || changed<128) return fail("moving section");
    printf("Menger volume 20^d, boundary carpet 8^d and middle dust 4^d verified; %u/4096 addresses changed.\n",changed);
    return 0;
}
