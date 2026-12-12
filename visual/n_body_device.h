#ifndef QFT_N_BODY_DEVICE_H
#define QFT_N_BODY_DEVICE_H
#include "n_body_frame.h"

static __attribute__((device)) inline int n_body_overlaps(QftFiveBodyPoint a,QftFiveBodyPoint b,
                                                            QftFiveBodyPoint lo,QftFiveBodyPoint hi,double radius) {
    return __builtin_fmin(a.x,b.x)-radius<=hi.x && __builtin_fmax(a.x,b.x)+radius>=lo.x &&
           __builtin_fmin(a.y,b.y)-radius<=hi.y && __builtin_fmax(a.y,b.y)+radius>=lo.y;
}

static __attribute__((device)) inline unsigned long long n_body_all_bits(unsigned count,unsigned word) {
    unsigned remaining=count-64*word;
    return remaining>=64?~0ull:~0ull>>(64-remaining);
}

static __attribute__((device)) inline float n_body_local_trail(const QftFiveBodyMarker *marker,const double *inverse,
                                                               double x,double y,double radius,unsigned segments) {
    float coverage=0.f;
    QftFiveBodyPoint pixel={x,y};
    for (;segments;segments&=segments-1) {
        unsigned i=__builtin_ctz(segments);
        QftFiveBodyPoint a=marker->position[i],b=marker->position[i+1];
        if (!n_body_overlaps(a,b,pixel,pixel,radius)) continue;
        float weight;
        if (inverse) {
            double ux=b.x-a.x,uy=b.y-a.y,dx=x-a.x,dy=y-a.y;
            double t=(dx*ux+dy*uy)*inverse[i];
            t=t<0.?0.:t>1.?1.:t;
            dx-=t*ux;
            dy-=t*uy;
            float alpha=five_body_alpha(dx*dx+dy*dy,radius*radius);
            float fade=(float)((i+t)/QFT_FIVE_BODY_TRAIL_SEGMENTS);
            weight=alpha*fade*fade;
        } else weight=five_body_trail_segment(a,b,x,y,radius*radius,i);
        if (weight>coverage) coverage=weight;
    }
    return coverage;
}

static __attribute__((device)) inline double n_body_inverse_radius(double radius2) {
    double inverse=__builtin_amdgcn_rsq(radius2);
    // Refine the hardware estimate in binary64 before accumulating gravity.
    double residual=__builtin_fma(-radius2,inverse*inverse,1.);
    return __builtin_fma(.5*inverse,residual,inverse);
}

static __attribute__((device)) inline double n_body_potential_depth(const QftNBodyFrame *frame,double x,double y,double softening2) {
    double depth=0.;
    const QftNBodySource *sources=frame->potential_sources;
    #pragma clang loop unroll_count(4)
    for (unsigned i=0;i<frame->count;++i) {
        double dx=x-sources[i].position.x,dy=y-sources[i].position.y;
        depth+=sources[i].mass*n_body_inverse_radius(dx*dx+dy*dy+softening2);
    }
    return depth*frame->potential_scale;
}

static __attribute__((device)) inline Ink n_body_potential_ink(double depth,float gain) {
    float magnitude=(float)depth;
    float relief=magnitude/(2.f+magnitude);
    Ink deep={.015f,.024f,.057f},blue={.115f,.52f,.78f},bright={1.f,.72f,.43f};
    Ink field=mix_ink(deep,blue,relief*(.65f+.35f*gain));
    field=mix_ink(field,bright,relief*relief*relief);
    float level=5.f*magnitude,offset=level-__builtin_floorf(level+.5f);
    float contour=1.f/(1.f+680.f*offset*offset);
    return mix_ink(field,(Ink){.66f,.88f,.98f},contour*(.12f+.25f*relief));
}

static __attribute__((device)) inline Ink n_body_pixel(const QftNBodyFrame *frame,double x,double y,
                                                        unsigned view,float gain,const QftNBodyTile *tile,Ink color) {
    float light=gain/(1.f+gain);
    if (view==QFT_N_BODY_POTENTIAL) {
        double depth=tile?n_body_potential_depth(frame,x,y,frame->potential_softening2):
            -frame->potential_scale*qft_n_body_field_potential(frame->potential_sources,frame->count,x,y,frame->potential_softening2);
        color=n_body_potential_ink(depth,light);
    }
    double pitch=frame->pixel_pitch;
    unsigned words=(frame->count+63)/64;
    if (frame->draw_trails) for (unsigned word=0;word<words;++word) {
        unsigned long long trails=tile?tile->trails[word]:n_body_all_bits(frame->count,word);
        for (;trails;trails&=trails-1) {
            unsigned i=64*word+__builtin_ctzll(trails);
            const QftFiveBodyMarker *marker=&frame->marker[i];
            const double *inverse=frame->count>64?frame->trail_inverse_length2[i]:0;
            float coverage=tile?n_body_local_trail(marker,inverse,x,y,1.6*pitch,tile->segments[i]):
                                five_body_trail(marker,x,y,pitch);
            color=mix_ink(color,five_body_color(i),coverage*frame->trail_gain*(.48f+.46f*light));
        }
    }

    // Draw the dots over all trails, including during close encounters.
    for (unsigned word=0;word<words;++word) {
        unsigned long long mask=tile?tile->dots[word]:n_body_all_bits(frame->count,word);
        for (;mask;mask&=mask-1) {
            unsigned i=64*word+__builtin_ctzll(mask);
            const QftFiveBodyMarker *marker=&frame->marker[i];
            QftFiveBodyPoint p=marker->position[QFT_FIVE_BODY_TRAIL_SEGMENTS];
            double dx=x-p.x,dy=y-p.y,r2=dx*dx+dy*dy;
            double radius=marker->radius_pixels*pitch,outer=2.75*radius;
            if (r2>=outer*outer) continue;
            Ink tint=five_body_color(i);
            if (view==QFT_N_BODY_SPEED) {
                float speed=frame->speed[i];
                tint=mix_ink((Ink){.27f,.64f,1.f},(Ink){1.f,.49f,.23f},speed/(.6f+speed));
            }
            color=mix_ink(color,tint,(.28f+.24f*light)*five_body_alpha(r2,outer*outer));
            color=mix_ink(color,tint,five_body_alpha(r2,radius*radius));
            color=mix_ink(color,(Ink){1.f,1.f,.97f},.84f*five_body_alpha(r2,.23*radius*radius));
        }
    }
    return color;
}
#endif
