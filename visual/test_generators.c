#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincodec.h>
#include <stdio.h>
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include "bench_hip.h"
#include "../logic/qft_generators.h"
#include "../logic/qft_zeta.h"
#include "archive_ink.h"
#include "zeta_film.h"
#ifndef ZG_AUDIT_WIDE
#define ZG_AUDIT_WIDE 1
#endif
#include "zg_film.h"
enum { W=1080, MAX_BATCH=5, S=360, T=3, Frames=144 };
static unsigned K=5, first=0;
static ZgTable table,reference;
static ZgFilm film[W*W];
static uint32_t gpu[W*W],cpu[W*W],sheet[S*MAX_BATCH*S*T];
static const unsigned ids[]={1,9,10,11,12,2,3,5,13,14,4,6,8};
static const unsigned *num=ids;
static IWICImagingFactory *png;
static int write_png(IWICImagingFactory *factory,const wchar_t *path,
                     const uint32_t *pixels,unsigned width,unsigned height) {
    IWICStream *stream=NULL;
    IWICBitmapEncoder *encoder=NULL;
    IWICBitmapFrameEncode *frame=NULL;
    WICPixelFormatGUID format=GUID_WICPixelFormat24bppBGR;
    UINT stride=3u*width;
    BYTE *row=malloc(stride);
    int ok=row && SUCCEEDED(IWICImagingFactory_CreateStream(factory,&stream)) &&
        SUCCEEDED(IWICStream_InitializeFromFilename(stream,path,GENERIC_WRITE)) &&
        SUCCEEDED(IWICImagingFactory_CreateEncoder(factory,&GUID_ContainerFormatPng,NULL,&encoder)) &&
        SUCCEEDED(IWICBitmapEncoder_Initialize(encoder,(IStream *)stream,WICBitmapEncoderNoCache)) &&
        SUCCEEDED(IWICBitmapEncoder_CreateNewFrame(encoder,&frame,NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_Initialize(frame,NULL)) &&
        SUCCEEDED(IWICBitmapFrameEncode_SetSize(frame,width,height)) &&
        SUCCEEDED(IWICBitmapFrameEncode_SetPixelFormat(frame,&format)) &&
        IsEqualGUID(&format,&GUID_WICPixelFormat24bppBGR);
    for (unsigned y=0;ok && y<height;++y) {
        for (unsigned x=0;x<width;++x) {
            uint32_t color=pixels[(size_t)y*width+x];
            row[3*x]=(BYTE)color;
            row[3*x+1]=(BYTE)(color>>8);
            row[3*x+2]=(BYTE)(color>>16);
        }
        ok=SUCCEEDED(IWICBitmapFrameEncode_WritePixels(frame,1,stride,stride,row));
    }
    if (ok) ok=SUCCEEDED(IWICBitmapFrameEncode_Commit(frame)) && SUCCEEDED(IWICBitmapEncoder_Commit(encoder));
    if (frame) IWICBitmapFrameEncode_Release(frame);
    if (encoder) IWICBitmapEncoder_Release(encoder);
    if (stream) IWICStream_Release(stream);
    free(row);
    return ok;
}

static unsigned channel(float v) { return (unsigned)(255.f*(v<0.f ? 0.f : v>1.f ? 1.f : v)); }
static void draw(const QftVisualSettings *s,unsigned w) {
    unsigned kind=s->base_fractal-QFT_BASE_ZG_TREE;
    ZgParameters p={s->phase,s->linear_gain,s->quadratic_gain,s->dual_gain};
    assert(zg_tune(&table,&reference,kind,s->depth,p));
    ZgCamera c=zg_camera(&table,kind,s->depth,s->view,0.,1.,1.,0.,0.);
    p=zg_evolve(s->base_fractal,p,s->time_re_offset,s->time_im_offset);
    assert(zg_tune_header(&table,&reference,kind,s->depth,p));
    memset(film,0,sizeof film);
    for(unsigned i=0;i<c.count;i++) zg_write_edge(&table,&c,film,w,w,i,0,1);
    if(kind==ZG_WREATH && c.depth>ZG_GRID_DEPTH)
        for(unsigned i=0;i<w*w;i++)film[i]=zg_resolve(film[i]);
    float hc=(float)cos(s->hue),hs=(float)(sin(s->hue)*0.57735026918962576451),ex=(float)s->exposure;
    for(unsigned y=0;y<w;y++) for(unsigned x=0;x<w;x++){
        ArchiveInk a=zg_color(film,x,y,w,w,kind,s->view,1.f);
        float mean=(a.r+a.g+a.b)/3.f;
        assert(isfinite(mean));
        unsigned r=channel(ex*(mean+hc*(a.r-mean)+hs*(a.b-a.g)));
        unsigned g=channel(ex*(mean+hc*(a.g-mean)+hs*(a.r-a.b)));
        unsigned b=channel(ex*(mean+hc*(a.b-mean)+hs*(a.g-a.r)));
        cpu[y*w+x]=(r<<16)|(g<<8)|b;
    }
}
static void save(unsigned k,unsigned view, unsigned mismatch) {
    wchar_t path[96];
    swprintf(path,96,L"build\\zg-%02u-%u-hip.png",num[k],view);
    assert(write_png(png,path,gpu,W,W));
    swprintf(path,96,L"build\\zg-%02u-%u-cpu.png",num[k],view);
    assert(write_png(png,path,cpu,W,W));
    if(mismatch) fprintf(stderr,"mismatches %u\n",mismatch);
    for(unsigned j=0;j<S;j++) for(unsigned i=0;i<S;i++){
        unsigned r=0,g=0,b=0;
        for(unsigned v=0;v<3;v++) for(unsigned u=0;u<3;u++){
            unsigned p=gpu[(j*3+v)*W+i*3+u];
            r+=p>>16;g+=(p>>8)&255;b+=p&255;
        }
        sheet[(view*S+j)*S*K+k*S+i]=((r/9)<<16)|((g/9)<<8)|(b/9);
    }
}
static int cmp(const void *x,const void *y) {
    double a=*(const double *)x,b=*(const double *)y;
    return (a>b)-(a<b);
}
static double ms(void){
    LARGE_INTEGER hz,now;QueryPerformanceFrequency(&hz);QueryPerformanceCounter(&now);
    return 1000.*now.QuadPart/hz.QuadPart;
}
static unsigned diff(unsigned w){
    unsigned mismatch=0;
    for(unsigned i=0;i<w*w;i++) {
        if(gpu[i]!=cpu[i]){
            if(!mismatch) printf(" First diff at %u,%u GPU %06x CPU %06x\n",i%w,i/w,gpu[i],cpu[i]);
            ++mismatch;
        }
    }
    return mismatch;
}
static QftVisualSettings settings(unsigned id,unsigned view,ZgParameters p){
    return (QftVisualSettings){.base_fractal=id,.depth=9,.phase=p.phase,.linear_gain=p.ratio,
        .quadratic_gain=p.shape,.dual_gain=p.extent,.exposure=1.,.view=view};
}
static ZgParameters edit_controls(unsigned id,double f){
    ZgLimits l=zg_limits(id);
    return (ZgParameters){.31*f,.695-.11*f,1.-.33*f,l.extent.initial+.38*f*(l.extent.hi-l.extent.initial)};
}
int main(int argc,char **argv){
    setbuf(stdout,NULL);
    int quick=0;
    for(int i=1;i<argc;i++){
        if(strcmp(argv[i],"quick")==0) quick=1;
        else if(strcmp(argv[i],"2")==0) first=5;
        else if(strcmp(argv[i],"3")==0) first=10;
        else if(strcmp(argv[i],"1")==0) first=0;
        else return 12;
    }
    K=first==10?3u:5u;
    num=ids+first;

    double begin=ms();
    assert(zg_prepare(&reference));
    printf("CPU table prep %.3f ms\n",ms()-begin);
    RenderGpu *g=render_gpu_open();
    if (!g) return 2;
    if(FAILED(CoInitializeEx(NULL,COINIT_MULTITHREADED)))return 10;
    if(FAILED(CoCreateInstance(&CLSID_WICImagingFactory,NULL,CLSCTX_INPROC_SERVER,&IID_IWICImagingFactory,(void **)&png)))return 11;
    printf("GPU %s, compile %.2f ms\n",render_gpu_name(g),render_gpu_compile_ms(g));
    unsigned mismatch=0,checked=0,misses=0;
    for(unsigned k=0;k<K;k++) for(unsigned view=0;view<3;view++){
        unsigned id=QFT_BASE_ZG_TREE+first+k;
        QftVisualSettings s=settings(id,view,zg_defaults(id));
        double t=ms();
        if(!render_gpu_live(g,W,W,&s,gpu)) return 3;
        if(!k && !view) printf("Cold frame with table upload %.3f ms\n",ms()-t);
        draw(&s,W);
        unsigned err=diff(W);
        save(k,view,err);
        mismatch+=err;checked+=W*W;
        printf("id=%02u view=%u full diff=%u\n",num[k],view,err);
        if(quick) continue;
        s=settings(id,view,edit_controls(id,1.));
        s.time_re_offset=.31;s.time_im_offset=-.23;
        if(!render_gpu_live(g,W,W,&s,gpu))return 4;
        if(!memcmp(cpu,gpu,sizeof cpu))return 5;
        draw(&s,W);
        err=diff(W); mismatch+=err;checked+=W*W;
        printf("  offset diff=%u\n",err);
    }
    assert(write_png(png,first==5?L"build\\zg-review-2.png":first==10?L"build\\zg-review-3.png":L"build\\zg-review.png",sheet,K*S,T*S));
    if(!quick) {
        for(unsigned k=0;k<K;k++) for(unsigned d=1;d<=9;++d) {
            unsigned id=QFT_BASE_ZG_TREE+first+k;
            QftVisualSettings s=settings(id,(d-1)%3,edit_controls(id,d/9.));
            s.depth=d;s.exposure=.9;s.hue=.64;s.time_re_offset=.28;s.time_im_offset=-.37;
            if(!render_gpu_live(g,512,512,&s,gpu))return 6;
            draw(&s,512);
            unsigned err=diff(512);mismatch+=err;checked+=512*512;
            if(err)printf("id=%02u depth=%u 512px errors=%u\n",num[k],d,err);
        }
    }
    printf("CPU-HIP mismatches %u / %u pixels\n",mismatch,checked);
    if(!quick && !mismatch) {
        FILE *log=fopen(first==5?"build/zg-v3-frames-2.tsv":first==10?"build/zg-v3-frames-3.tsv":"build/zg-v3-frames.tsv","w"); assert(log);
        fprintf(log,"id\tview\tframe\tms\tmiss\n");
        for(unsigned k=0;k<K;k++) for(unsigned v=0;v<T;v++) {
            double times[Frames],sum=0.;
            unsigned miss=0;
            unsigned id=QFT_BASE_ZG_TREE+first+k;
            for(unsigned j=0;j<Frames+6;j++) {
                double phase=(j-6.)*2.*ZG_PI/Frames;
                QftVisualSettings s=settings(id,v,edit_controls(id,.5+.48*sin(phase)));
                s.time_re_offset=.5*cos(phase);s.time_im_offset=.5*sin(phase);
                double t=ms();
                if(!render_gpu_live(g,W,W,&s,gpu))return 7;
                double dt=ms()-t;
                if(j>=6) {
                    times[j-6]=dt;
                    sum+=dt;
                    miss+=(dt>2.50);
                    fprintf(log,"%02u\t%u\t%u\t%.6f\t%d\n",num[k],v,j-6,dt,dt>2.50);
                }
            }
            qsort(times,Frames,sizeof *times,cmp);
            misses+=miss;
            printf("id=%02u view=%u mean=%.4f p95=%.4f peak=%.4f misses=%u/%u\n",num[k],v,sum/Frames,
                   times[(95*Frames+99)/100-1],times[Frames-1],miss,Frames);
        }
        fclose(log);
        printf("Total misses %u / %u at 2.50 ms\n",misses,K*T*Frames);
    }
    render_gpu_close(g);IWICImagingFactory_Release(png);CoUninitialize();
    return mismatch?8:misses?9:0;
}