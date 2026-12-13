#define ZG_AUDIT_WIDE 1
#define main zg_family_main
#include "test_generators.c"
#undef main
#include "zg_gallery.h"
#include <inttypes.h>
enum { F=24 };
static const unsigned slots[ZG_TYPES]={11,2,3,29,7,1,4,8,38,5,6,10,9};

static QftVisualSettings sample(unsigned slot,unsigned d,unsigned v,double a,double r) {
    unsigned id=zg_gallery_id(slot);
    ZgParameters p=zg_gallery_parameters(slot);
    QftVisualSettings s=settings(id,v,p);
    s.depth=d;s.exposure=zg_gallery_exposure(slot);
    s.time_re_offset=r*cos(a); s.time_im_offset=r*sin(a);
    return s;
}
static void check_paths(void){
    for(unsigned k=0;k<ZG_GALLERY_COUNT;k++){
        unsigned id=zg_gallery_id(k);
        ZgLimits l=zg_limits(id);
        ZgParameters p=zg_gallery_parameters(k);
        assert(zg_same(zg_evolve(id,p,0.,0.),p));
        assert(!zg_same(zg_evolve(id,p,.38,0.),zg_evolve(id,p,-.38,0.)));
        for(unsigned j=0;j<17;j++){
            ZgParameters q=j==16?p:(ZgParameters){
                j&1?l.phase.hi:l.phase.lo,j&2?l.ratio.hi:l.ratio.lo,
                j&4?l.shape.hi:l.shape.lo,j&8?l.extent.hi:l.extent.lo};
            for(unsigned i=0;i<256;i++){
                double a=2.*ZG_PI*i/256.;
                assert(zg_valid(id,zg_evolve(id,q,cos(a),sin(a))));
            }
        }
    }
    puts("PASS 100 centers, 16 boundary settings per center, 256 clock phases, exact zero");
}
int main(int argc,char **argv){
    int pilot=argc>1&&!strcmp(argv[1],"pilot");
    int sweep=argc>1&&!strcmp(argv[1],"sweep");
    setbuf(stdout,NULL);
    check_paths();
    assert(zg_prepare(&reference));
    RenderGpu *g=render_gpu_open();if(!g)return 2;
    if(FAILED(CoInitializeEx(NULL,COINIT_MULTITHREADED)))return 3;
    if(FAILED(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void **)&png)))return 4;
    unsigned mismatches=0,misses=0,total=0;
    uint64_t checked=0;
    FILE *log=fopen(pilot?"build/zg-deep-pilot.tsv":sweep?"build/zg-deep-sweep.tsv":"build/zg-deep-frames.tsv","w"); assert(log);
    fprintf(log,"item\tkind\tdepth\tview\tframe\tms\tmiss\n");
    for(unsigned k=0;k<(sweep?ZG_GALLERY_COUNT:ZG_TYPES);k++){
        unsigned slot=sweep?k:slots[k]-1;
        unsigned kind=zg_gallery_id(slot)-QFT_BASE_ZG_TREE;
        if(!sweep)assert(kind==k);
        unsigned count=zg_count(kind,16,6);
        for(unsigned v=0;v<(pilot||sweep?1u:3u);v++){
            QftVisualSettings s=sample(slot,16,v,.44,.38);
            if(!render_gpu_live(g,W,W,&s,gpu))return 5;
            if(!sweep){
                wchar_t name[100];
                swprintf(name,100,L"build\\zg-deep-%03u-%u.png",slot+1,v);
                assert(write_png(png,name,gpu,W,W));
            }
            if(!pilot && !sweep){
                draw(&s,W);
                unsigned diff0=diff(W);
                if(diff0)printf("id %u view %u diff %u\n",slot+1,v,diff0);
                mismatches+=diff0;checked+=W*W;
                if(v==0){
                    for(unsigned d=10;d<16;d++){
                        s=sample(slot,d,(d-10)%3,d*.82,.73);
                        if(!render_gpu_live(g,512,512,&s,gpu))return 6;
                        draw(&s,512);mismatches+=diff(512);checked+=512*512;
                    }
                }
            }
            unsigned n=pilot?8u:sweep?12u:F,late=0;
            double sum=0.,peak=0.;
            for(unsigned i=0;i<n+3;i++){
                s=sample(slot,16,v,(i-3.)*2.*ZG_PI/n,.38);
                double t=ms();
                if(!render_gpu_live(g,W,W,&s,gpu))return 7;
                double dt=ms()-t;
                if(i<3)continue;
                sum+=dt; peak=fmax(peak,dt); late+=dt>2.50;
                fprintf(log,"%03u\t%u\t16\t%u\t%u\t%.6f\t%u\n",slot+1,kind,v,i-3,dt,(unsigned)(dt>2.50));
            }
            printf("item=%03u kind=%u primitives=%u view=%u mean=%.3f peak=%.3f late=%u/%u\n",slot+1,kind,count,v,sum/n,peak,late,n);
            misses+=late; total+=n;
        }
    }
    fclose(log);
    printf("RGB errors %u / %" PRIu64 " pixels. Missed %u / %u at 2.50 ms.\n",mismatches,checked,misses,total);
    render_gpu_close(g);IWICImagingFactory_Release(png);CoUninitialize();
    return mismatches?8:misses?9:0;
}
