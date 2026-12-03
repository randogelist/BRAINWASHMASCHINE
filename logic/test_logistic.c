#include "qft_logistic.h"
#include <stdio.h>
#include <stdlib.h>

static void check(int ok,const char *label) {
    if (!ok) {fprintf(stderr,"Forced logistic: %s\n",label);exit(1);}
}

/* Straight polynomial composition in extended precision. */
static long double iterate(long double t,QftLogisticRates r,unsigned n) {
    for (unsigned j=0;j<n;++j) {
        long double rate=(j%3==2)?r.b:r.a;
        t=rate*(t-t*t);
    }
    return t;
}

static void compare(QftLogisticRates r,unsigned depth) {
    QftLogisticSample a=qft_logistic_reference(r,depth),b=qft_logistic_observe(r,depth,QFT_L_ALL);
    check(a.end==b.end && a.multiplier==b.multiplier && a.exponent==b.exponent &&
          a.one_word==b.one_word && a.two_words==b.two_words && a.word==b.word &&
          a.right_visits==b.right_visits,"complete word vs serial orbit");
    QftLogisticSample tangent=qft_logistic_observe(r,depth,QFT_L_MULTIPLIER);
    QftLogisticSample returns=qft_logistic_observe(r,depth,QFT_L_RETURN);
    QftLogisticSample symbols=qft_logistic_observe(r,depth,QFT_L_ITINERARY);
    check(a.multiplier==tangent.multiplier && a.exponent==tangent.exponent &&
          a.one_word==returns.one_word && a.two_words==returns.two_words &&
          a.word==symbols.word && a.right_visits==symbols.right_visits,"each projection");
    check(a.end>=0. && a.end<=1. && a.one_word>=0. && a.one_word<=1. &&
          a.two_words>=0. && a.two_words<=1. && a.right_visits<=3*depth && a.word<8,
          "invariant interval and symbols");
    if (depth && depth<=3) {
        long double start=iterate(.3125L,r,3*QFT_L_BURN_WORDS);
        unsigned n=3*depth;
        long double end=iterate(start,r,n),prior=iterate(start,r,n-3);
        check(fabsl(a.end-end)<2.e-8L && fabsl(a.one_word-fabsl(end-prior))<2.e-8L,
              "extended-precision word return");
        if (depth>=2) check(fabsl(a.two_words-fabsl(end-iterate(start,r,n-6)))<2.e-8L,"two-word return");
        long double h=0x1p-25L;
        long double deriv=(iterate(start+h,r,n)-iterate(start-h,r,n))/(2.L*h);
        check(fabsl(ldexpl(a.multiplier,a.exponent)-fabsl(deriv))<1.e-6L*(1.L+fabsl(deriv)),
              "finite-difference tangent at the post-burn state");
    }
}

int main(void) {
    QftFieldMap map=qft_field_map(QFT_BASE_FORCED_LOGISTIC,1.,1.,0.,0.);
    QftLogisticRates low=qft_logistic_rates(&map,-3.,-3.,1.,0.),high=qft_logistic_rates(&map,3.,3.,1.,0.);
    check(low.valid && low.a==2.578125 && low.b==low.a && high.valid && high.a==3.984375 &&
          high.a==high.b,"neutral viewport");
    check(qft_logistic_rate(-.25)==.25 && qft_logistic_rate(4.25)==3.75 &&
          qft_logistic_rate(12.25)==3.75 && qft_logistic_rate(0x1p60)==0.,"reflected rates");
    check(!qft_logistic_rates(&map,INFINITY,0.,1.,0.).valid && !qft_logistic_rates(&map,0.,0.,1.,1.).valid,
          "invalid coordinate or rotation");
    check(qft_logistic_observe(high,17,QFT_L_ALL).multiplier==0.,"depth cap");
    QftLogisticSample identity=qft_logistic_observe(high,0,QFT_L_ALL);
    check(identity.multiplier==1. && identity.exponent==0 && !identity.one_word &&
          !identity.two_words && !identity.right_visits,"empty measured window");
    QftLogisticSample critical=qft_logistic_observe((QftLogisticRates){2.,2.,1},16,QFT_L_ALL);
    check(critical.end==.5 && critical.multiplier==0. && critical.right_visits==0 &&
          !critical.one_word && !critical.two_words,"exact critical fixed point");
    QftLogisticSample tiny=qft_logistic_observe((QftLogisticRates){0x1p-1074,0x1p-1074,1},16,QFT_L_ALL);
    check(tiny.end==0. && tiny.multiplier>0. && tiny.exponent+ilogb(tiny.multiplier)==-1074*48,
          "nonzero subnormal rate keeps its multiplier exponent");
    for (unsigned i=0;i<257;++i) {
        QftLogisticRates rates={2.25+(i%17)*.109375,2.25+(i*29%113)*.015625,1};
        for (unsigned d=0;d<=16;d++) compare(rates,d);
    }
    puts("PASS forced logistic: AAB words, finite-time tangent, returns, itineraries, singular and tiny rates");
    return 0;
}
