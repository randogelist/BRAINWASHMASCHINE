/* Native full-resolution gallery checks with the same CPU drawing code as
   the per-family comparison. This tool opens no window. */
#define ZG_AUDIT_WIDE 1
#define main zg_test_family_main
#include "test_generators.c"
#undef main
#include "zg_index.h"
#include <inttypes.h>
enum { Side=180, Page=10*Side, N=ZG_GALLERY_COUNT, Run=24 };
static uint32_t atlas[Page*Page];
static void thumbnail(unsigned index){
    static const char *numbers[]={"75557","26227","71747","71717","55711","74717","74757","71111","75757","75717"};
    unsigned x0=(index%10)*Side,y0=(index/10)*Side;
    for(unsigned y=0;y<Side;y++)for(unsigned x=0;x<Side;x++) {
        unsigned red=0,green=0,blue=0;
        for(unsigned j=0;j<6;j++)for(unsigned i=0;i<6;i++) {
            uint32_t p=gpu[(y*6+j)*W+x*6+i];
            red+=p>>16;green+=(p>>8)&255;blue+=p&255;
        }
        atlas[(y0+y)*Page+x0+x]=((red/36)<<16)|((green/36)<<8)|(blue/36);
    }
    for(unsigned j=0;j<16;j++)for(unsigned i=0;i<28;i++){
        unsigned digit=i/9,d=(index+1)/(digit==0?100:digit==1?10:1)%10;
        int mark=(j>=3&&j<13&&i%9>=2&&i%9<8&&((numbers[d][(j-3)/2]-'0')&(4>>((i%9-2)/2))));
        atlas[(y0+j)*Page+x0+i]=mark?0xc1cae0:0x0d1528;
    }
}
int main(int argc,char **argv){
    int pilot=argc>1&&!strcmp(argv[1],"pilot");
    int deep=argc>1&&!strcmp(argv[1],"deep");
    unsigned depth=deep?16u:9u;
    setbuf(stdout,NULL);
    if(!CreateDirectoryW(L"gallery",NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return 1;
    if(deep && !CreateDirectoryW(L"gallery\\depth-16",NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS)return 1;
    assert(zg_prepare(&reference));
    RenderGpu *g=render_gpu_open();
    if(!g)return 2;
    if(FAILED(CoInitializeEx(NULL,COINIT_MULTITHREADED)))return 3;
    if(FAILED(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void **)&png)))return 4;
    FILE *log=pilot?NULL:fopen(deep?"gallery/depth-16/verification.tsv":"gallery/verification.tsv","w");
    FILE *timing=pilot?NULL:fopen(deep?"gallery/depth-16/frames.tsv":"gallery/frames.tsv","w");
    if(!pilot){
        assert(log&&timing);
        fprintf(log,"number\toperator\tphase\tratio\tshape\textent\tscreen_radius\tneutral_rgb_hash\tmismatches\tpeak_ms\tmisses\tvisible_pixels\n");
        fprintf(timing,"number\tview\tframe\tms\tmiss\n");
    }
    uint64_t codes[N]={0},pixels=0;
    unsigned mismatches=0,late=0,duplicates=0,frames=0;
    double worst=0.;
    for(unsigned k=0;k<N;k++) {
        unsigned id=zg_gallery_id(k),kind=id-QFT_BASE_ZG_TREE;
        ZgParameters p=zg_gallery_parameters(k);
        if(!zg_valid(id,p)){fprintf(stderr,"Bad preset %u\n",k+1);return 5;}
        QftVisualSettings s=settings(id,0,p);
        unsigned miss=0,err=0,visible=0;
        double peak=0.,size=0.;
        for(unsigned v=0;v<(pilot||deep?1u:3u);v++){
            s=settings(id,v,p);
            s.depth=depth;
            s.exposure=zg_gallery_exposure(k);
            if(!render_gpu_live(g,W,W,&s,gpu))return 6;
            if(!pilot) {
                draw(&s,W);
                err+=diff(W);
                pixels+=(uint64_t)W*W;
            }
            if(!v) {
                if(pilot)assert(zg_tune(&table,&reference,kind,9,p));
                ZgCamera camera=zg_camera(&table,kind,depth,0,0.,1.,1.,0.,0.);
                for(unsigned j=0;j<camera.count;j++) {
                    ZgEdge e=zg_edge(&table,kind,depth,j);
                    size=fmax(size,fmax(fabs(e.b.x),fabs(e.b.y))/camera.radius);
                }
                /* A shared rounding bug can make both references equally
                   dark. Require a visible foreground on the luminous sheet. */
                for(unsigned j=0;j<W*W;j++){
                    unsigned value=gpu[j];
                    visible+=((value>>16)&255u)>=64u || ((value>>8)&255u)>=64u || (value&255u)>=64u;
                }
                if(visible<400u){fprintf(stderr,"Item %03u too faint (%u pixels)\n",k+1,visible);return 10;}
                thumbnail(k);
                uint64_t h=UINT64_C(14695981039346656037);
                for(unsigned j=0;j<W*W;j++)h=(h^gpu[j])*UINT64_C(1099511628211);
                for(unsigned j=0;j<k;j++)if(h==codes[j])++duplicates;
                codes[k]=h;
                if(!pilot) {
                    wchar_t path[96];
                    swprintf(path,96,deep?L"gallery\\depth-16\\%03u.png":L"gallery\\%03u.png",k+1);
                    assert(write_png(png,path,gpu,W,W));
                }
            }
            if(!pilot)for(unsigned j=0;j<Run+3;j++){
                double a=(j-3.)*2.*ZG_PI/Run;
                s.time_re_offset=(deep?.38:.5)*cos(a);s.time_im_offset=(deep?.38:.5)*sin(a);
                double t=ms();
                if(!render_gpu_live(g,W,W,&s,gpu))return 7;
                double dt=ms()-t;
                if(j>=3){
                    miss+=dt>2.50;peak=fmax(peak,dt);frames++;
                    fprintf(timing,"%03u\t%u\t%u\t%.6f\t%u\n",k+1,v,j-3,dt,(unsigned)(dt>2.5));
                }
            }
        }
        if(!pilot)fprintf(log,"%03u\t%s\t%.17g\t%.17g\t%.17g\t%.17g\t%.5f\t%016" PRIx64 "\t%u\t%.5f\t%u\t%u\n",
            k+1,qft_candidate_revision(id),p.phase,p.ratio,p.shape,p.extent,size,codes[k],err,peak,miss,visible);
        if(err||miss||size>.986||size<.66)printf("Item %03u radius %.3f changed=%u late=%u peak=%.4f\n",k+1,size,err,miss,peak);
        if(!pilot && !((k+1)%10))printf("%u/%u checked\n",k+1,N);
        mismatches+=err;late+=miss;worst=fmax(worst,peak);
    }
    assert(write_png(png,pilot?L"build\\zg-pilot.png":deep?L"gallery\\depth-16\\overview.png":L"gallery\\overview.png",atlas,Page,Page));
    if(!pilot){
        fclose(log);fclose(timing);
        if(!duplicates && !mismatches) {
            if(deep)assert(zg_write_index("gallery/depth-16/index.html",16));
            assert(zg_write_index("gallery/index.html",9));
        }
    }
    printf("duplicates=%u RGB errors=%u/%" PRIu64 " misses=%u/%u peak=%.5f ms\n",duplicates,mismatches,pixels,late,frames,worst);
    render_gpu_close(g);IWICImagingFactory_Release(png);CoUninitialize();
    return mismatches||duplicates?8:late?9:0;
}
