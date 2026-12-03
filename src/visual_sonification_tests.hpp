#pragma once
#include "visual_sonification.hpp"
#include "visual_sound_effects_tests.hpp"
#include "visual_sound_cuts_tests.hpp"
#include "visual_sound_clean_tests.hpp"
#include <cmath>
#include <cstdint>
#include <ostream>
#include <vector>
namespace visual_sonification_tests {
inline bool run(std::ostream& out){
    using namespace visual_sonification;
    bool ok=true;
    auto check=[&](bool b,const char* name){out<<"VISUAL_SOUND_TEST="<<name<<" RESULT="<<(b?"PASS":"FAIL")<<'\n';ok=ok&&b;};
    constexpr int W=320,H=180;
    std::vector<std::uint32_t> black(W*H,0),white(W*H,0x00ffffff),tiny(W*H,0x00010101);
    Tracker tracker;
    auto sigBlack=capture(black,W,H),sigWhite=capture(white,W,H);
    check(sigBlack.valid&&sigWhite.valid,"CAPTURE");
    check(tracker.advance(sigBlack).level==0.,"FIRST_FRAME_SILENT");
    check(tracker.hasBaseline(),"BASELINE_RETAINED");
    check(tracker.advance(sigBlack).level==0.,"STATIC_SILENT");
    const auto quiet=tracker.advance(capture(tiny,W,H));
    check(quiet.level>0. && quiet.level<.1,"SUBTLE_CHANGE_AUDIBLE_BUT_QUIET");
    check(tracker.advance(capture(tiny,W,H)).level==0.,"SMALL_UNCHANGED_SILENT");
    const auto loud=tracker.advance(sigWhite);
    check(loud.level>quiet.level*3.,"DYNAMIC_RANGE");
    check(loud.level>.18&&loud.activity>.95,"LARGE_CHANGE_LOUD");
    check(tracker.advance(sigWhite).level==0.,"UNCHANGED_SILENT");
    check(loud.frequency>=100.&&loud.frequency<=800.&&std::fabs(loud.pan)<.05,"SOUND_BOUNDS");
    std::vector<std::uint32_t> left(W*H,0),right(W*H,0);
    for(int y=0;y<H;++y)for(int x=0;x<W/2;++x){left[y*W+x]=0x00ffffff;right[y*W+(W-1-x)]=0x00ffffff;}
    const auto baseline=sigBlack;
    check(compare(baseline,capture(left,W,H)).pan<-.4,"LEFT_CHANGE_PANS_LEFT");
    check(compare(baseline,capture(right,W,H)).pan>.4,"RIGHT_CHANGE_PANS_RIGHT");
    const auto invalid=capture(black,0,H);
    check(!invalid.valid&&compare(sigBlack,invalid).level==0.,"INVALID_IMAGE_SILENT");
    auto altered=sigWhite;altered.aspect=2.5;
    check(compare(sigBlack,altered).level==0.,"ASPECT_CHANGE_REBASE");
    auto subthreshold=sigBlack;
    subthreshold.rgb[0]=1;
    check(compare(sigBlack,subthreshold).level==0.,"SUBTHRESHOLD_NOISE_SILENT");
    tracker.reset();check(!tracker.hasBaseline()&&tracker.advance(sigWhite).level==0.,"RESET_SILENT");
    check(std::fabs(sensitivityGain(.5)-1.)<1e-12 &&
          std::fabs(pitchMultiplier(.5)-1.)<1e-12 &&
          std::fabs(decayRate(.75)-1.6)<1e-12,"FX_NOMINAL_PRESERVES_V039");
    check(sensitivityGain(0.)<1. && sensitivityGain(1.)>1. &&
          std::fabs(pitchMultiplier(0.)-.5)<1e-12 &&
          std::fabs(pitchMultiplier(1.)-2.)<1e-12 &&
          decayRate(0.)>decayRate(1.),"FX_MONOTONIC_BOUNDS");
    auto subtle=sigBlack;
    // One RGB step everywhere: audible when the threshold is raised,
    // silent when sensitivity is reduced; identical images stay silent.
    for(auto& channel:subtle.rgb)channel=1;
    const auto lower=compare(sigBlack,subtle,sensitivityGain(0.));
    const auto upper=compare(sigBlack,subtle,sensitivityGain(1.));
    check(upper.level>lower.level && upper.level>0.,"FX_SENSITIVITY_EFFECT");
    check(compare(subtle,subtle,sensitivityGain(1.)).level==0. &&
          compare(sigBlack,sigBlack,sensitivityGain(1.)).level==0.,"FX_STILLNESS_EXACT_SILENCE");
    check(std::fabs(compare(sigBlack,sigWhite).level-compare(sigBlack,sigWhite,1.).level)<1e-14,
          "FX_NEUTRAL_COMPARISON_EQUAL");
    const auto nominal=inputMix(std::array<float,4>{{.5f,0.f,0.f,0.f}});
    check(nominal.rgb==1.&&nominal.luminance==0.&&nominal.chroma==0.&&nominal.edges==0.,
          "INPUT_NOMINAL_RGB_ONLY");
    check(std::fabs(compare(sigBlack,sigWhite,1.,nominal).level-
                    compare(sigBlack,sigWhite).level)<1e-14,
          "INPUT_DEFAULT_PRESERVES_ORIGINAL_SOUND");
    const auto muted=inputMix(std::array<float,4>{{0.f,0.f,0.f,0.f}});
    check(compare(sigBlack,sigWhite,1.,muted).level==0.,"INPUT_ALL_ZERO_SILENT");
    const auto onlyLuma=inputMix(std::array<float,4>{{0.f,.5f,0.f,0.f}});
    const auto onlyColor=inputMix(std::array<float,4>{{0.f,0.f,.5f,0.f}});
    const auto onlyEdges=inputMix(std::array<float,4>{{0.f,0.f,0.f,.5f}});
    check(compare(sigBlack,sigWhite,1.,onlyLuma).level>.18,"INPUT_LUMINANCE_RESPONSE");
    check(compare(sigBlack,sigWhite,1.,onlyColor).level==0.,"INPUT_CHROMA_IGNORES_GRAY");
    std::vector<std::uint32_t> pureRed(W*H,0x00ff0000),pureBlue(W*H,0x000000ff);
    check(compare(capture(pureRed,W,H),capture(pureBlue,W,H),1.,onlyColor).level>.18,
          "INPUT_CHROMA_RESPONSE");
    check(compare(sigBlack,sigWhite,1.,onlyEdges).level==0.,
          "INPUT_EDGES_IGNORE_UNIFORM_CHANGE");
    check(compare(sigBlack,capture(left,W,H),1.,onlyEdges).level>0.,
          "INPUT_EDGES_TRACK_MOVING_CONTOUR");
    check(compare(sigBlack,sigBlack,1.,InputMix{2.,2.,2.,2.}).level==0.,
          "INPUT_STILLNESS_SILENT_ALL_CHANNELS");
    check(compare(sigBlack,sigWhite,1.,InputMix{2.,0.,0.,0.}).level>=
          compare(sigBlack,sigWhite,1.,nominal).level,
          "INPUT_RGB_GAIN_MONOTONIC");
    // Dynamics-input guarantees: identity default; no motion generates audio
    // even at maximal gain; attack is tied to CHANGE IN CHANGE, not color.
    const auto defaultDynamics=dynamicsInput(std::array<float,4>{{.5f,.5f,0.f,0.f}});
    check(gateMultiplier(.5)==1.&&snapPower(.5)==1.&&
          defaultDynamics.attack==0.&&defaultDynamics.pitchKick==0.,
          "DYNAMICS_DEFAULT_IDENTITY");
    check(std::fabs(compare(sigBlack,sigWhite,1.,nominal,defaultDynamics).level-
                    compare(sigBlack,sigWhite).level)<1e-14,
          "DYNAMICS_NEUTRAL_PRESERVES_0311");
    check(gateMultiplier(0.)<1.&&gateMultiplier(1.)>1.&&
          snapPower(0.)<1.&&snapPower(1.)>1.,"DYNAMICS_BOUNDS");
    auto oneStep=sigBlack;
    for(auto& c:oneStep.rgb)c=1;
    const auto lowGate=dynamicsInput(std::array<float,4>{{0.f,.5f,0.f,0.f}});
    const auto highGate=dynamicsInput(std::array<float,4>{{1.f,.5f,0.f,0.f}});
    check(compare(sigBlack,oneStep,1.,nominal,lowGate).level>0.&&
          compare(sigBlack,oneStep,1.,nominal,highGate).level==0.,
          "DYNAMICS_GATE_REJECTS_SMALL_MOTION");
    const auto softCurve=dynamicsInput(std::array<float,4>{{.5f,0.f,0.f,0.f}});
    const auto hardCurve=dynamicsInput(std::array<float,4>{{.5f,1.f,0.f,0.f}});
    check(compare(sigBlack,oneStep,1.,nominal,softCurve).level>
          compare(sigBlack,oneStep,1.,nominal,hardCurve).level,
          "DYNAMICS_SNAP_POWERS_SMALL_MOTION");
    auto sigGray10=sigBlack,sigGray20=sigBlack;
    sigGray10.rgb.fill(10);sigGray20.rgb.fill(20);
    const auto strongAttack=dynamicsInput(std::array<float,4>{{.5f,.5f,1.f,0.f}});
    Tracker stepTracker;
    check(stepTracker.advance(sigBlack,1.,nominal,strongAttack).level==0.,
          "DYNAMICS_INITIAL_FRAME_SILENT");
    const auto attackFirst=stepTracker.advance(sigGray10,1.,nominal,strongAttack);
    const auto attackSteady=stepTracker.advance(sigGray20,1.,nominal,strongAttack);
    check(attackFirst.level>attackSteady.level*2.,
          "DYNAMICS_RISING_ATTACK_VS_STEADY_MOTION");
    check(stepTracker.advance(sigGray20,1.,nominal,strongAttack).level==0.,
          "DYNAMICS_UNCHANGED_SILENT");
    const auto sharpPitch=dynamicsInput(std::array<float,4>{{.5f,.5f,0.f,1.f}});
    Tracker pitchTracker;pitchTracker.advance(sigBlack,1.,nominal,sharpPitch);
    const auto kicked=pitchTracker.advance(sigGray10,1.,nominal,sharpPitch);
    check(kicked.frequency>compare(sigBlack,sigGray10).frequency,
          "DYNAMICS_PITCH_KICK_ON_RISING_MOTION");
    check(pitchTracker.advance(sigGray10,1.,nominal,sharpPitch).level==0.,
          "DYNAMICS_PITCH_KICK_STILL_SILENT");
    const auto extreme=dynamicsInput(std::array<float,4>{{0.f,0.f,1.f,1.f}});
    Tracker staticTracker;
    staticTracker.advance(sigWhite,5.,InputMix{2.,2.,2.,2.},extreme);
    check(staticTracker.advance(sigWhite,5.,InputMix{2.,2.,2.,2.},extreme).level==0.,
          "DYNAMICS_EXTREME_STATIC_SILENT");
    staticTracker.reset();
    check(staticTracker.advance(sigBlack,5.,nominal,sharpPitch).level==0.,
          "DYNAMICS_RESET_REBASE");
    // Local 8x3 motion analyzer, multi-voice routing, and strict silence.
    const auto zeroSpatial=spatialInput(std::array<float,4>{{0,0,0,0}});
    const auto fullSpatial=spatialInput(std::array<float,4>{{1,1,1,1}});
    check(zeroSpatial.focus==0.&&zeroSpatial.width==0.&&
          fullSpatial.focus==1.&&fullSpatial.width==1.,
          "SPATIAL_SLIDER_BOUNDS");
    const auto neutralA=compare(sigBlack,sigWhite,1.,nominal,defaultDynamics);
    const auto neutralB=compare(sigBlack,sigWhite,1.,nominal,defaultDynamics,zeroSpatial);
    check(neutralA.level==neutralB.level&&neutralA.frequency==neutralB.frequency&&
          neutralB.leftLevel==0.&&neutralB.rightLevel==0.&&neutralB.spatialWidth==0.,
          "SPATIAL_ZERO_RESTORES_0312");
    check(compare(sigBlack,sigBlack,5.,InputMix{2,2,2,2},Dynamics{0,0,1,1},fullSpatial).level==0.&&
          compare(sigBlack,sigBlack,5.,InputMix{2,2,2,2},Dynamics{0,0,1,1},fullSpatial).leftLevel==0.,
          "SPATIAL_STATIC_SILENT_EXTREME");
    const auto spatialMuted=compare(sigBlack,sigWhite,5.,muted,defaultDynamics,fullSpatial);
    check(spatialMuted.level==0.&&spatialMuted.leftLevel==0.&&spatialMuted.rightLevel==0.,
          "SPATIAL_MUTED_INPUT_SILENT");
    const auto localLeft=compare(sigBlack,capture(left,W,H),1.,nominal,defaultDynamics,fullSpatial);
    const auto localRight=compare(sigBlack,capture(right,W,H),1.,nominal,defaultDynamics,fullSpatial);
    check(localLeft.leftLevel>0.&&localLeft.rightLevel==0.&&
          localRight.rightLevel>0.&&localRight.leftLevel==0.,
          "SPATIAL_INDEPENDENT_STEREO_ROUTING");
    check(localLeft.leftActivity>0.&&localLeft.rightActivity==0.&&
          localRight.leftActivity==0.&&localRight.rightActivity>0.,
          "SPATIAL_ACTIVITY_CHANNEL_ISOLATION");
    auto patch=baseline;
    for(int y=0;y<kGridH/kLocalRows;++y)for(int x=0;x<kGridW/kLocalCols;++x){
        const auto k=std::size_t(3*(y*kGridW+x));
        patch.rgb[k]=patch.rgb[k+1]=patch.rgb[k+2]=18;
    }
    const auto natural=compare(baseline,patch,1.,nominal,defaultDynamics,zeroSpatial);
    const auto focused=compare(baseline,patch,1.,nominal,defaultDynamics,
                               Spatial{1.,0.,0.,0.});
    check(focused.level>natural.level&&focused.activity>natural.activity,
          "SPATIAL_FOCUS_REVEALS_LOCAL_HOTSPOT");
    check(compare(baseline,sigWhite,1.,nominal,defaultDynamics,Spatial{1.,0.,0.,0.}).level>=
          compare(baseline,sigWhite,1.,nominal,defaultDynamics).level,
          "SPATIAL_FOCUS_PRESERVES_GLOBAL_MOTION");
    auto top=baseline,bottom=baseline;
    for(int y=0;y<kGridH/kLocalRows;++y)for(int x=0;x<kGridW/kLocalCols;++x){
        const auto kt=std::size_t(3*(y*kGridW+x));
        const auto kb=std::size_t(3*((kGridH-1-y)*kGridW+x));
        for(int c=0;c<3;++c)top.rgb[kt+c]=bottom.rgb[kb+c]=255;
    }
    const auto pitchedTop=compare(baseline,top,1.,nominal,defaultDynamics,fullSpatial);
    const auto pitchedBottom=compare(baseline,bottom,1.,nominal,defaultDynamics,fullSpatial);
    check(pitchedTop.leftFrequency>pitchedBottom.leftFrequency&&
          pitchedTop.leftLevel>0.&&pitchedBottom.leftLevel>0.,
          "SPATIAL_HEIGHT_PITCH_SEPARATION");
    check(std::isfinite(focused.level)&&std::isfinite(localLeft.leftFrequency)&&
          focused.level>=0.&&focused.level<=.28&&
          localLeft.leftLevel>=0.&&localLeft.leftLevel<=.20,
          "SPATIAL_FINITE_BOUNDED_AUDIO");
    Tracker localTracker;
    check(localTracker.advance(sigBlack,1.,nominal,defaultDynamics,fullSpatial).leftLevel==0.,
          "SPATIAL_FIRST_FRAME_REBASE");
    const auto firstHit=localTracker.advance(capture(left,W,H),1.,nominal,defaultDynamics,fullSpatial);
    const auto steadyHit=localTracker.advance(sigBlack,1.,nominal,defaultDynamics,fullSpatial);
    check(firstHit.leftLevel>steadyHit.leftLevel&&steadyHit.leftLevel>0.,
          "SPATIAL_HITS_EMPHASIZE_ONSET");
    const auto staticAfter=localTracker.advance(sigBlack,1.,nominal,defaultDynamics,fullSpatial);
    check(staticAfter.level==0.&&staticAfter.leftLevel==0.&&staticAfter.rightLevel==0.,
          "SPATIAL_UNCHANGED_FRAME_ALL_VOICES_SILENT");
    localTracker.reset();
    check(localTracker.advance(capture(left,W,H),1.,nominal,defaultDynamics,fullSpatial).leftLevel==0.,
          "SPATIAL_RESET_REBASE");
    // Microlocal 8x3 polyphony: off restores the previous engine,
    // individual presented-image tiles produce distinct positioned voices.
    const auto microOff=microInput(std::array<float,4>{{0.f,0.f,0.f,0.f}});
    const auto microFull=microInput(std::array<float,4>{{1.f,1.f,1.f,1.f}});
    const auto microNeutral=compare(baseline,sigWhite,1.,nominal,defaultDynamics,fullSpatial);
    const auto microDisabled=compare(baseline,sigWhite,1.,nominal,defaultDynamics,fullSpatial,microOff);
    check(microDisabled.level==microNeutral.level&&microDisabled.leftLevel==microNeutral.leftLevel&&
          microDisabled.rightLevel==microNeutral.rightLevel&&microDisabled.microMix==0.,
          "MICRO_ZERO_PRESERVES_0313");
    check(microFull.voices==1.&&microFull.contrast==1.&&microFull.spark==1.&&
          microFull.spread==1.,"MICRO_SLIDER_LIMITS");
    auto localTile=[&](int col,int row,int color){
        auto sig=baseline;
        for(int y=row*(kGridH/kLocalRows);y<(row+1)*(kGridH/kLocalRows);++y)
        for(int x=col*(kGridW/kLocalCols);x<(col+1)*(kGridW/kLocalCols);++x){
            const auto idx=std::size_t(3*(y*kGridW+x));
            for(int c=0;c<3;++c)sig.rgb[idx+c]=static_cast<std::uint8_t>(color);
        }
        return sig;
    };
    const auto topLeft=localTile(0,0,255),bottomRight=localTile(kLocalCols-1,kLocalRows-1,255);
    const auto voiceLeft=compare(baseline,topLeft,1.,nominal,defaultDynamics,fullSpatial,microFull);
    const auto voiceRight=compare(baseline,bottomRight,1.,nominal,defaultDynamics,fullSpatial,microFull);
    check(voiceLeft.microMix==1.&&voiceLeft.microLevel[0]>0.&&
          voiceLeft.microLevel[1]==0.&&voiceLeft.microLevel[kLocalCount-1]==0.&&
          voiceRight.microLevel[kLocalCount-1]>0.&&voiceRight.microLevel[0]==0.,
          "MICRO_INDEPENDENT_POSITIONED_VOICES");
    check(voiceLeft.microFrequency[0]>voiceRight.microFrequency[kLocalCount-1]&&
          voiceLeft.microFrequency[0]<=1600.&&voiceRight.microFrequency[kLocalCount-1]>=80.,
          "MICRO_3D_PITCH_GEOMETRY");
    const auto microMuted=compare(baseline,topLeft,1.,muted,defaultDynamics,fullSpatial,microFull);
    check(microMuted.microLevel[0]==0.&&microMuted.microSpark[0]==0.&&microMuted.level==0.,
          "MICRO_MUTED_INPUTS_SILENT");
    const auto microUnchanged=compare(topLeft,topLeft,5.,InputMix{2.,2.,2.,2.},
        Dynamics{0.,0.,1.,1.},fullSpatial,microFull);
    check(microUnchanged.level==0.&&microUnchanged.microLevel[0]==0.&&
          microUnchanged.microSpark[0]==0.,"MICRO_UNCHANGED_FRAME_STRICT_SILENCE");
    check(compare(baseline,topLeft,1.,nominal,defaultDynamics,
          Spatial{1.,0.,1.,1.},microFull).microMix==0.,
          "MICRO_REQUIRES_SPATIAL_SPLIT");
    const auto softContrast=compare(baseline,localTile(1,1,12),1.,nominal,defaultDynamics,
        fullSpatial,Micro{1.,0.,0.,0.});
    const auto hardContrast=compare(baseline,localTile(1,1,12),1.,nominal,defaultDynamics,
        fullSpatial,Micro{1.,1.,0.,0.});
    check(softContrast.microLevel[kLocalCols+1]>hardContrast.microLevel[kLocalCols+1]&&
          hardContrast.microLevel[kLocalCols+1]>0.,"MICRO_HOTSPOT_BIAS_SELECTIVITY");
    Tracker microTracker;
    check(microTracker.advance(baseline,1.,nominal,defaultDynamics,fullSpatial,microFull).microMix==0.,
          "MICRO_FIRST_FRAME_NO_ONSET");
    const auto brightHit=microTracker.advance(topLeft,1.,nominal,defaultDynamics,fullSpatial,microFull);
    const auto nextHit=microTracker.advance(baseline,1.,nominal,defaultDynamics,fullSpatial,microFull);
    check(brightHit.microSpark[0]>0.&&nextHit.microSpark[0]==0.&&
          brightHit.microLevel[0]>0.&&nextHit.microLevel[0]>0.,
          "MICRO_PER_CELL_EDGE_ONSET");
    check(microTracker.advance(baseline,1.,nominal,defaultDynamics,fullSpatial,microFull).
          microLevel[0]==0.,"MICRO_SUBSEQUENT_STILLNESS_SILENT");
    microTracker.reset();
    check(microTracker.advance(topLeft,1.,nominal,defaultDynamics,fullSpatial,microFull).
          microSpark[0]==0.,"MICRO_RESET_ZERO_ONSET");
    const auto fullMotion=compare(sigBlack,sigWhite,5.,InputMix{2,2,2,2},
        Dynamics{0,0,1,1},fullSpatial,microFull);
    bool microBounded=fullMotion.microMix==1.;
    for(int i=0;i<kLocalCount;++i){
        const auto idx=static_cast<std::size_t>(i);
        microBounded=microBounded && std::isfinite(fullMotion.microLevel[idx]) &&
            std::isfinite(fullMotion.microFrequency[idx]) &&
            std::isfinite(fullMotion.microSpark[idx]) &&
            fullMotion.microLevel[idx]>=0. && fullMotion.microLevel[idx]<=.06 &&
            fullMotion.microFrequency[idx]>=80. && fullMotion.microFrequency[idx]<=1600. &&
            fullMotion.microSpark[idx]>=0. && fullMotion.microSpark[idx]<=1.;
    }
    check(microBounded,"MICRO_ALL_24_VOICES_FINITE_BOUNDED");
    check(microPanForCell(0,1.)<-.8 && microPanForCell(kLocalCols-1,1.)>.8 &&
          microPanForCell(0,0.)==0. && microPanForCell(kLocalCount,1.)==0.,
          "MICRO_EQUAL_POWER_POSITION_GEOMETRY");
    // Toggling the polyphony dial during motion must not synthesize a
    // false local attack; evidence is tracked even with audio voices off.
    Tracker toggleTracker;
    toggleTracker.advance(baseline,1.,nominal,defaultDynamics,fullSpatial,microOff);
    toggleTracker.advance(topLeft,1.,nominal,defaultDynamics,fullSpatial,microOff);
    const auto afterToggle=toggleTracker.advance(baseline,1.,nominal,defaultDynamics,fullSpatial,microFull);
    check(afterToggle.microLevel[0]>0. && afterToggle.microSpark[0]==0.,
          "MICRO_DIAL_TOGGLE_NO_FAKE_ONSET");
    // Precision 144: the new 3x3 analysis bins serve the existing 24 audio
    // voices; no new interpolation or unobserved frame may make an onset.
    const auto precisionZero=precisionInput(std::array<float,4>{{0,0,0,0}});
    const auto precisionFull=precisionInput(std::array<float,4>{{1,1,1,1}});
    check(kDetailCols==16 && kDetailRows==9 && kDetailCount==144 &&
          kDetailSamples==9 && kLocalCount==24,
          "PRECISION_144_SUBCELLS_24_VOICES");
    check(precisionFull.subcell==1. && precisionFull.flowPitch==1. &&
          precisionFull.impact==1. && precisionFull.flowPan==1. &&
          precisionZero.subcell==0. && precisionZero.flowPitch==0.,
          "PRECISION_SLIDER_LIMITS");
    const auto oldNote=compare(baseline,topLeft,1.,nominal,defaultDynamics,fullSpatial,microFull);
    const auto zeroNote=compare(baseline,topLeft,1.,nominal,defaultDynamics,fullSpatial,
                                microFull,precisionZero);
    check(oldNote.level==zeroNote.level &&
          oldNote.leftLevel==zeroNote.leftLevel &&
          oldNote.microLevel[0]==zeroNote.microLevel[0] &&
          oldNote.microFrequency[0]==zeroNote.microFrequency[0] &&
          oldNote.microSpark[0]==zeroNote.microSpark[0] &&
          zeroNote.microSteer[0]==0.,
          "PRECISION_ZERO_RESTORES_0314");
    auto point=baseline;
    for(int channel=0;channel<3;++channel)
        point.rgb[static_cast<std::size_t>(3*(4*kGridW+4)+channel)]=14;
    const auto pointOff=compare(baseline,point,1.,nominal,defaultDynamics,
                                fullSpatial,microFull,precisionZero);
    const auto pointOn=compare(baseline,point,1.,nominal,defaultDynamics,
                               fullSpatial,microFull,precisionFull);
    check(pointOn.microLevel[0]>pointOff.microLevel[0] &&
          pointOff.microLevel[0]>0. && pointOn.microLevel[1]==0.,
          "PRECISION_TINY_DETAIL_ISOLATION");
    check(pointOn.microSpark[0]>pointOff.microSpark[0] &&
          pointOn.microSpark[0]<=1.,
          "PRECISION_CRISP_LOCAL_ATTACK");
    const auto fullQuiet=compare(baseline,baseline,5.,InputMix{2,2,2,2},
                                 Dynamics{0,0,1,1},fullSpatial,microFull,precisionFull);
    bool precisionSilent=fullQuiet.level==0. && fullQuiet.leftLevel==0. &&
                         fullQuiet.rightLevel==0.;
    for(int cell=0;cell<kLocalCount;++cell){
        const auto c=static_cast<std::size_t>(cell);
        precisionSilent=precisionSilent && fullQuiet.microLevel[c]==0. &&
            fullQuiet.microSpark[c]==0. && fullQuiet.microSteer[c]==0.;
    }
    check(precisionSilent,"PRECISION_STATIC_SILENT_AT_MAXIMUM");
    const auto disabledInputs=compare(baseline,topLeft,1.,muted,defaultDynamics,
                                      fullSpatial,microFull,precisionFull);
    bool precisionMuted=disabledInputs.level==0.;
    for(int cell=0;cell<kLocalCount;++cell)
        precisionMuted=precisionMuted &&
            disabledInputs.microLevel[static_cast<std::size_t>(cell)]==0. &&
            disabledInputs.microSpark[static_cast<std::size_t>(cell)]==0.;
    check(precisionMuted,"PRECISION_ALL_INPUT_CHANNELS_MUTED");
    // Synthetic right/left moving texture tests the *sign* of the recovered
    // motion, not merely the presence of temporal RGB differences.
    auto filledSquare=[&](int x0,int y0){
        auto s=baseline;
        for(int y=y0;y<y0+4;++y)for(int x=x0;x<x0+4;++x){
            const auto k=static_cast<std::size_t>(3*(y*kGridW+x));
            s.rgb[k]=s.rgb[k+1]=s.rgb[k+2]=255;
        }
        return s;
    };
    const auto movingRight=compare(filledSquare(13,10),filledSquare(14,10),
        1.,nominal,defaultDynamics,fullSpatial,microFull,precisionFull);
    const auto movingLeft=compare(filledSquare(15,10),filledSquare(14,10),
        1.,nominal,defaultDynamics,fullSpatial,microFull,precisionFull);
    constexpr int kProbeCell=kLocalCols+2;
    check(movingRight.microFlowX[kProbeCell]>.4 &&
          movingLeft.microFlowX[kProbeCell]<-.4 &&
          movingRight.microSteer[kProbeCell]>0. &&
          movingLeft.microSteer[kProbeCell]<0.,
          "PRECISION_SIGNED_LOCAL_OPTICAL_FLOW");
    check(movingRight.microFrequency[kProbeCell]>
          movingLeft.microFrequency[kProbeCell] &&
          movingRight.microLevel[kProbeCell]>0. &&
          movingLeft.microLevel[kProbeCell]>0.,
          "PRECISION_DIRECTIONAL_PITCH_DIFFERENCE");
    const auto noSteer=compare(filledSquare(13,10),filledSquare(14,10),
        1.,nominal,defaultDynamics,fullSpatial,microFull,Precision{1,1,1,0});
    check(noSteer.microSteer[kProbeCell]==0. &&
          noSteer.microFlowX[kProbeCell]>0.,
          "PRECISION_STEREO_INDEPENDENT_DIAL");
    const auto noFlow=compare(filledSquare(13,10),filledSquare(14,10),
        1.,nominal,defaultDynamics,fullSpatial,microFull,Precision{1,0,1,0});
    check(noFlow.microFlowX[kProbeCell]==0. &&
          noFlow.microFrequency[kProbeCell]!=movingRight.microFrequency[kProbeCell],
          "PRECISION_MOTION_PITCH_INDEPENDENT_DIAL");
    const auto noSplit=compare(baseline,topLeft,1.,nominal,defaultDynamics,
        Spatial{1,0,1,1},microFull,precisionFull);
    check(noSplit.microMix==0. && noSplit.microLevel[0]==0. &&
          noSplit.microSteer[0]==0.,
          "PRECISION_REQUIRES_LOCAL_VOICES");
    Tracker precisionTracker;
    check(precisionTracker.advance(baseline,1.,nominal,defaultDynamics,
          fullSpatial,microFull,precisionFull).microSpark[0]==0.,
          "PRECISION_FIRST_FRAME_SILENT");
    const auto precisionHit=precisionTracker.advance(topLeft,1.,nominal,
        defaultDynamics,fullSpatial,microFull,precisionFull);
    const auto precisionStill=precisionTracker.advance(topLeft,1.,nominal,
        defaultDynamics,fullSpatial,microFull,precisionFull);
    check(precisionHit.microSpark[0]>0. && precisionStill.microSpark[0]==0. &&
          precisionStill.microLevel[0]==0.,
          "PRECISION_REAL_TRANSIENT_THEN_STRICT_SILENCE");
    const auto precisionExtreme=compare(sigBlack,sigWhite,5.,InputMix{2,2,2,2},
        Dynamics{0,0,1,1},fullSpatial,microFull,precisionFull);
    bool precisionBounded=true;
    for(int cell=0;cell<kLocalCount;++cell){
        const auto c=static_cast<std::size_t>(cell);
        precisionBounded=precisionBounded &&
            std::isfinite(precisionExtreme.microLevel[c]) && precisionExtreme.microLevel[c]>=0. &&
            precisionExtreme.microLevel[c]<=.06 &&
            std::isfinite(precisionExtreme.microFrequency[c]) && precisionExtreme.microFrequency[c]>=80. &&
            precisionExtreme.microFrequency[c]<=1600. &&
            std::isfinite(precisionExtreme.microSpark[c]) && precisionExtreme.microSpark[c]>=0. &&
            precisionExtreme.microSpark[c]<=1. &&
            std::isfinite(precisionExtreme.microSteer[c]) &&
            std::fabs(precisionExtreme.microSteer[c])<=1.;
    }
    check(precisionBounded,"PRECISION_FINITE_LEVELS_FREQS_STEER");
    // Exhaustive 144-bin routing: all fine localities must excite only
    // their own coarse tile. The analyser has no cross-tile voice aliasing.
    bool route144=true;
    for(int sy=0;sy<kDetailRows;++sy)for(int sx=0;sx<kDetailCols;++sx){
        auto onePixel=baseline;
        const int x=sx*kDetailW+1,y=sy*kDetailH+1;
        const auto k=static_cast<std::size_t>(3*(y*kGridW+x));
        onePixel.rgb[k]=onePixel.rgb[k+1]=onePixel.rgb[k+2]=24;
        const auto routed=compare(baseline,onePixel,1.,nominal,defaultDynamics,
            fullSpatial,microFull,precisionFull);
        const int intended=(y/(kGridH/kLocalRows))*kLocalCols+
            x/(kGridW/kLocalCols);
        for(int cell=0;cell<kLocalCount;++cell)
            route144=route144 && (cell==intended?
                routed.microLevel[static_cast<std::size_t>(cell)]>0.:
                routed.microLevel[static_cast<std::size_t>(cell)]==0.);
    }
    check(route144,"PRECISION_EXHAUSTIVE_144_TO_24_ISOLATION");
    const auto moveDown=compare(filledSquare(13,10),filledSquare(13,11),
        1.,nominal,defaultDynamics,fullSpatial,microFull,precisionFull);
    const auto moveUp=compare(filledSquare(13,12),filledSquare(13,11),
        1.,nominal,defaultDynamics,fullSpatial,microFull,precisionFull);
    check(moveDown.microFlowY[kProbeCell]>.3 &&
          moveUp.microFlowY[kProbeCell]<-.3 &&
          moveDown.microFrequency[kProbeCell]>moveUp.microFrequency[kProbeCell],
          "PRECISION_SIGNED_VERTICAL_MOTION_AND_PITCH");
    const auto contourOnly=compare(baseline,topLeft,1.,onlyEdges,defaultDynamics,
        fullSpatial,microFull,precisionFull);
    check(contourOnly.microLevel[0]>0. && contourOnly.microSpark[0]>0.,
          "PRECISION_EDGE_ONLY_INPUT_LOCALISED");
    ok=visual_sound_effects_tests::run(out) && ok;
    ok=visual_sound_cuts_tests::run(out) && ok;
    ok=visual_sound_clean_tests::run(out) && ok;
    return ok;
}
} // namespace visual_sonification_tests
