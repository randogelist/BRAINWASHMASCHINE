#include "audio_signal_tests.h"
#include "dsp.h"
#include "bass.h"
#include "audio_decode.h"
#include <math.h>
#include <stdio.h>

static int close_float(float x, double y, double tolerance) {
    return isfinite(x) && fabs((double)x-y) <= tolerance;
}
typedef struct TestBlocks { float out[600]; size_t total, calls; } TestBlocks;
static void collect_block(const float *samples, size_t count, void *context) {
    TestBlocks *b=(TestBlocks*)context;
    size_t i;
    for(i=0;i<count && b->total<600;++i)b->out[b->total++]=samples[i];
    ++b->calls;
}
int audio_signal_self_test(void) {
    const double pi=3.14159265358979323846;
    DspState d; BassState b;
    float signal[DSP_FFT_SIZE], wave[DSP_FFT_SIZE], db[DSP_BINS], full[DSP_BINS];
    float weights[3]={1.0f,1.0f,1.0f};
    float c1, c2; int checks=0, fails=0; size_t i, peak;
#define CHECK(condition, label) do { ++checks; if (!(condition)) { \
    ++fails; printf("AUDIO_SIGNAL_TEST_FAIL=%s\n", label); } } while (0)
    dsp_init(&d); dsp_spectrum_db(&d, db);
    CHECK(db[8]==DSP_DB_FLOOR,"SILENCE_FLOOR");
    bass_init(&b); bass_update(&b,db,48000,weights,1,0,0,.1f,60,120);
    CHECK(b.target==0 && b.output==0,"SILENCE_ENVELOPE");
    for(i=0;i<DSP_FFT_SIZE;++i)
        signal[i]=(float)(.5*sin(2*pi*8*(double)i/DSP_FFT_SIZE));
    dsp_push(&d,signal,17); dsp_waveform(&d,wave);
    CHECK(wave[DSP_FFT_SIZE-18]==0 && wave[DSP_FFT_SIZE-1]==signal[16],"PARTIAL_WINDOW");
    dsp_init(&d); dsp_push(&d,signal,DSP_FFT_SIZE); dsp_spectrum_db(&d,db);
    peak=1;for(i=2;i<DSP_BINS;++i)if(db[i]>db[peak])peak=i;
    CHECK(peak==8,"FFT_BIN");
    CHECK(close_float(db[8],-6.020599913,.02),"FFT_AMPLITUDE_DBFS");
    weights[0]=0;weights[1]=1;weights[2]=0; bass_init(&b);
    bass_update(&b,db,48000,weights,1,0,0,.1f,60,120);
    CHECK(close_float(b.target,.5,1e-5),"MIDDLE_BAND_AMPLITUDE");
    CHECK(close_float(b.output,.5,1e-5),"ZERO_ATTACK");
    dsp_push(&d,signal,20); dsp_waveform(&d,wave);
    CHECK(wave[0]==signal[20] && wave[DSP_FFT_SIZE-1]==signal[19],"RING_WRAP");
    for(i=0;i<DSP_BINS;++i)db[i]=DSP_DB_FLOOR;
    db[60]=0; weights[0]=weights[1]=weights[2]=1; bass_init(&b);
    bass_update(&b,db,4096,weights,1,0,0,1,60,120);
    CHECK(b.band[0]==0 && b.band[1]==1 && b.band[2]==0,"CROSSOVER_ONE");
    db[60]=DSP_DB_FLOOR;db[120]=0; bass_init(&b);
    bass_update(&b,db,4096,weights,1,0,0,1,60,120);
    CHECK(b.band[0]==0 && b.band[1]==0 && b.band[2]==1,"CROSSOVER_TWO");
    bass_init(&b);bass_update(&b,db,4096,weights,1,.1f,.5f,.1f,60,120);
    CHECK(close_float(b.output,(1-exp(-1.0))/3,1e-5),"ATTACK");
    db[120]=DSP_DB_FLOOR;bass_update(&b,db,4096,weights,1,.1f,.5f,.5f,60,120);
    CHECK(close_float(b.output,((1-exp(-1.0))/3)*exp(-1.0),1e-5),"RELEASE");
    CHECK(close_float(bass_smooth_output(0,1,.2f,.2f),1-exp(-1.0),1e-5),"SMOOTHING");
    c1=200;c2=50;bass_normalize_cutoffs(&c1,&c2);
    CHECK(c1==200 && c2==201,"CUTOFF_ORDER");
    c1=NAN;c2=NAN;bass_normalize_cutoffs(&c1,&c2);
    CHECK(c1==60 && c2==120,"CUTOFF_NAN_DEFAULT");
    /* Prefix is exact through 250 Hz (including an exact boundary bin),
       and explicitly clears the remaining spectrum rather than leaving stale
       values from an earlier full-spectrum request. */
    dsp_reset_signal(&d);
    for(i=0;i<DSP_FFT_SIZE;++i)
        signal[i]=(float)(.5*sin(2*pi*250*(double)i/DSP_FFT_SIZE));
    dsp_push(&d,signal,DSP_FFT_SIZE);dsp_spectrum_db(&d,full);
    dsp_spectrum_db_up_to(&d,db,4096,250);
    CHECK(db[250]==full[250] && db[250]>DSP_DB_FLOOR,"PREFIX_INCLUSIVE_BOUNDARY");
    CHECK(db[251]==DSP_DB_FLOOR && full[251]>DSP_DB_FLOOR,"PREFIX_REMAINDER_FLOOR");
    {
        int same=1;for(i=0;i<=250;++i)if(db[i]!=full[i])same=0;
        CHECK(same,"PREFIX_EQUAL_FULL_SPECTRUM");
    }
    {
        BassState ref,fast;bass_init(&ref);bass_init(&fast);
        bass_update(&ref,full,4096,weights,1,0,0,.1f,60,120);
        bass_update(&fast,db,4096,weights,1,0,0,.1f,60,120);
        CHECK(ref.target==fast.target && ref.output==fast.output &&
              ref.band[0]==fast.band[0] && ref.band[1]==fast.band[1] &&
              ref.band[2]==fast.band[2],"PREFIX_BASS_EQUALITY");
    }
    dsp_spectrum_db_up_to(&d,db,48000,250);
    CHECK(db[23]==full[23] && db[24]==DSP_DB_FLOOR,"PREFIX_NONINTEGRAL_BOUNDARY");
    dsp_spectrum_db_up_to(&d,db,0,250);
    {int quiet=1;for(i=0;i<DSP_BINS;++i)if(db[i]!=DSP_DB_FLOOR)quiet=0;
     CHECK(quiet,"PREFIX_ZERO_SAMPLE_RATE");}
    dsp_reset_signal(&d);dsp_spectrum_db(&d,db);dsp_waveform(&d,wave);
    {int quiet=1;for(i=0;i<DSP_BINS;++i)if(db[i]!=DSP_DB_FLOOR)quiet=0;
     CHECK(quiet && wave[DSP_FFT_SIZE-1]==0,"SIGNAL_RESET");}
    dsp_push(&d,signal,DSP_FFT_SIZE);dsp_spectrum_db(&d,db);
    CHECK(db[250]==full[250],"SIGNAL_RESET_REUSES_PLAN");
    {
        const unsigned char pcm16[]={0x00,0x80,0xff,0x7f}, pcm24[]={0x00,0x00,0x80,0xff,0xff,0x7f};
        const unsigned char pcm32[]={0x00,0x00,0x00,0x80,0xff,0xff,0xff,0x7f};
        float nonfinite=NAN, over=2.0f;
        CHECK(audio_decode_first_channel(pcm16,AUDIO_SAMPLE_PCM16)==-1.f &&
              audio_decode_first_channel(pcm16+2,AUDIO_SAMPLE_PCM16)>0.999f,"DECODE_PCM16");
        CHECK(audio_decode_first_channel(pcm24,AUDIO_SAMPLE_PCM24)==-1.f &&
              audio_decode_first_channel(pcm24+3,AUDIO_SAMPLE_PCM24)>0.999f,"DECODE_PCM24");
        CHECK(audio_decode_first_channel(pcm32,AUDIO_SAMPLE_PCM32)==-1.f &&
              audio_decode_first_channel(pcm32+4,AUDIO_SAMPLE_PCM32)>0.999f,"DECODE_PCM32");
        CHECK(audio_decode_first_channel((const unsigned char*)&nonfinite,AUDIO_SAMPLE_FLOAT32)==0.f &&
              audio_decode_first_channel((const unsigned char*)&over,AUDIO_SAMPLE_FLOAT32)==1.f,"DECODE_FLOAT_SAFETY");
    }
    {
        unsigned char stereo[513*4]; TestBlocks blocks={{0},0,0};
        int matched=1;
        for(i=0;i<513;++i) {stereo[4*i]=(unsigned char)(i&255);stereo[4*i+1]=(unsigned char)((i>>8)&127);
            stereo[4*i+2]=0;stereo[4*i+3]=128;}
        audio_decode_blocks(stereo,513,4,AUDIO_SAMPLE_PCM16,0,collect_block,&blocks);
        for(i=0;i<blocks.total;++i) if(blocks.out[i]!=audio_decode_first_channel(stereo+4*i,AUDIO_SAMPLE_PCM16))matched=0;
        CHECK(blocks.total==513 && blocks.calls==3 && matched,"DECODE_ORDER_AND_BATCHING");
        blocks.total=blocks.calls=0;
        audio_decode_blocks(NULL,257,4,AUDIO_SAMPLE_PCM16,1,collect_block,&blocks);
        matched=1;for(i=0;i<blocks.total;++i)if(blocks.out[i]!=0.f)matched=0;
        CHECK(blocks.total==257 && blocks.calls==2 && matched,"DECODE_SILENT_NULL_PACKET");
        blocks.total=blocks.calls=0;
        audio_decode_blocks(NULL,257,4,AUDIO_SAMPLE_PCM16,0,collect_block,&blocks);
        CHECK(blocks.total==0 && blocks.calls==0,"DECODE_NULL_NONSILENT");
    }
    printf("AUDIO_SIGNAL_TEST=%s CHECKS=%d\n",fails?"FAIL":"PASS",checks);
#undef CHECK
    return fails==0;
}
