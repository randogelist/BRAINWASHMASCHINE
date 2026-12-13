/* Optional native RGB565 baseline raster and discrete transport reference.
 * Included by reference_renderer.c after its geometry declarations.
 * The initial raster is deliberately a one-pixel, last-write-wins preview.
 * It is NOT a pixel-exact rasterization of the SVG artwork.
 */
#ifndef ZETA_RGB565_REFERENCE_H
#define ZETA_RGB565_REFERENCE_H
#include "pixel_transport.h"

static uint16_t zpt_baseline[ZPT_COUNT], zpt_frame[ZPT_COUNT];

static int zpt_reference_regress(void) {
    static const struct { int x,y; unsigned tick; int bend, X,Y; } v[]={
        {-540,-540,128,256,30,-494},
        {539,539,1023,-256,-540,538},
        {123,-321,257,192,281,212},
        {-17,513,769,-255,-457,316},
        {312,-440,256,256,124,530},
        {539,-540,1024,-256,539,-540}
    };
    ZptMap m;
    for(size_t j=0;j<sizeof(v)/sizeof(v[0]);++j) {
        if(!zpt_prepare(&m,v[j].tick,v[j].bend)) return 0;
        ZptPoint p={v[j].x,v[j].y}, q={v[j].X,v[j].Y};
        if(!zpt_equal(zpt_forward(&m,p),q) || !zpt_equal(zpt_inverse(&m,q),p)) {
            fprintf(stderr,"Integer transport fixture failed at %zu\n",j);return 0;
        }
    }
    const unsigned ticks[]={0,128,255,256,511,769,1023,1024};
    const int bends[]={256,256,-256,0,193,-255,-256,-256};
    for(size_t j=0;j<sizeof(ticks)/sizeof(ticks[0]);++j) {
        if(!zpt_prepare(&m,ticks[j],bends[j])) return 0;
        for(size_t i=0;i<ZPT_COUNT;++i) {
            ZptPoint p=zpt_point(i), q=zpt_forward(&m,p), r=zpt_inverse(&m,p);
            if(zpt_index(p)!=i || !zpt_equal(zpt_inverse(&m,q),p) ||
                !zpt_equal(zpt_forward(&m,r),p) ||
                ((ticks[j]==0 || ticks[j]==1024) && !zpt_equal(p,q))) {
                fprintf(stderr,"Exhaustive lattice check failed tick=%u index=%zu\n",ticks[j],i);
                return 0;
            }
        }
    }
    for(size_t i=0;i<ZPT_COUNT;++i)
        zpt_baseline[i]=(uint16_t)((i*40503u+(i/ZPT_SIDE)*17u)&65535u);
    if(!zpt_prepare(&m,128,256)) return 0;
    zpt_gather(&m,zpt_baseline,zpt_frame);
    for(size_t i=0;i<ZPT_COUNT;++i)
        if(zpt_frame[zpt_index(zpt_forward(&m,zpt_point(i)))]!=zpt_baseline[i]) return 0;
    /* Inverse gather with no interpolation. */
    for(size_t i=0;i<ZPT_COUNT;++i)
        zpt_baseline[i]=zpt_frame[zpt_index(zpt_forward(&m,zpt_point(i)))];
    for(size_t i=0;i<ZPT_COUNT;++i)
        if(zpt_baseline[i]!=(uint16_t)((i*40503u+(i/ZPT_SIDE)*17u)&65535u)) return 0;
    puts("RGB565_LATTICE_REGRESSIONS_PASS (selected ticks exhaustive)");
    return 1;
}
static uint16_t zpt_color(unsigned rgb) {
    unsigned r=(rgb>>16)&255u,g=(rgb>>8)&255u,b=rgb&255u;
    return (uint16_t)((((r*31u+127u)/255u)<<11)|
        (((g*63u+127u)/255u)<<5)|((b*31u+127u)/255u));
}
static void zpt_draw_line(ZptPoint a,ZptPoint b,uint16_t color) {
    int dx=abs(b.x-a.x),dy=-abs(b.y-a.y);
    int sx=a.x<b.x?1:-1,sy=a.y<b.y?1:-1,err=dx+dy;
    for(;;) {
        zpt_baseline[zpt_index(a)]=color;
        if(a.x==b.x && a.y==b.y) break;
        int e=2*err;
        if(e>=dy) {err+=dy;a.x+=sx;}
        if(e<=dx) {err+=dx;a.y+=sy;}
    }
}
static void zpt_put16(unsigned char *p,uint16_t v) {
    p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);
}
static void zpt_put32(unsigned char *p,uint32_t v) {
    for(unsigned i=0;i<4;++i) p[i]=(unsigned char)(v>>(8*i));
}
/* Top-down BI_BITFIELDS BMP, three explicit RGB565 channel masks.
 * Each row is 2160 bytes, already a multiple of four.
 */
