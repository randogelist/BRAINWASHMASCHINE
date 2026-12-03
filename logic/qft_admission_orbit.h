#ifndef QFT_ADMISSION_ORBIT_H
#define QFT_ADMISSION_ORBIT_H

#if defined(__HIP_DEVICE_COMPILE__)
#define QFT_AO_INLINE static __attribute__((device,always_inline)) inline
#else
#define QFT_AO_INLINE static inline
#endif

enum { QFT_ADMISSION_FIRST_EXIT, QFT_ADMISSION_MARGIN, QFT_ADMISSION_DIRECTION };
typedef struct {
    double half_linear,half_quadratic,cosine,sine,time_re,time_im;
} QftAdmissionOrbitMap;
typedef struct {
    unsigned admitted,valid;
    double margin,x,y,z;
} QftAdmissionOrbit;

#ifndef __HIP_DEVICE_COMPILE__
static inline QftAdmissionOrbitMap qft_admission_orbit_map(double linear,double quadratic,double c,
                                                         double s,double tr,double ti) {
    return (QftAdmissionOrbitMap){.5*linear,.5*quadratic,c,s,tr,ti};
}
#endif

/* Scale a pair by an exact power of two using its binary64 squared norm.
   The new squared norm lies in [1,4) for a normal input. */
QFT_AO_INLINE double qft_admission_orbit_scale(double norm) {
    unsigned long long bits;
    double scale;
    __builtin_memcpy(&bits,&norm,sizeof bits);
    unsigned exponent=(unsigned)(bits>>52);
    bits=(unsigned long long)((3070u-exponent)/2u)<<52;
    __builtin_memcpy(&scale,&bits,sizeof scale);
    return scale;
}

/* On the normalized affine seed slice the witness threshold is |y|=1.
   For a homogeneous proposed kick h, y=B(h)/(|U|^2+|V|^2)^2;
   its radius is (|N|^2+|D|^2)/(|U|^2+|V|^2)^2. In particular
   strict admission can be decided before division or a square root.
   The affine calibration is unknown; this is the normalized model.
   Every accepted kick feeds its projective direction to the next kick. */
QFT_AO_INLINE QftAdmissionOrbit qft_admission_orbit(const QftAdmissionOrbitMap *m,
                                                    double sx,double sy,unsigned depth) {
    QftAdmissionOrbit result={0,1,0.,0.,0.,0.};
    double ur=sx,ui=sy,vr=1.,vi=0.;
    double nn=__builtin_fma(sx,sx,sy*sy),dd=1.,total=nn+1.,input=total;
    double threshold=1.;
    int tiny=0;
    for(unsigned step=0;step<depth;++step) {
        double uu_r=__builtin_fma(ur,ur,-ui*ui),uu_i=2.*(ur*ui);
        double vv_r=__builtin_fma(vr,vr,-vi*vi),vv_i=2.*(vr*vi);
        double uv_r=__builtin_fma(ur,vr,-ui*vi),uv_i=__builtin_fma(ur,vi,ui*vr);
        double drive_r=__builtin_fma(m->half_linear,vv_r,-m->half_quadratic*uu_r);
        double drive_i=__builtin_fma(m->half_linear,vv_i,-m->half_quadratic*uu_i);
        double nr=__builtin_fma(-m->time_im,drive_i,__builtin_fma(m->time_re,drive_r,uv_r));
        double ni=__builtin_fma( m->time_im,drive_r,__builtin_fma(m->time_re,drive_i,uv_i));
        vr=__builtin_fma( m->time_im,uv_i,__builtin_fma(-m->time_re,uv_r,vv_r));
        vi=__builtin_fma(-m->time_im,uv_r,__builtin_fma(-m->time_re,uv_i,vv_i));
        nn=__builtin_fma(nr,nr,ni*ni); dd=__builtin_fma(vr,vr,vi*vi);
        total=nn+dd;
        threshold=input*input;
        int strictly_inside=total<threshold;
        tiny=total<0x1p-900;
        if(tiny) {
            /* Preserve a nonzero direction before squaring very small
               components. Its original strict test has already been made. */
            nr*=0x1p600; ni*=0x1p600; vr*=0x1p600; vi*=0x1p600;
            nn=__builtin_fma(nr,nr,ni*ni); dd=__builtin_fma(vr,vr,vi*vi); total=nn+dd;
            if(total==0.) {
                result.valid=0;
                return result;
            }
        }
        ur=__builtin_fma(m->cosine,nr,-m->sine*ni);
        ui=__builtin_fma(m->sine,nr,m->cosine*ni);
        if(!strictly_inside) break;
        ++result.admitted;
        if(step+1==depth) break;
        /* Between rescalings the pair is homogeneous. Strict admission
           bounds its next squared norm by the square of the current one. */
        input=total;
        if((step&3u)==3u || total<0x1p-128 || tiny) {
            double scale=qft_admission_orbit_scale(total);
            ur*=scale; ui*=scale; vr*=scale; vi*=scale;
            input=total*(scale*scale);
        }
    }
    double ratio=depth ? total/threshold : 1.;
    if(tiny) ratio=(ratio*0x1p-600)*0x1p-600;
    /* Squared witness slack divided by (1-m) from the completed square.
       The unit Bloch direction identifies the last proposal, including a pole. */
    result.margin=(1.-ratio)*(1.+ratio);
    double inverse=1./total;
    result.x=2.*(ur*vr+ui*vi)*inverse;
    result.y=2.*(ui*vr-ur*vi)*inverse;
    result.z=(nn-dd)*inverse;
    return result;
}

#undef QFT_AO_INLINE
#endif
