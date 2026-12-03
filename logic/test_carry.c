#include "qft_carry.h"
#include <stdio.h>
#include <stdlib.h>

static void check(int ok,const char *label) {
    if (!ok) {fprintf(stderr,"Pascal carry: %s\n",label);exit(1);}
}

/* Count factors of two directly in n!, independently of binary addition. */
static unsigned factorial_twos(unsigned n) {
    unsigned sum=0;
    for (unsigned power=2;power<=n;power*=2) sum+=n/power;
    return sum;
}

static void compare(QftCarryCell cell) {
    QftCarries full=qft_carry_reference(cell),fast=qft_carry_observe(cell,QFT_C_ALL);
    check(fast.count==factorial_twos(cell.x+cell.y)-factorial_twos(cell.x)-factorial_twos(cell.y),
          "binomial valuation");
    check(full.count==fast.count && full.longest==fast.longest && full.top==fast.top &&
          full.transitions==fast.transitions,"optimized mask against serial addition");
    check(qft_carry_observe(cell,QFT_C_LACE).count==full.count &&
          qft_carry_observe(cell,QFT_C_CHAINS).longest==full.longest &&
          qft_carry_observe(cell,QFT_C_SCALES).top==full.top &&
          qft_carry_observe(cell,QFT_C_SCALES).transitions==full.transitions,"separate projections");
}

static void samples(void) {
    for (unsigned d=0;d<=8;d++) {
        unsigned size=1u<<d;
        for (unsigned x=0;x<size;x++) for (unsigned y=0;y<size;y++)
            compare((QftCarryCell){x,y,d,1});
    }
    unsigned state=1234567;
    for (int i=0;i<4096;i++) {
        state=1664525u*state+1013904223u;unsigned x=state>>16;
        state=1664525u*state+1013904223u;unsigned y=state>>16;
        compare((QftCarryCell){x,y,16,1});
    }
    QftCarries whole=qft_carry_observe((QftCarryCell){65535,1,16,1},QFT_C_ALL);
    check(whole.count==16 && whole.longest==16 && whole.top==16 && whole.transitions==1,
          "carry propagates to the final column");
    QftCarries separated=qft_carry_observe((QftCarryCell){5,5,4,1},QFT_C_ALL);
    check(separated.count==2 && separated.longest==1 && separated.top==3 && separated.transitions==3,
          "two separated carry scales");
}

static void coordinates(void) {
    const double values[]={-1.e32,-1032.875,-1.,-.9765625,-.5,-0x1p-1074,-0.,0x1p-1074,.5,
                            0x1.fffffffffffffp-1,1.,1.125,0x1p50+.25,1.e32};
    for (unsigned d=0;d<=16;d++) {
        unsigned size=1u<<d;
        for (size_t i=0;i<sizeof values/sizeof values[0];i++) {
            long double remainder=fmodl(floorl(ldexpl((long double)values[i],d)),size);
            unsigned expected=(unsigned)(remainder<0.?remainder+size:remainder);
            check(qft_carry_coordinate(values[i],size)==expected,"signed floor and tile period");
        }
    }
    QftFieldMap map=qft_field_map(QFT_BASE_PASCAL_CARRY,1.,1.,0.,0.);
    QftCarryCell cell=qft_carry_cell(&map,1.5,.5,8,1.,0.);
    check(cell.valid && cell.x==139 && cell.y==13,"default oblique lattice");
    QftCarryCell rotated=qft_carry_cell(&map,-.5,1.5,8,0.,1.);
    check(rotated.x==cell.x && rotated.y==cell.y,"quarter-turn basis");
    QftCarryCell moved;
    map=qft_field_map(QFT_BASE_PASCAL_CARRY,1.,1.,.5,-.5);
    moved=qft_carry_cell(&map,1.5,.5,8,1.,0.);
    check(moved.x==163 && moved.y==245,"independent complex-time translations across seam");
    map=qft_field_map(QFT_BASE_PASCAL_CARRY,1.,2.,0.,0.);
    moved=qft_carry_cell(&map,1.5,.5,8,1.,0.);
    check(moved.x==163 && moved.y==245,"lateral slide");
    map=qft_field_map(QFT_BASE_PASCAL_CARRY,2.,1.,0.,0.);
    moved=qft_carry_cell(&map,1.5,.5,8,1.,0.);
    check(moved.x!=cell.x && moved.y!=cell.y,"zoom");
    check(!qft_carry_cell(&map,0.,0.,17,1.,0.).valid && !qft_carry_cell(&map,NAN,0.,8,1.,0.).valid &&
          !qft_carry_cell(&map,0.,0.,8,1.,1.).valid,"invalid grid and seed");
}

int main(void) {
    samples();coordinates();
    puts("PASS Pascal carry: exact valuation, propagation chains, scale boundaries, signed lattice and controls");
    return 0;
}
