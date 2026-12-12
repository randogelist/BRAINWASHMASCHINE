#ifndef QFT_TIME_LOOP_H
#define QFT_TIME_LOOP_H

#include <stdint.h>

typedef struct {
    int64_t ticks_per_second,anchor_tick;
    double anchor_turn,frequency_hz,radius,angle_rad;
    int paused,visible,linear;
    unsigned anchor_lap_parity;
} QftTimeLoop;
typedef struct {
    double turn,re_offset,im_offset; /* turn holds model time in linear mode. */
    /* Color identity of the continuously followed square root of the offset. */
    unsigned root_sheet_swap;
} QftTimePoint;

void qft_time_loop_init(QftTimeLoop *loop,int64_t ticks_per_second,int64_t now);
void qft_time_loop_init_linear(QftTimeLoop *loop,int64_t ticks_per_second,int64_t now);
int qft_time_loop_set(QftTimeLoop *loop,double frequency_hz,double radius,double angle_rad,int64_t now);
int qft_time_loop_running(const QftTimeLoop *loop);
void qft_time_loop_pause(QftTimeLoop *loop,int pause,int64_t now);
void qft_time_loop_visible(QftTimeLoop *loop,int visible,int64_t now);
void qft_time_loop_restart(QftTimeLoop *loop,int64_t now);
QftTimePoint qft_time_loop_sample(const QftTimeLoop *loop,int64_t now);

#endif
