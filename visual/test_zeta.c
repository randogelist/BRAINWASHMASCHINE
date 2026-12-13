#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <stdlib.h>
#include "bench_hip.h"
#include "../logic/qft_archive.h"
#include "archive_ink.h"
enum { W=1080, K=5, S=360, T=4 };
static uint32_t frame[W*W],sheet[S*K*S*T],previous[W*W];
static unsigned channel(float v) { return (unsigned)(255.f*(v<0.f ? 0.f : v>1.f ? 1.f : v)); }
#include "../logic/qft_zeta.h"
#include "zeta_film.h"
static ZetaFilm film[W*W];
static void draw(const ZetaMap *m,unsigned view) {
    if(m->kind>=ZP_NEWTON)return;
    memset(film,0,sizeof film);
    for(unsigned i=0;i<m->count;i++)zf_stroke(m,film,W,W,view,i,0,1);
}
static unsigned cpu(const ZetaMap *m,unsigned x,unsigned y,unsigned view) {
    ArchiveInk c=m->kind<ZP_NEWTON?zf_color(film,x,y,W,W,m->kind,view,1.f):zf_field(m,x,y,W,W,view,1.f);
    float mean=(c.r+c.g+c.b)/3.f;
    assert(isfinite(mean));
    return (channel(mean+(c.r-mean))<<16)|(channel(mean+(c.g-mean))<<8)|channel(mean+(c.b-mean));
}
static void check_math(void) {
    assert(fabs(zp_defect(1)-.2020569031595942854)<1.e-15);
    double sum=0.,scale=0.;
    for(int j=1;j<=32;j++) {
        sum+=zp_defect(j);
        scale+=ldexp(zp_defect(j),2-2*j);
    }
    assert(fabs(sum-.25)<1.e-15 && fabs(scale-8.*log(2.)+16./3.)<1.e-14);
    ZetaMap m=zp_map(ZP_TREE,10,0.,1.,1.,.5,0.);
    assert(m.count==21*(2048-2));
    for(unsigned i=0;i<2046;i++) {
        ZetaEdge e=zp_edge(&m,i,0);
        assert(fabs(m.length[e.level-1]-ldexp(m.length[0],2-2*(int)e.level))<1.e-15);
        unsigned node=i+2;
        double x=m.radius,y=0.,p=0.;
        for(unsigned j=0;j<e.level;j++){
            p+=((node>>(e.level-1-j))&1?1.:-1.)*(ZP_PI/7.+(ZP_PI/5.)*zp_defect(j+1));
            x+=cos(p)*m.length[j]; y+=sin(p)*m.length[j];
        }
        assert(fabs(x-e.end.x)<1.e-14 && fabs(y-e.end.y)<1.e-14);
    }
    m=zp_map(ZP_NEWTON,10,0.,1.,1.,.5,0.);
    for(int j=0;j<=13;j++){
        ArchiveZ z=aq_z(.16*j-1.,.5),eta=aq_z(.345,.15),one=aq_z(1.,0.);
        ArchiveZ w=aq_add(aq_scale(z,6.),aq_z(9.,0.)),f=aq_z(0,0),d=one;
        for(int n=2;n<=4;n++){
            ArchiveZ q=aq_sub(aq_z(n*n,0.),w);
            f=aq_add(f,aq_div(aq_z(1./n,0.),q));
            d=aq_mul(d,aq_scale(q,-1./6.));
        }
        ArchiveZ ref=aq_div(aq_mul(d,aq_sub(one,aq_mul(eta,aq_mul(w,f)))),aq_add(one,aq_scale(eta,13./12.)));
        assert(aq_norm(aq_sub(ref,zp_polynomial(&m,z)))<1.e-25);
    }
}
static void write_sheet(void) {
    BITMAPFILEHEADER f={0};
    BITMAPINFOHEADER b={0};
    f.bfType=0x4d42;f.bfOffBits=sizeof f+sizeof b;f.bfSize=f.bfOffBits+sizeof sheet;
    b.biSize=sizeof b;b.biWidth=S*K;b.biHeight=-S*T;b.biPlanes=1;b.biBitCount=32;
    FILE *p=fopen("build/zeta.bmp","wb");assert(p);
    fwrite(&f,1,sizeof f,p);fwrite(&b,1,sizeof b,p);fwrite(sheet,1,sizeof sheet,p);fclose(p);
}
static void tile(unsigned k,unsigned j) {
    for(unsigned i=0;i<S;i++) for(unsigned h=0;h<S;h++)
        sheet[(j*S+i)*K*S+k*S+h]=frame[(i*3+1)*W+h*3+1];
}
int main(int argc,char **argv) {
    check_math();
    if(argc>1 && !strcmp(argv[1],"math")) return 0;
    int cpu_only=argc>1 && !strcmp(argv[1],"cpu"),full=argc>1 && !strcmp(argv[1],"full");
    RenderGpu *g=cpu_only?NULL:render_gpu_open();
    if (!cpu_only && !g) return 2;
    if(g) printf("GPU %s\n",render_gpu_name(g));
    LARGE_INTEGER hz,ta,tb;QueryPerformanceFrequency(&hz);
    for(unsigned k=0;k<K;k++) {
        QftVisualSettings s={.base_fractal=QFT_BASE_ZETA_TREE+k,.depth=10,.linear_gain=1.,.quadratic_gain=1.,.dual_gain=1.,.exposure=1.};
        unsigned mismatch=0,checked=0;
        for(unsigned j=0;j<T;j++) {
            double phase=j*1.5707963267948966;
            s.time_re_offset=.5*cos(phase);s.time_im_offset=.5*sin(phase);
            ZetaMap m=zp_map(k,s.depth,0.,1.,1.,s.time_re_offset,s.time_im_offset);draw(&m,s.view);
            if(g && !render_gpu_live(g,W,W,&s,frame)) return 3;
            unsigned stride=cpu_only?3:full && !j?1:29;
            for(unsigned y=cpu_only;y<W;y+=stride) for(unsigned x=cpu_only;x<W;x+=stride) {
                unsigned expected=cpu(&m,x,y,s.view);
                if (cpu_only) frame[y*W+x]=expected;
                else if (frame[y*W+x]!=expected) mismatch++;
                checked++;
            }
            if(j) assert(memcmp(frame,previous,sizeof frame)!=0);
            memcpy(previous,frame,sizeof frame); tile(k,j);
        }
        printf("k=%u mismatches=%u/%u\n",k,mismatch,checked);
        if(mismatch>0) return 4;
        if(!g) continue;
        for(s.view=0;s.view<3;s.view++) {
            if (full) {
                s.time_re_offset=.31;s.time_im_offset=-.23;
                ZetaMap m=zp_map(k,s.depth,0.,1.,1.,s.time_re_offset,s.time_im_offset);draw(&m,s.view);
                if (!render_gpu_live(g,W,W,&s,frame)) return 3;
                for(unsigned y=1;y<W;y+=11) for(unsigned x=0;x<W;x+=11)
                    if(frame[y*W+x]!=cpu(&m,x,y,s.view)) return 6;
            }
            unsigned misses=0,count=full?144:24;
            double sum=0.,max=0.;
            for(unsigned j=0;j<count+6;j++) {
                double phase=j*6.283185307179586/count;
                s.time_re_offset=.5*cos(phase);s.time_im_offset=.5*sin(phase);
                QueryPerformanceCounter(&ta);
                if(!render_gpu_live(g,W,W,&s,frame)) return 5;
                QueryPerformanceCounter(&tb);
                if(j<6) continue;
                double t=(tb.QuadPart-ta.QuadPart)*1.e3/hz.QuadPart;
                sum+=t;if(t>max)max=t;
                if(t>2.50)misses++;
            }
            printf("k=%u view=%u mean=%.4f peak=%.4f misses=%u/%u\n",k,s.view,sum/count,max,misses,count);
            fflush(stdout);
        }
    }
    if(g)render_gpu_close(g);
    write_sheet();
    return 0;
}
