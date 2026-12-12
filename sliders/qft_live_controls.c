#include "qft_live_controls.h"
#include "../logic/qft_base.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PI 3.14159265358979323846
Knob knobs[KNOBS] = {
    {2, "Depth n", 0, 16, 3}, {23, "Output phase (rad)", -PI, PI, 0},
    {8, "Dual gain", .15, 8, 1}, {19, "Linear kick gain", 0, 2, 1},
    {20, "Quadratic kick gain", 0, 2, 1}, {13, "Hue rotation (rad)", -PI, PI, 0},
    {100, "Image exposure", .25, 2, 1},
    {101, "Loop frequency (Hz)", -2, 2, .125},
    {102, "Loop radius", 0, 1, 0},
    {103, "Loop angle (rad)", -PI, PI, 0},
    {104, "Shear reversal", 0, 1, 0},
    {105, "Phase twist", -QFT_QG_PHASE_TWIST_LIMIT, QFT_QG_PHASE_TWIST_LIMIT, 0},
    {106, "Seed bend", -QFT_QG_SEED_BEND_LIMIT, QFT_QG_SEED_BEND_LIMIT, 0},
    {107, "Squeeze", -QFT_QG_SQUEEZE_LIMIT, QFT_QG_SQUEEZE_LIMIT, 0},
    {108, "Pulse strength", -QFT_QG_PULSE_LIMIT, QFT_QG_PULSE_LIMIT, QFT_QG_PULSE_DEFAULT},
    {109, "Driver lag", -QFT_ORBIT_DRIVER_LAG_LIMIT, QFT_ORBIT_DRIVER_LAG_LIMIT, 0},
    {110, "Kick separation", -QFT_ORBIT_KICK_SEPARATION_LIMIT, QFT_ORBIT_KICK_SEPARATION_LIMIT, 0},
    {111, "Kick balance", -QFT_ORBIT_KICK_BALANCE_LIMIT, QFT_ORBIT_KICK_BALANCE_LIMIT, 0},
    {112, "Body count", 1, QFT_N_BODY_MAX_COUNT, QFT_N_BODY_DEFAULT_COUNT}
};
Binding bindings[KNOBS];

static double clamp01(double x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static double interpolate(double from, double to, double t) {
    return t == 1 ? to : from + (to-from)*t;
}
static void set_native(int index, double value) {
    knobs[index].value = (index == DEPTH || index == BODY_COUNT) ? floor(value + .5) : value;
}
double qft_position(int i) {
    Binding *b = &bindings[i];
    if (b->count) {
        Target t = b->targets[b->primary];
        double value = knobs[t.index].value;
        if (b->position >= 0 && b->readback == value) return b->position;
        return clamp01((value-t.from)/(t.to-t.from));
    }
    return (knobs[i].value-knobs[i].lo)/(knobs[i].hi-knobs[i].lo);
}
void qft_move(int i, double fraction) {
    Binding *b = &bindings[i];
    double t = clamp01(fraction);
    if (!b->count) { set_native(i, interpolate(knobs[i].lo,knobs[i].hi,t)); return; }
    for (int j=0; j<b->count; ++j) {
        Target v = b->targets[j];
        set_native(v.index, interpolate(v.from,v.to,t));
    }
    b->position=t;
    b->readback=knobs[b->targets[b->primary].index].value;
}
static int parse_index(const char *s) {
    char *end;
    if (!s || !*s) return -1;
    long id=strtol(s,&end,10);
    if (!*end) for(int i=0;i<KNOBS;++i) if(knobs[i].id==id) return i;
    return -1;
}
static int number(const char *s,double lo,double hi,double *out) {
    char *end;
    if (!s || !*s) return 0;
    double v=strtod(s,&end);
    if (*end || !isfinite(v) || v<lo || v>hi) return 0;
    *out=v;
    return 1;
}
static int fail(char *out,size_t cap,const char *reason) {
    snprintf(out,cap,"%s",reason);
    return 0;
}
int qft_control_command(char *body,char *error,size_t cap) {
    const char *ws=" \t\r\n";
    char *op=strtok(body,ws);
    if (!op) return fail(error,cap,"Empty command");
    int i=parse_index(strtok(NULL,ws));
    if (i<0) return fail(error,cap,"Unknown slider");
    if (!strcmp(op,"set")) {
        int used[KNOBS]={0};
        double next[KNOBS];
        for (;;) {
            if (i<0 || used[i] || !number(strtok(NULL,ws),knobs[i].lo,knobs[i].hi,&next[i]))
                return fail(error,cap,"Invalid, repeated or out-of-range setting");
            used[i]=1;
            char *more=strtok(NULL,ws);
            if (!more) break;
            if (strcmp(more,"set")) return fail(error,cap,"Expected another set");
            i=parse_index(strtok(NULL,ws));
        }
        for(int j=0;j<KNOBS;++j) if(used[j]) set_native(j,next[j]);
        return 1;
    }
    if (!strcmp(op,"unbind") && !strtok(NULL,ws)) {
        bindings[i]=(Binding){0};
        return 1;
    }
    if (!strcmp(op,"move")) {
        double t;
        if (!bindings[i].count || !number(strtok(NULL,ws),0,1,&t) || strtok(NULL,ws))
            return fail(error,cap,"Expected bound slider and position in [0,1]");
        qft_move(i,t);
        return 1;
    }
    if (!strcmp(op,"bind")) {
        const char *alphabet="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-";
        char *label=strtok(NULL,ws);
        if (!label || strlen(label)>40 || strspn(label,alphabet)!=strlen(label))
            return fail(error,cap,"Invalid slider name");
        Binding b={0};
        for(size_t j=0;label[j];++j) b.name[j]=label[j]=='_'?' ':label[j];
        b.primary=-1; b.position=-1;
        int used[KNOBS]={0};
        char *id;
        while((id=strtok(NULL,ws))) {
            int j=parse_index(id);
            if (j<0 || used[j]) return fail(error,cap,"Invalid or duplicate binding target");
            Target *v=&b.targets[b.count];
            v->index=j;
            if(!number(strtok(NULL,ws),knobs[j].lo,knobs[j].hi,&v->from) ||
               !number(strtok(NULL,ws),knobs[j].lo,knobs[j].hi,&v->to))
                return fail(error,cap,"Invalid binding endpoints");
            used[j]=1;
            if(b.primary<0 && v->from!=v->to) b.primary=b.count;
            ++b.count;
        }
        if(b.primary<0) return fail(error,cap,"At least one target must move");
        bindings[i]=b;
        return 1;
    }
    return fail(error,cap,"Unknown or malformed command");
}
