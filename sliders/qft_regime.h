#ifndef QFT_REGIME_H
#define QFT_REGIME_H

typedef enum { QFT_DYADIC, QFT_LINEAR } QftRegimeMode;
typedef struct {
    double value;       /* The authoritative physical value, in units of the reference scale. */
    int octave;         /* Selected magnitude band [2^octave, 2^(octave+1)]. */
    QftRegimeMode mode;
} QftRegime;
typedef struct {
    double u;           /* Overview readout in [0,1). */
    int saturated;      /* A finite value rounded onto a limit or the zero seam. */
} QftProjection;

/* An initialized state contains a finite value. Mutations return 1 on success,
   0 on rejection, preserving the previous state. Zero has no local octave. */
int qft_regime_init(QftRegime *r,double value);
int qft_regime_mode(QftRegime *r,QftRegimeMode mode);
int qft_regime_step(QftRegime *r,int direction); /* +/-1, translates by one octave. */
double qft_regime_local(const QftRegime *r);
int qft_regime_edit(QftRegime *r,double fraction); /* Closed local track [0,1]. */

/* signed_axis=0 projects magnitude on either ray. signed_axis=1 maps the
   signed real axis with zero at 1/2. Projection is read-only. seek is an
   explicit overview gesture; it enters dyadic mode. negative_ray chooses
   the sign only for a magnitude-axis seek. */
QftProjection qft_regime_project(const QftRegime *r,int signed_axis);
int qft_regime_seek(QftRegime *r,double u,int signed_axis,int negative_ray);

#endif
