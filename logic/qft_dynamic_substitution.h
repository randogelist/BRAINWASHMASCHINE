#ifndef QFT_DYNAMIC_SUBSTITUTION_H
#define QFT_DYNAMIC_SUBSTITUTION_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_ECHO_INLINE static __attribute__((device,always_inline)) inline
#define QFT_ECHO_FLOOR(x) __builtin_floor(x)
#else
#include <math.h>
#define QFT_ECHO_INLINE static inline
#define QFT_ECHO_FLOOR(x) floor(x)
#endif

enum { QFT_ECHO_OCCUPATION,QFT_ECHO_COLLISION,QFT_ECHO_MEMORY };
enum { QFT_ECHO_RINGS=3,QFT_ECHO_ROWS=60 };
typedef unsigned long long QftEchoWord;
typedef struct { QftEchoWord joint,defect; } QftEchoRow;
typedef struct {
    QftEchoRow history[QFT_ECHO_RINGS][QFT_ECHO_ROWS];
    double clock[QFT_ECHO_RINGS];
} QftDynamicSubstitutionMap;
typedef struct { QftEchoWord right,left; } QftEchoSeeds;
typedef struct { double a,b,c; } QftEchoSample;

QFT_ECHO_INLINE QftEchoWord qft_echo_left(QftEchoWord x) { return (x<<1)|(x>>63); }
QFT_ECHO_INLINE QftEchoWord qft_echo_right(QftEchoWord x) { return (x>>1)|(x<<63); }

/* Reversible staggered Rule 54. On the active parity only,
   b' = b XOR (a OR c). Both neighbours belong to the inactive parity,
   so each sweep is an involution. Reverse by swapping the sweep order. */
QFT_ECHO_INLINE QftEchoWord qft_echo_sweep(QftEchoWord x,QftEchoWord active) {
    return x^((qft_echo_left(x)|qft_echo_right(x))&active);
}
QFT_ECHO_INLINE QftEchoWord qft_echo_step(QftEchoWord x) {
    const QftEchoWord even=0x5555555555555555ULL;
    return qft_echo_sweep(qft_echo_sweep(x,even),~even);
}
QFT_ECHO_INLINE QftEchoWord qft_echo_reverse(QftEchoWord x) {
    const QftEchoWord even=0x5555555555555555ULL;
    return qft_echo_sweep(qft_echo_sweep(x,~even),even);
}

#ifndef __HIP_DEVICE_COMPILE__
static inline QftEchoWord qft_echo_packet(unsigned origin) {
    QftEchoWord head=1ULL<<(origin&63u);
    return head|qft_echo_left(head);
}

/* Even-odd pairs advance two sites right per full step in isolation;
   odd-even pairs travel left. The three experiments send increasingly
   long and differently spaced trains into one another on the same ring. */
static inline QftEchoSeeds qft_echo_seeds(double linear,double quadratic,unsigned ring) {
    unsigned right_origin=4u+2u*(unsigned)(4.*linear);
    unsigned left_origin=39u+2u*(unsigned)(4.*quadratic);
    unsigned right_gap=8u+2u*ring,left_gap=6u+2u*ring;
    QftEchoSeeds seeds={0,0};
    for(unsigned i=0;i<=ring;++i)
        seeds.right|=qft_echo_packet(right_origin+i*right_gap);
    for(unsigned i=0;i<=ring;++i)
        seeds.left|=qft_echo_packet(left_origin-i*left_gap);
    return seeds;
}