static int zpt_write_bmp(const char *path,const uint16_t *pixels) {
    unsigned char head[66]={0},row[2*ZPT_SIDE];
    const uint32_t bytes=2u*ZPT_COUNT;
    head[0]='B';head[1]='M';
    zpt_put32(head+2,66u+bytes);
    zpt_put32(head+10,66);
    zpt_put32(head+14,40);
    zpt_put32(head+18,ZPT_SIDE);
    zpt_put32(head+22,(uint32_t)(-ZPT_SIDE));
    zpt_put16(head+26,1);zpt_put16(head+28,16);
    zpt_put32(head+30,3);zpt_put32(head+34,bytes);
    zpt_put32(head+54,0xf800);zpt_put32(head+58,0x07e0);zpt_put32(head+62,0x001f);
    FILE *f=fopen(path,"wbx");
    if(!f) { fprintf(stderr,"Cannot create %s: %s\n",path,strerror(errno));return 0; }
    int ok=fwrite(head,1,sizeof(head),f)==sizeof(head);
    for(unsigned y=0;y<ZPT_SIDE && ok;++y) {
        for(unsigned x=0;x<ZPT_SIDE;++x)
            zpt_put16(row+2*x,pixels[(size_t)y*ZPT_SIDE+x]);
        ok=fwrite(row,1,sizeof(row),f)==sizeof(row);
    }
    if(fclose(f)!=0) ok=0;
    if(!ok) fprintf(stderr,"Incomplete BMP: %s\n",path);
    return ok;
}
static int zpt_raster_reference(unsigned id,unsigned tick,int bend,const ZptMap *m) {
    static const unsigned palette[]={0xffd166,0xff946a,0xf565a0,0xc782ff,
        0x878aff,0x59b9ff,0x33d4de,0x83f3db,0xd5fff3};
    double rad=0;
    for(size_t i=0;i<used;++i) {
        Z a=segments[i].a,b=segments[i].b;
        rad=fmax(rad,fmax(fmax(fabs(a.x),fabs(a.y)),fmax(fabs(b.x),fabs(b.y))));
    }
    if(!(rad>0) || !isfinite(rad)) return 0;
    uint16_t bg=zpt_color(0x070b19);
    for(size_t i=0;i<ZPT_COUNT;++i) zpt_baseline[i]=bg;
    for(size_t i=0;i<used;++i) {
        Segment s=segments[i];
        double zoom=2000.0/9;
        ZptPoint a={(int)lround((s.a.x/rad)*zoom),(int)lround((s.a.y/rad)*zoom)};
        ZptPoint b={(int)lround((s.b.x/rad)*zoom),(int)lround((s.b.y/rad)*zoom)};
        if(a.x<-223 || a.x>223 || a.y<-223 || a.y>223 ||
           b.x<-223 || b.x>223 || b.y<-223 || b.y>223 ||
           s.level==0) return 0;
        zpt_draw_line(a,b,zpt_color(palette[(s.level-1)%9]));
    }
    zpt_gather(m,zpt_baseline,zpt_frame);
    for(size_t i=0;i<ZPT_COUNT;++i) {
        size_t j=zpt_index(zpt_forward(m,zpt_point(i)));
        if(zpt_frame[j]!=zpt_baseline[i]) {
            fprintf(stderr,"Pixel-word recovery failed: candidate %u index %zu\n",id,i);
            return 0;
        }
    }
    char p[64],q[64];
    int a=snprintf(p,sizeof(p),"zeta-%02u-base.bmp",id);
    int b=snprintf(q,sizeof(q),"zeta-%02u-t%04u-b%+04d.bmp",id,tick,bend);
    if(a<0 || (size_t)a>=sizeof(p) || b<0 || (size_t)b>=sizeof(q)) return 0;
    if(!zpt_write_bmp(p,zpt_baseline) || !zpt_write_bmp(q,zpt_frame)) return 0;
    printf("RGB565 candidate=%02u pixels=%u payload_bytes=%u exact_recovery=PASS\n",
        id,ZPT_COUNT,2u*ZPT_COUNT);
    return 1;
}
#endif
