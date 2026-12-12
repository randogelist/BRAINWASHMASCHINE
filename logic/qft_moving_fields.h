#ifndef QFT_MOVING_FIELDS_H
#define QFT_MOVING_FIELDS_H

/* Pairs use the five field indices in catalogue order. */
#define QFT_FIELD_PAIRS(X) X(sources,0,4) X(cusp,1,3) X(dipoles,2,0) X(fronts,3,2) X(grid,4,1)

#ifdef __HIP_DEVICE_COMPILE__
#define QFT_FIELDS_FN static __attribute__((device)) inline
#else
#define QFT_FIELDS_FN static inline
#endif

typedef struct { double x,y,c,s,phase; } QftFieldSource;
typedef struct {
    QftFieldSource source[4];
    double c,s,scale,shape;
    unsigned kind;
} QftMovingField;
typedef struct { double primary,probe,contour; } QftFieldReading;
typedef struct {
    QftMovingField field,driver;
    double strength,x_section,y_section;
} QftLayeredField;
typedef struct { double x,y,inv_width_x,inv_width_y,horizontal,vertical; } QftOrbitKick;
typedef struct { QftLayeredField layer; QftOrbitKick kick[2]; } QftOrbitField;

/* On [-pi/2,pi/2] the sine series has a truncation error below 7e-10.
   Host and device use the same scalar range reduction. */
QFT_FIELDS_FN double qft_field_sine(double turns) {
    double u=turns-__builtin_floor(turns+.5);
    if (u>.25) u=.5-u;
    if (u<-.25) u=-.5-u;
    double x=u*0x1.921fb54442d18p+2,xx=x*x;
    double p=1./6227020800.;
    p=-1./39916800.+xx*p;
    p=1./362880.+xx*p;
    p=-1./5040.+xx*p;
    p=1./120.+xx*p;
    p=-1./6.+xx*p;
    return x*(1.+xx*p);
}

typedef struct { double amplitude,turn; } QftFieldPhasor;

QFT_FIELDS_FN QftFieldPhasor qft_field_phasor(const QftMovingField *f,unsigned i,double x,double y) {
    QftFieldSource a=f->source[i];
    double dx=x-a.x,dy=y-a.y,r2=dx*dx+dy*dy;
    double radius=__builtin_sqrt(r2+.023);
    return (QftFieldPhasor){1./(1.+.38*radius),radius*(.68+.46*f->shape+.16*i)+a.phase};
}

/* The dipole guide only needs coherent intensity. Pairwise phase differences
   give the same intensity with three cosine evaluations instead of six
   quadratures. Keep the sum nonnegative at a cancellation to roundoff. */
QFT_FIELDS_FN double qft_field_wave_intensity(const QftMovingField *f,double re,double im) {
    double x=f->scale*(f->c*re-f->s*im),y=f->scale*(f->s*re+f->c*im);
    QftFieldPhasor a=qft_field_phasor(f,0,x,y),b=qft_field_phasor(f,1,x,y),c=qft_field_phasor(f,2,x,y);
    double sum=a.amplitude*a.amplitude+b.amplitude*b.amplitude+c.amplitude*c.amplitude;
    sum+=2.*a.amplitude*b.amplitude*qft_field_sine(a.turn-b.turn+.25);
    sum+=2.*a.amplitude*c.amplitude*qft_field_sine(a.turn-c.turn+.25);
    sum+=2.*b.amplitude*c.amplitude*qft_field_sine(b.turn-c.turn+.25);
    return sum>0.?sum:0.;
}

