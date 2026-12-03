/* The central square of a rectangular live frame must equal a square render
   at the same pixel pitch, including kernels with distinct time paths. */
#include <stdio.h>
#include <string.h>
#include "bench_hip.h"

enum { SIDE=129, LONG_SIDE=257 };
static uint32_t square[SIDE*SIDE],rectangle[SIDE*LONG_SIDE];

static int check_crop(RenderGpu *gpu,const QftVisualSettings *settings,unsigned width,unsigned height) {
    if (!render_gpu_live(gpu,width,height,settings,rectangle)) return 0;
    unsigned left=(width-SIDE)/2,top=(height-SIDE)/2;
    for (unsigned y=0;y<SIDE;++y) {
        if (memcmp(square+y*SIDE,rectangle+(top+y)*width+left,SIDE*sizeof *square)) {
            fprintf(stderr,"Crop mismatch at row %u for operator %u, view %u, %ux%u\n",
                    y,settings->base_fractal,settings->view,width,height);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    RenderGpu *gpu=render_gpu_open();
    if (!gpu) return 1;
    const unsigned models[]={QFT_BASE_CRITICAL_DUAL,QFT_BASE_HALLEY,QFT_BASE_SEXTIC,
        QFT_BASE_JULIA,QFT_BASE_MCMULLEN,QFT_BASE_PHOENIX,QFT_BASE_GASKET,
        QFT_BASE_LATTES,QFT_BASE_CAYLEY,QFT_BASE_LINKED_TWIST,QFT_BASE_PASCAL_CARRY,
        QFT_BASE_FORCED_LOGISTIC,QFT_BASE_TALBOT,QFT_BASE_GGH_TORUS,QFT_BASE_QQRH_WEDGE,
        QFT_BASE_WEDGE_CLOVER,QFT_BASE_WEDGE_MIRROR,QFT_BASE_WEDGE_ECHO,QFT_BASE_WEDGE_FOLD,QFT_BASE_WEDGE_GATE,
        QFT_BASE_CIRCLE_PACKING,QFT_BASE_GOLAY_PAIR,QFT_BASE_OPEN_BAKER,QFT_BASE_MENGER_SECTION,
        QFT_BASE_ADMISSION_ORBIT,QFT_BASE_ADMISSION_SHELL,
        QFT_BASE_KICKED_ROTOR,QFT_BASE_BLINKING_VORTEX,QFT_BASE_SCATTERING_WALK,
        QFT_BASE_KICKED_SPIN,QFT_BASE_ECHO_LATTICE,
        QFT_BASE_WITNESS_RELAY,QFT_BASE_SCHUR_DISK,QFT_BASE_CONE_COCYCLE,
        QFT_BASE_FOURIER_ATLAS,QFT_BASE_SYLVESTER_GATE,
        QFT_BASE_FORCED_ADMISSION,QFT_BASE_CRITICAL_DUAL};
    QftVisualSettings settings={.depth=6,.seed=UINT64_C(0xe005000000a0003b),.phase=.25,.linear_gain=1.,.quadratic_gain=1.,
                                .dual_gain=1.,.exposure=1.};
    int ok=1;
    unsigned comparisons=0;
    for (size_t i=0;ok && i<sizeof models/sizeof models[0];++i) {
        settings.base_fractal=models[i];
        settings.shear_reversal=models[i]==QFT_BASE_LINKED_TWIST?.875:0.;
        settings.time_im_offset=i?.375:0.;
        for (settings.view=0;ok && settings.view<3;++settings.view) {
            ok=render_gpu_live(gpu,SIDE,SIDE,&settings,square) &&
               check_crop(gpu,&settings,LONG_SIDE,SIDE) && check_crop(gpu,&settings,SIDE,LONG_SIDE);
            if (ok) comparisons+=2;
        }
    }
    render_gpu_close(gpu);
    if (ok) printf("%u landscape and portrait GPU crops matched their complete square reference.\n",comparisons);
    return ok?0:1;
}
