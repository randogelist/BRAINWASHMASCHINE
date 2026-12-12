#ifndef QFT_FIVE_BODY_DEVICE_H
#define QFT_FIVE_BODY_DEVICE_H

#include "five_body_frame.h"

static __attribute__((device)) inline float five_body_alpha(double distance2,double radius2) {
    double edge=distance2/radius2;
    return (float)(edge<1. ? (1.-edge)*(1.-edge) : 0.);
}

static __attribute__((device)) inline float five_body_trail_segment(QftFiveBodyPoint a,QftFiveBodyPoint b,
                                                                    double x,double y,double radius2,unsigned i) {
    double ux=b.x-a.x,uy=b.y-a.y,dx=x-a.x,dy=y-a.y;
    double length2=ux*ux+uy*uy;
    if (!(length2>0.)) return 0.f;
    double t=(dx*ux+dy*uy)/length2;
    t=t<0.?0.:t>1.?1.:t;
    dx-=t*ux;
    dy-=t*uy;
    float alpha=five_body_alpha(dx*dx+dy*dy,radius2);
    float fade=(float)((i+t)/QFT_FIVE_BODY_TRAIL_SEGMENTS);
    return alpha*fade*fade;
}

static __attribute__((device)) inline float five_body_trail(const QftFiveBodyMarker *marker,double x,double y,double pitch) {
    double radius=1.6*pitch;
    if (x<marker->lo.x-radius || x>marker->hi.x+radius ||
        y<marker->lo.y-radius || y>marker->hi.y+radius) return 0.f;
    float coverage=0.f;
    for (unsigned i=0;i<QFT_FIVE_BODY_TRAIL_SEGMENTS;++i) {
        float weight=five_body_trail_segment(marker->position[i],marker->position[i+1],x,y,radius*radius,i);
        if (weight>coverage) coverage=weight;
    }
    return coverage;
}

static __attribute__((device)) inline Ink five_body_background(double x,double y) {
    Ink ground={.015f,.024f,.044f};
    return mix_ink(ground,(Ink){.060f,.094f,.15f},1.f/(1.f+(float)(x*x+y*y)));
}

static __attribute__((device)) inline Ink five_body_field(const QftFiveBodyFrame *frame,double x,double y,
                                                           unsigned view,float gain) {
    if (!view) return five_body_background(x,y);
    Ink ground={.015f,.024f,.044f};
    double potential=0.,ax=0.,ay=0.;
    const double eps2=QFT_FIVE_BODY_SOFTENING*QFT_FIVE_BODY_SOFTENING;
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        const QftFiveBodyMarker *marker=&frame->marker[i];
        QftFiveBodyPoint p=marker->position[QFT_FIVE_BODY_TRAIL_SEGMENTS];
        double dx=(p.x-x)*frame->world_scale,dy=(p.y-y)*frame->world_scale;
        double r2=dx*dx+dy*dy+eps2;
        double term=marker->mass/__builtin_sqrt(r2);
        if (view==1) potential+=term;
        else {
            ax+=term*dx/r2;
            ay+=term*dy/r2;
        }
    }
    float strength=view==1?(float)potential:(float)__builtin_sqrt(ax*ax+ay*ay);
    float k=view==1 ? .17f : .28f;
    float relief=k*strength/(1.f+k*strength);
    Ink color=view==1?(Ink){.075f,.57f,.62f}:(Ink){.68f,.29f,.22f};
    Ink light=view==1?(Ink){.49f,.95f,.89f}:(Ink){1.f,.84f,.47f};
    float level=12.f*relief;
    float d=level-(float)(int)(level+.5f);
    float line=1.f/(1.f+330.f*d*d);
    ground=mix_ink(ground,color,relief*(.75f+.25f*gain));
    return mix_ink(ground,light,frame->contour_mix*line*(.25f+.57f*relief));
}