QFT_FIELDS_FN QftFieldReading qft_moving_field(const QftMovingField *f,double re,double im) {
    const double x=f->scale*(f->c*re-f->s*im),y=f->scale*(f->s*re+f->c*im);
    if (f->kind==0) {
        double real=0.,imag=0.;
        for (unsigned i=0;i<3;++i) {
            QftFieldPhasor a=qft_field_phasor(f,i,x,y);
            real+=a.amplitude*qft_field_sine(a.turn+.25);
            imag+=a.amplitude*qft_field_sine(a.turn);
        }
        double intensity=real*real+imag*imag;
        return (QftFieldReading){intensity*.39,real*.72,intensity*.86};
    }
    if (f->kind==1) {
        QftFieldSource a=f->source[0],b=f->source[1];
        double xx=x*x,yy=y*y;
        double u=x+.46*f->shape*a.c*y+.58*yy/(1.+yy)+.67*b.s;
        double v=.48*(y+.62*a.s*xx/(1.+xx))+.24*b.c;
        double u3=4.*u*u*u,v2=27.*v*v;
        double discriminant=(u3+v2)/(1.+__builtin_fabs(u3)+v2);
        double envelope=1./(1.+125.*discriminant*discriminant);
        return (QftFieldReading){.32*(1.-discriminant)+1.4*envelope,-discriminant,3.*discriminant};
    }
    if (f->kind==2) {
        double potential=0.,gx=0.,gy=0.;
        const double eps2=.10+.11*f->shape;
        for (unsigned i=0;i<3;++i) {
            QftFieldSource a=f->source[i];
            double dx=x-a.x,dy=y-a.y,r2=dx*dx+dy*dy+eps2;
            double inv=1./r2,weight=inv/__builtin_sqrt(r2);
            double moment=a.c*dx+a.s*dy,k=3.*moment*inv;
            potential+=weight*moment;
            gx+=weight*(a.c-k*dx);
            gy+=weight*(a.s-k*dy);
        }
        return (QftFieldReading){__builtin_sqrt(gx*gx+gy*gy)*.22,potential*.65,potential};
    }
    if (f->kind==3) {
        double first=1e40,second=1e40,winner=0.;
        for (unsigned i=0;i<4;++i) {
            QftFieldSource a=f->source[i];
            double dx=x-a.x,dy=y-a.y;
            double u=a.c*dx-a.s*dy,v=a.s*dx+a.c*dy;
            double time=__builtin_sqrt(u*u+(1.15+.81*f->shape+.36*i)*v*v)+.22*a.phase;
            if (time<first) {
                second=first;
                first=time;
                winner=(double)i-1.5;
            } else if (time<second) second=time;
        }
        double gap=second-first;
        return (QftFieldReading){1.35/(1.+24.*gap*gap),winner*.7,first};
    }
    QftFieldSource a=f->source[0],b=f->source[1];
    double ax=x-a.x,ay=y-a.y,bx=x-b.x,by=y-b.y;
    double sa=ax*ax+ay*ay+.055,sb=bx*bx+by*by+.055;
    double p=.66+.68*f->shape,q=.40+.42*f->shape;
    double px=x+p*ax/sa+q*by/sb,py=y-p*ay/sa+q*bx/sb;
    /* Determinant of the softened reciprocal warp's real Jacobian. */
    double la=p/(sa*sa),lb=q/(sb*sb);
    double pxx=1.+la*(sa-2.*ax*ax)-2.*lb*bx*by;
    double pxy=-2.*la*ax*ay+lb*(sb-2.*by*by);
    double pyx=2.*la*ax*ay+lb*(sb-2.*bx*bx);
    double pyy=1.-la*(sa-2.*ay*ay)-2.*lb*bx*by;
    double det=pxx*pyy-pxy*pyx;
    double gx=px-__builtin_floor(px+.5),gy=py-__builtin_floor(py+.5);
    return (QftFieldReading){1.25/(1.+265.*gx*gx)+1.25/(1.+265.*gy*gy),det,px+py};
}

/* Each displacement depends on one coordinate. Evaluate the second shear
   at the result of the first, so the composition has unit determinant
   wherever both displacements are differentiable. */
QFT_FIELDS_FN double qft_field_horizontal(const QftLayeredField *layer,double y) {
    QftFieldReading row=qft_moving_field(&layer->driver,layer->x_section,y);
    return layer->strength*(row.primary/(.55+row.primary)-.38);
}

QFT_FIELDS_FN double qft_field_vertical(const QftLayeredField *layer,double x) {
    QftFieldReading column=qft_moving_field(&layer->driver,x,layer->y_section);
    return layer->strength*(column.contour/(.85+__builtin_fabs(column.contour)));
}

QFT_FIELDS_FN void qft_field_layer(const QftLayeredField *layer,double *x,double *y) {
    if (layer->strength==0.) return;
    *x+=qft_field_horizontal(layer,*y);
    *y+=qft_field_vertical(layer,*x);
}

QFT_FIELDS_FN double qft_orbit_vertical(const QftLayeredField *layer,double x,unsigned iterations) {
    if (layer->driver.kind!=0 || !iterations) return qft_field_vertical(layer,x);
    double intensity=.86*qft_field_wave_intensity(&layer->driver,x,layer->y_section);
    return layer->strength*(intensity/(.85+intensity));
}

/* Compact signed kick profile, with a continuous first derivative at both
   edges of the strip. A second shear acts on the displaced coordinate. */
QFT_FIELDS_FN double qft_orbit_kick_profile(double u) {
    double window=1.-u*u;
    return window>0.?window*window*(.40+u):0.;
}

QFT_FIELDS_FN void qft_orbit_separate(QftFieldSource *a,QftFieldSource *b,double separation) {
    if (separation==0.) return;
    double dx=.5*separation*(b->x-a->x),dy=.5*separation*(b->y-a->y);
    a->x-=dx;a->y-=dy;
    b->x+=dx;b->y+=dy;
}

QFT_FIELDS_FN double qft_orbit_kick_gain(double coupling,unsigned kick,double balance) {
    return kick?-coupling*(1.-balance):coupling*(1.+balance);
}

QFT_FIELDS_FN void qft_apply_orbit_kick(const QftOrbitKick *kick,double *x,double *y) {
    *x+=kick->horizontal*qft_orbit_kick_profile((*y-kick->y)*kick->inv_width_y);
    *y+=kick->vertical*qft_orbit_kick_profile((*x-kick->x)*kick->inv_width_x);
}

QFT_FIELDS_FN void qft_field_orbit(const QftOrbitField *map,unsigned iterations,double *x,double *y) {
    for (unsigned pair=0;pair<iterations/2;++pair) {
        qft_apply_orbit_kick(&map->kick[0],x,y);
        qft_apply_orbit_kick(&map->kick[1],x,y);
    }
    if (iterations&1u) qft_apply_orbit_kick(&map->kick[0],x,y);
}

#undef QFT_FIELDS_FN
#endif