static inline QftDynamicSubstitutionMap qft_dynamic_substitution_map(double linear,double quadratic,
                                         double c,double s,double tr,double ti) {
    QftDynamicSubstitutionMap m;
    double u=c*tr-s*ti,v=s*tr+c*ti;
    const double root_three_over_two=0x1.bb67ae8584caap-1;
    double projections[3]={u,-.5*u+root_three_over_two*v,-.5*u-root_three_over_two*v};
    for(unsigned k=0;k<QFT_ECHO_RINGS;++k) {
        QftEchoSeeds seeds=qft_echo_seeds(linear,quadratic,k);
        QftEchoWord right=seeds.right,left=seeds.left,joint=right^left;
        /* Different projections of the complex clock change the relative
           collision stages; a single translation cannot carry this diagram. */
        m.clock[k]=16.+1.5*s+1.125*(linear-1.)+.625*(quadratic-1.)+5.*projections[k];
        for(unsigned n=0;n<QFT_ECHO_ROWS;++n) {
            m.history[k][n]=(QftEchoRow){joint,joint^right^left};
            joint=qft_echo_step(joint);
            right=qft_echo_step(right);
            left=qft_echo_step(left);
        }
    }
    return m;
}
#endif

/* Colour interpolates site indicators on adjacent cells and generations.
   The 64-bit history and its independently evolved controls remain exact. */
QFT_ECHO_INLINE double qft_echo_edge(QftEchoWord word,unsigned cell,double fraction) {
    double a=(double)((word>>cell)&1u);
    double b=(double)((word>>((cell+1u)&63u))&1u);
    return a+(b-a)*fraction;
}

QFT_ECHO_INLINE QftEchoSample qft_echo_line(const QftEchoRow *row,unsigned lag,unsigned cell,
                                             double fraction,unsigned view) {
    QftEchoWord joint=row->joint,a,b,c;
    if(view==QFT_ECHO_OCCUPATION) {
        QftEchoWord heads=joint&qft_echo_right(joint);
        QftEchoWord right=heads&0x5555555555555555ULL;
        QftEchoWord left=heads&0xaaaaaaaaaaaaaaaaULL;
        right|=qft_echo_left(right); left|=qft_echo_left(left);
        a=right&~left; b=left&~right; c=joint&~(a|b);
    } else if(view==QFT_ECHO_COLLISION) {
        a=row->defect&joint;
        b=row->defect&~joint;
        c=joint&~row->defect;
    } else {
        QftEchoWord past=(row-lag)->joint;
        a=joint&~past; b=past&~joint; c=past&joint;
    }
    return (QftEchoSample){qft_echo_edge(a,cell,fraction),qft_echo_edge(b,cell,fraction),
                           qft_echo_edge(c,cell,fraction)};
}

QFT_ECHO_INLINE QftEchoSample qft_dynamic_substitution_sample(const QftDynamicSubstitutionMap *m,
                                        double x,double y,unsigned depth,unsigned view) {
    if(!depth) return (QftEchoSample){0.,0.,0.};
    if(depth>16) depth=16;
    double col=(x+3.)*(64./6.),base_col=QFT_ECHO_FLOOR(col);
    unsigned cell=(unsigned)(int)base_col&63u;
    double fx=col-base_col;
    fx=fx*fx*(3.-2.*fx);
    double strips=(y+3.)*.5;
    strips-=3.*QFT_ECHO_FLOOR(strips/3.);
    unsigned k=(unsigned)strips;
    if(k>=QFT_ECHO_RINGS) k=0;
    double time=m->clock[k]+2.*depth*(strips-QFT_ECHO_FLOOR(strips));
    unsigned lag=2u+depth/4u;
    if(time<(double)lag) time=(double)lag;
    if(time>QFT_ECHO_ROWS-2.) time=QFT_ECHO_ROWS-2.;
    unsigned n=(unsigned)time;
    double ft=time-(double)n;
    QftEchoSample low=qft_echo_line(&m->history[k][n],lag,cell,fx,view);
    QftEchoSample high=qft_echo_line(&m->history[k][n+1],lag,cell,fx,view);
    return (QftEchoSample){low.a+ft*(high.a-low.a),low.b+ft*(high.b-low.b),
                           low.c+ft*(high.c-low.c)};
}

#undef QFT_ECHO_INLINE
#undef QFT_ECHO_FLOOR
#endif
