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
static unsigned cpu(const ArchiveMap *m,unsigned x,unsigned y,unsigned view,unsigned depth) {
    double u=m->scale*((2.*x+1.-W)/W),v=m->scale*((W-1.-2.*y)/W);
    ArchiveZ p=aq_z(m->ox+u,m->oy+v);
    ArchiveReading r=aq_orbit(m,p,depth);
    assert(isfinite(r.r2) && isfinite(r.end.x) && isfinite(r.end.y));
    ArchiveInk c=ai_color(r,m->kind,view,1.f);
    float mean=(c.r+c.g+c.b)/3.f;
    return (channel(mean+(c.r-mean))<<16)|(channel(mean+(c.g-mean))<<8)|channel(mean+(c.b-mean));
}
static void check_math(void) {
    ArchiveZ mem=aq_z(0,0),one=aq_z(1,0),zero=aq_z(0,0);
    ArchiveMap m=aq_map(0,1,1,0,0);
    ArchiveZ a=aq_step(&m,one,zero,&mem);
    assert(mem.x==.5 && mem.y==0. && a.x==1.+m.a.x);
    assert(fabs(aq_phi(zero).x-16./3.)<1.e-12);
    for (int i=0;i<21;i++) {
        ArchiveZ z=aq_z(i*.12-1.2,.31),f=aq_z(0,0);
        for (int j=0;j<4;j++) f=aq_add(f,aq_div(aq_z(j%2?-4:4,0),aq_add(aq_scale(z,3.),aq_z(2*j-3,0))));
        assert(aq_norm(aq_sub(f,aq_phi(z)))<1.e-24);
    }
    m=aq_map(2,1,1,0,0);
    assert(aq_step(&m,one,zero,&mem).x==1.);
    for (int j=0;j<21;j++) {
        ArchiveZ z=aq_z(.12*j-1.2,.35),q=aq_sub(one,z),A=aq_z(.58,-.08),B=aq_z(-.95,.37);
        ArchiveZ z3=aq_mul(aq_sq(z),z);
        ArchiveZ p=aq_add(one,aq_add(aq_mul(A,z),aq_mul(B,aq_sq(aq_sq(z)))));
        ArchiveZ dp=aq_add(A,aq_scale(aq_mul(B,z3),4.));
        ArchiveZ ref=aq_sub(z,aq_mul(m.c,aq_div(aq_mul(q,p),aq_sub(aq_mul(q,dp),p))));
        assert(aq_norm(aq_sub(ref,aq_step(&m,z,zero,&mem)))<1.e-23);
    }
    m=aq_map(3,1,1,0,0);
    assert(fabs(aq_step(&m,one,zero,&mem).x-.44)<1.e-14);
    m=aq_map(4,1,1,0,0);
    assert(aq_norm(aq_sub(aq_step(&m,m.a,zero,&mem),aq_add(aq_sq(m.a),aq_add(m.b,m.c))))<1.e-25);
    for(unsigned k=0;k<K;k++) for(unsigned j=0;j<4;j++){
        m=aq_map(k,2.,(j&1)?2.:0.,j>=2?1.:-1.,0.);
        for(unsigned x=0;x<W;x+=17) for(unsigned y=0;y<W;y+=23)
            (void)cpu(&m,x,y,j%3,16);
        assert(isfinite(aq_orbit(&m,zero,16).r2));
        assert(isfinite(aq_orbit(&m,one,16).r2));
        assert(isfinite(aq_orbit(&m,aq_scale(m.a,-1.),16).r2));
    }
}
static void write_sheet(void) {
    BITMAPFILEHEADER f={0};
    BITMAPINFOHEADER b={0};
    f.bfType=0x4d42;f.bfOffBits=sizeof f+sizeof b;f.bfSize=f.bfOffBits+sizeof sheet;
    b.biSize=sizeof b;b.biWidth=S*K;b.biHeight=-S*T;b.biPlanes=1;b.biBitCount=32;
    FILE *p=fopen("build/archive.bmp","wb");assert(p);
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
        QftVisualSettings s={.base_fractal=QFT_BASE_ARCH_ECHO+k,.depth=16,.linear_gain=1.,.quadratic_gain=1.,.dual_gain=1.,.exposure=1.};
        unsigned mismatch=0,checked=0;
        for(unsigned j=0;j<T;j++) {
            double phase=j*1.5707963267948966;
            s.time_re_offset=.5*cos(phase);s.time_im_offset=.5*sin(phase);
            ArchiveMap m=aq_map(k,1,1,s.time_re_offset,s.time_im_offset);
            if(g && !render_gpu_live(g,W,W,&s,frame)) return 3;
            unsigned stride=cpu_only?3:full && !j?1:29;
            for(unsigned y=cpu_only;y<W;y+=stride) for(unsigned x=cpu_only;x<W;x+=stride) {
                unsigned expected=cpu(&m,x,y,s.view,s.depth);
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
                ArchiveMap m=aq_map(k,1,1,s.time_re_offset,s.time_im_offset);
                if (!render_gpu_live(g,W,W,&s,frame)) return 3;
                for(unsigned y=1;y<W;y+=11) for(unsigned x=0;x<W;x+=11)
                    if(frame[y*W+x]!=cpu(&m,x,y,s.view,16)) return 6;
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
