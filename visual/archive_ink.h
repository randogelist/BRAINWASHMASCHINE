#ifndef QFT_ARCHIVE_INK_H
#define QFT_ARCHIVE_INK_H
#ifdef __HIP_DEVICE_COMPILE__
#define AI static __attribute__((device)) inline
#else
#define AI static inline
#endif
typedef struct { float r,g,b; } ArchiveInk;
AI ArchiveInk ai_mix(ArchiveInk a,ArchiveInk b,float t) {
    return (ArchiveInk){a.r+t*(b.r-a.r),a.g+t*(b.g-a.g),a.b+t*(b.b-a.b)};
}
AI ArchiveInk ai_color(ArchiveReading r,unsigned kind,unsigned view,float gain) {
    const ArchiveInk night={.013f,.021f,.064f},ice={.99f,.965f,.83f};
    const ArchiveInk deep[5]={{.15f,.13f,.54f},{.025f,.24f,.32f},{.33f,.065f,.30f},{.15f,.072f,.37f},{.02f,.16f,.43f}};
    const ArchiveInk warm[5]={{1.f,.26f,.13f},{.99f,.58f,.19f},{.99f,.39f,.17f},{.93f,.17f,.52f},{.99f,.47f,.25f}};
    const ArchiveInk cold[5]={{.04f,.84f,.97f},{.15f,.94f,.71f},{.20f,.74f,.79f},{.49f,.95f,.38f},{.41f,.84f,1.f}};
    float x=(float)r.end.x,y=(float)r.end.y;
    float inv=1.f/__builtin_sqrtf(.000001f+x*x+y*y);
    float phase=.5f+(.43f*x+.25f*y)*inv;
    float spin=.5f+(.43f*y-.25f*x)*inv;
    float n=(float)r.n,rate=n/(n+5.f);
    float g=.48f+.52f*gain;
    float s=24.f*(float)r.line/g,t=14.f*(float)r.ring/g;
    float line=1.f/(1.f+s*s),ring=1.f/(1.f+t*t);
    float delay=(float)(r.hit%4u)/3.f;
    float flip=(float)(r.band%3u)*.5f;
    ArchiveInk a=deep[kind],b=warm[kind],c=cold[kind];
    ArchiveInk col;
    if (view==1) {
        float value=(.18f+.82f*rate)*g;
        col=ai_mix(a,ai_mix(c,b,phase),spin);
        col=ai_mix(night,col,1.f-1.f/(1.f+value*value*3.f));
        col=ai_mix(col,ice,.60f*phase*phase*spin);
    } else if (view==2) {
        float shadow=1.f/(1.f+.18f*s*s);
        col=ai_mix(night,ai_mix(a,c,delay),shadow);
        col=ai_mix(col,b,.84f*ring);
        col=ai_mix(col,ice,.95f*line*(.55f+.45f*flip));
    } else if (kind==ARCH_GP) {
        float f=(float)(r.n&3u)*.33333333f;
        col=ai_mix(a,ai_mix(c,b,phase),.3f+.7f*spin);
        col=ai_mix(col,ice,.72f*f*f*f);
        col=ai_mix(night,col,g/(g+.032f*(n-4.f)*(n-4.f)));
        col=ai_mix(col,ice,.68f*line*line);
    } else if (kind==ARCH_GOLPHI) {
        s*=2.6f+.72f*r.hit;
        t*=2.8f+.64f*r.band;
        col=ai_mix(night,a,.68f/(1.f+.02f*s));
        col=ai_mix(col,ai_mix(c,b,delay),.98f/(1.f+.23f*s*s));
        col=ai_mix(col,ai_mix(b,c,flip),.91f/(1.f+t*t));
        col=ai_mix(col,ice,.9f/(1.f+9.f*s*s));
    } else {
        float d=n-1.f;
        float glow=1.f-1.f/(1.f+.031f*g*d*d);
        float axis=.5f+.5f*(float)r.near_z.x/__builtin_sqrtf(.012f+(float)aq_norm(r.near_z));
        float w=kind==ARCH_POTTS?phase:axis;
        col=ai_mix(night,a,.16f+.84f*glow);
        col=ai_mix(col,ai_mix(c,b,w),glow*(.23f+.62f*spin));
        col=ai_mix(col,ai_mix(b,c,flip),ring*(.74f-.31f*glow));
        col=ai_mix(col,ice,.85f*line*(.38f+.62f*glow));
    }
    return col;
}
#undef AI
#endif