static __attribute__((device)) inline Ink five_body_color(unsigned index) {
    const Ink palette[QFT_FIVE_BODY_COUNT]={
        {.44f,.98f,1.f},{1.f,.56f,.29f},{.77f,.64f,1.f},{.64f,1.f,.52f},{1.f,.48f,.65f}
    };
    return palette[index%QFT_FIVE_BODY_COUNT];
}

static __attribute__((device)) inline Ink five_body_pixel(const QftFiveBodyFrame *frame,double x,double y,
                                                           unsigned depth,unsigned view,float gain) {
    (void)depth;
    float light=gain/(1.f+gain);
    Ink color=five_body_field(frame,x,y,view,light);
    double pitch=frame->pixel_pitch;
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        const QftFiveBodyMarker *marker=&frame->marker[i];
        float trail=five_body_trail(marker,x,y,pitch);
        color=mix_ink(color,five_body_color(i),trail*(.48f+.46f*light));
    }
    // Draw the bodies over every trail, including during close encounters.
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        const QftFiveBodyMarker *marker=&frame->marker[i];
        QftFiveBodyPoint p=marker->position[QFT_FIVE_BODY_TRAIL_SEGMENTS];
        double dx=x-p.x,dy=y-p.y,r2=dx*dx+dy*dy;
        double radius=marker->radius_pixels*pitch;
        double outer=2.75*radius;
        if (r2<outer*outer) {
            color=mix_ink(color,five_body_color(i),.44f*five_body_alpha(r2,outer*outer));
            color=mix_ink(color,five_body_color(i),five_body_alpha(r2,radius*radius));
            color=mix_ink(color,(Ink){1.f,1.f,.97f},.84f*five_body_alpha(r2,.23*radius*radius));
        }
    }
    return color;
}

static __attribute__((device)) inline Ink density_cloud_pixel(const QftFiveBodyFrame *frame,double x,double y,
                                                               unsigned depth,unsigned view,float gain) {
    const Ink colors[QFT_FIVE_BODY_COUNT]={
        {.22f,.77f,1.f},{1.f,.43f,.28f},{.70f,.45f,1.f},{.40f,1.f,.67f},{1.f,.48f,.72f}
    };
    double density=0.,red=0.,green=0.,blue=0.;
    for (unsigned i=0;i<QFT_FIVE_BODY_COUNT;++i) {
        const QftFiveBodyMarker *marker=&frame->marker[i];
        QftFiveBodyPoint p=marker->position[QFT_FIVE_BODY_TRAIL_SEGMENTS];
        double dx=(x-p.x)*frame->world_scale,dy=(y-p.y)*frame->world_scale;
        double contribution=qft_five_body_surface_density(marker->mass,dx*dx+dy*dy);
        density+=contribution;
        if (view==1) {
            red+=contribution*colors[i].r;
            green+=contribution*colors[i].g;
            blue+=contribution*colors[i].b;
        }
    }

    // Tone-map the summed column density so that both the halos and cores are visible.
    float sigma=(float)density;
    float stretched=sigma*(.6f+.13f*depth)*(.8f+.4f*gain/(1.f+gain));
    float brightness=__builtin_sqrtf(stretched/(1.f+stretched));
    Ink dark={.016f,.020f,.043f},mist={.20f,.43f,.75f},core={1.f,.82f,.62f};
    float center=brightness*brightness;
    if (view==1) {
        double inv=1./density;
        Ink color={(float)(red*inv),(float)(green*inv),(float)(blue*inv)};
        mist=mix_ink((Ink){.17f,.26f,.49f},color,.80f);
        core=mix_ink(color,(Ink){1.f,.97f,.92f},.84f);
    } else if (view==2) {
        mist=(Ink){.14f,.46f,.56f};
        core=(Ink){.80f,1.f,.86f};
    }
    Ink result=mix_ink(dark,mist,brightness);
    result=mix_ink(result,core,center*center);
    if (view==2) {
        float level=14.f*brightness;
        float offset=level-(float)(int)(level+.5f);
        float line=frame->contour_mix*brightness/(1.f+310.f*offset*offset);
        result=mix_ink(result,(Ink){.63f,.99f,.89f},line);
    }
    return result;
}

#endif
