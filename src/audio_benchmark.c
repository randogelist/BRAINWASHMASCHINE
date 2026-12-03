#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "dsp.h"
#include "bass.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static double now_ms(void) {
    LARGE_INTEGER t, frequency;
    if(!QueryPerformanceCounter(&t)||!QueryPerformanceFrequency(&frequency)||frequency.QuadPart<=0)return -1.;
    return 1000.*(double)t.QuadPart/(double)frequency.QuadPart;
}
#else
#include <time.h>
static double now_ms(void) {
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t))return -1.;
    return 1000.*t.tv_sec+1e-6*t.tv_nsec;
}
#endif
static int positive_integer(const char *s,long lo,long hi,long *out) {
    char *end;long n;
    if(!s||!*s)return 0;
    for(const char *p=s;*p;++p)if(*p<'0'||*p>'9')return 0;
    n=strtol(s,&end,10);if(*end||n<lo||n>hi)return 0;*out=n;return 1;
}
int main(int argc,char **argv) {
    long iterations=1000,rate=48000;DspState d;BassState b;
    float signal[DSP_FFT_SIZE],full[DSP_BINS],prefix[DSP_BINS],weights[3]={1,1,1};
    const double pi=3.14159265358979323846;volatile float sink=0.f;double start,full_ms,bass_ms;
    for(int a=1;a<argc;++a){
        if(!strcmp(argv[a],"--help")){
            puts("Usage: run_audio_benchmark.cmd [--iterations 10..100000] [--sample-rate 8000..384000]");return 0;
        }
        if(a+1>=argc){fprintf(stderr,"Missing argument: %s\n",argv[a]);return 1;}
        if(!strcmp(argv[a],"--iterations")){
            if(!positive_integer(argv[++a],10,100000,&iterations)){fputs("Invalid iterations\n",stderr);return 1;}
        } else if(!strcmp(argv[a],"--sample-rate")){
            if(!positive_integer(argv[++a],8000,384000,&rate)){fputs("Invalid sample rate\n",stderr);return 1;}
        } else {fprintf(stderr,"Unknown argument: %s\n",argv[a]);return 1;}
    }
    dsp_init(&d);bass_init(&b);
    for(size_t i=0;i<DSP_FFT_SIZE;++i)signal[i]=(float)(.3*sin(2*pi*80*i/rate)+.15*sin(2*pi*160*i/rate));
    dsp_push(&d,signal,DSP_FFT_SIZE);
    dsp_spectrum_db(&d,full);dsp_spectrum_db_up_to(&d,prefix,(unsigned)rate,250);
    for(size_t i=0;i<DSP_BINS;++i){
        const int selected=(unsigned long long)i*(unsigned long long)rate<=250ull*DSP_FFT_SIZE;
        if(selected ? full[i]!=prefix[i] : prefix[i]!=DSP_DB_FLOOR){fprintf(stderr,"AUDIO_BENCHMARK=PARITY_FAIL BIN=%zu\n",i);return 1;}
    }
    for(int i=0;i<20;++i){dsp_spectrum_db(&d,full);dsp_spectrum_db_up_to(&d,prefix,(unsigned)rate,250);}
    start=now_ms();if(start<0.){fputs("Timing unavailable\n",stderr);return 1;}
    for(long i=0;i<iterations;++i){dsp_spectrum_db(&d,full);sink+=full[(size_t)i%DSP_BINS];}
    full_ms=now_ms()-start;
    start=now_ms();
    for(long i=0;i<iterations;++i){dsp_spectrum_db_up_to(&d,prefix,(unsigned)rate,250);bass_update(&b,prefix,(unsigned)rate,weights,4,.05f,.4f,.015f,60,120);sink+=b.output;}
    bass_ms=now_ms()-start;
    printf("AUDIO_BENCHMARK=PASS\nSCOPE=CPU_FFT_KERNEL_NOT_WASAPI_UI_OR_RENDER\n");
    printf("FFT_SIZE=%d SAMPLE_RATE=%ld HZ_LIMIT=250 ITERATIONS=%ld\n",DSP_FFT_SIZE,rate,iterations);
    printf("FULL_SPECTRUM_MS_PER_CALL=%.6f\nBASS_SPECTRUM_AND_MIX_MS_PER_CALL=%.6f\n",full_ms/iterations,bass_ms/iterations);
    printf("OUTPUT_SINK=%.3f\n",(double)sink);
    return 0;
}
