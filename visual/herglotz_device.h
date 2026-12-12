#ifndef QFT_HERGLOTZ_DEVICE_H
#define QFT_HERGLOTZ_DEVICE_H
#include "n_body_device.h"

static __attribute__((device)) inline double herglotz_spacing(void) {
    return 2.*QFT_HERGLOTZ_EXTENT/(QFT_HERGLOTZ_SIDE-1);
}

static __attribute__((device)) inline double herglotz_row_y(unsigned row) {
    return row==QFT_HERGLOTZ_SIDE-1?QFT_HERGLOTZ_EXTENT:row*herglotz_spacing()-QFT_HERGLOTZ_EXTENT;
}

static __attribute__((device)) inline double herglotz_project(double y,double height) {
    return .44+.60*y-.80*height;
}

static __attribute__((device)) inline double herglotz_mix(double a,double b,double t) {
    return a+t*(b-a);
}

static __attribute__((device)) inline QftHerglotzNode herglotz_row(const QftHerglotzNode *nodes,unsigned row,
                                                                    unsigned col,double u) {
    const QftHerglotzNode *a=&nodes[row*QFT_HERGLOTZ_SIDE+col],*b=a+1;
    return (QftHerglotzNode){herglotz_mix(a->height,b->height,u),herglotz_mix(a->depth,b->depth,u)};
}

static __attribute__((device)) inline unsigned herglotz_cell(double x,double *fraction) {
    double index=(x+QFT_HERGLOTZ_EXTENT)/herglotz_spacing();
    index=__builtin_fmax(0.,__builtin_fmin(QFT_HERGLOTZ_SIDE-1.,index));
    unsigned cell=(unsigned)index;
    if (cell==QFT_HERGLOTZ_SIDE-1) --cell;
    *fraction=index-cell;
    return cell;
}

static __attribute__((device)) inline double herglotz_marker_height(const QftHerglotzNode *nodes,double x,double y) {
    double u,v;
    unsigned col=herglotz_cell(x,&u),row=herglotz_cell(y,&v);
    QftHerglotzNode a=herglotz_row(nodes,row,col,u),b=herglotz_row(nodes,row+1,col,u);
    return herglotz_mix(a.height,b.height,v);
}

static __attribute__((device)) inline Ink herglotz_surface_ink(double x,double y,double height,double depth,
                                                                double dx,double dy,float gain) {
    if (height<=0.) {
        Ink floor=n_body_potential_ink(depth,gain);
        float u=(float)(1.48*x+.60*y),v=(float)(-.60*x+1.48*y);
        float a=u-__builtin_floorf(u+.5f),b=v-__builtin_floorf(v+.5f);
        float grid=1.f/(1.f+1700.f*__builtin_fminf(a*a,b*b));
        return mix_ink(mix_ink((Ink){.010f,.023f,.047f},floor,.57f),(Ink){.40f,.63f,.78f},.23f*grid);
    }
    float shade=(float)((.33*dx-.23*dy+.91)/__builtin_sqrt(1.+dx*dx+dy*dy));
    shade=__builtin_fmaxf(0.f,shade);
    float elevation=(float)(height/(.78+height));
    Ink shadow={.025f,.13f,.24f},teal={.12f,.73f,.78f},summit={1.f,.72f,.42f};
    Ink tone=mix_ink(shadow,teal,.24f+.75f*shade);
    tone=mix_ink(tone,summit,.76f*elevation*elevation);
    float level=5.f*(float)height,offset=level-__builtin_floorf(level+.5f);
    float contour=1.f/(1.f+720.f*offset*offset);
    return mix_ink(tone,(Ink){.77f,.95f,.97f},contour*(.12f+.25f*shade));
}

static __attribute__((device)) inline Ink herglotz_scene(const QftHerglotzNode *nodes,const QftHerglotzSpan *spans,
                                                          unsigned width,double x,double screen_y,float gain) {
    Ink background=five_body_background(x,screen_y);
    if (x<-QFT_HERGLOTZ_EXTENT || x>QFT_HERGLOTZ_EXTENT ||
        screen_y>herglotz_project(QFT_HERGLOTZ_EXTENT,0.)) return background;
    double u;
    unsigned col=herglotz_cell(x,&u);
    const double spacing=herglotz_spacing();
    // Traverse near to far, omitting strips whose projected bounds miss the pixel.
    for (unsigned strip=0;strip<QFT_HERGLOTZ_STRIPS;++strip) {
        if (spans) {
            QftHerglotzSpan span=spans[strip*width];
            if (screen_y<span.lo || screen_y>span.hi) continue;
        }
        unsigned row=QFT_HERGLOTZ_SIDE-1-strip*QFT_HERGLOTZ_STRIP,end=row-QFT_HERGLOTZ_STRIP;
        double near_y=herglotz_row_y(row);
        QftHerglotzNode near_node=herglotz_row(nodes,row,col,u);
        double near_projected=herglotz_project(near_y,near_node.height);
        for (;row>end;--row) {
            double far_y=herglotz_row_y(row-1);
            QftHerglotzNode far_node=herglotz_row(nodes,row-1,col,u);
            double far_projected=herglotz_project(far_y,far_node.height);
            if (screen_y>=__builtin_fmin(near_projected,far_projected) &&
                screen_y<=__builtin_fmax(near_projected,far_projected)) {
                double span=near_projected-far_projected;
                double v=span?(screen_y-far_projected)/span:1.;
                double height=herglotz_mix(far_node.height,near_node.height,v);
                double depth=herglotz_mix(far_node.depth,near_node.depth,v);
                const QftHerglotzNode *a=&nodes[(row-1)*QFT_HERGLOTZ_SIDE+col];
                const QftHerglotzNode *b=a+QFT_HERGLOTZ_SIDE;
                double left=herglotz_mix(a->height,b->height,v),right=herglotz_mix(a[1].height,b[1].height,v);
                return herglotz_surface_ink(x,herglotz_mix(far_y,near_y,v),height,depth,
                                           (right-left)/spacing,(near_node.height-far_node.height)/spacing,gain);
            }
            near_node=far_node;
            near_projected=far_projected;
            near_y=far_y;
        }
    }
    return background;
}
#endif
