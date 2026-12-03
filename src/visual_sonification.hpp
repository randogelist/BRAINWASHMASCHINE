#pragma once
// Optional image-delta sonification. Pure scene analysis is independent of
// renderer, GPU, QFT state, prerender scheduling, and native audio output.
// UI observes only frames that were actually presented. Sound never affects
// render jobs, source images, cache identities or playback timestamps.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <thread>
#include <vector>
#include "visual_sound_effects.hpp"
#include "visual_sound_cuts.hpp"
#include "visual_sound_clean.hpp"
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

namespace visual_sonification {
// Multiple sample sites capture motion in narrow QFT transition regions.
constexpr int kGridW=48;
constexpr int kGridH=27;
constexpr int kGridSize=kGridW*kGridH;
// 8 x 3 local motion cells (6 x 9 signature samples per cell).
// These describe changes in the presented image; no rendered pixels or
// temporal playback state are modified by spatial sonification.
constexpr int kLocalCols=8,kLocalRows=3,kLocalCount=kLocalCols*kLocalRows;
constexpr int kSamplesPerCell=(kGridW/kLocalCols)*(kGridH/kLocalRows);
// The fine-grained acoustic detector partitions every 6x9 voice region
// into six 3x3 subcells (16 x 9 = 144 image-localized analysis bins).
// Only 24 native audio voices remain; no new render or device thread.
constexpr int kDetailW=3,kDetailH=3;
constexpr int kDetailCols=kGridW/kDetailW,kDetailRows=kGridH/kDetailH;
constexpr int kDetailCount=kDetailCols*kDetailRows;
constexpr int kDetailSamples=kDetailW*kDetailH;
static_assert(kGridW%kDetailW==0 && kGridH%kDetailH==0);
static_assert((kGridW/kLocalCols)%kDetailW==0 && (kGridH/kLocalRows)%kDetailH==0);
static_assert(kGridW%kLocalCols==0 && kGridH%kLocalRows==0);

struct Signature {
    std::array<std::uint8_t,kGridSize*3> rgb{};
    bool valid=false;
    double aspect=1.;
};
// Unit-interval native UI dials, with nominal values matching v0.3.9.
inline double sensitivityGain(double unit) noexcept {
    return std::pow(5.,2.*(std::clamp(unit,0.,1.)-.5)); // 0.2..5, neutral=1
}
inline double pitchMultiplier(double unit) noexcept {
    return std::exp2(2.*(std::clamp(unit,0.,1.)-.5)); // 0.5..2, neutral=1
}
inline double decayRate(double unit) noexcept {
    return 4.6-4.*std::clamp(unit,0.,1.); // 4.6..0.6, nominal=1.6
}
// Input mixer for the four independent visual channels. Default operation
// is the same RGB frame-difference calculation as v0.3.10. All weights are
// nonnegative and bounded, and no baseline is synthesized by a slider edit.
struct InputMix {
    double rgb=1.,luminance=0.,chroma=0.,edges=0.;
};
inline InputMix inputMix(const std::array<float,4>& sliders) noexcept {
    return {2.*std::clamp(double(sliders[0]),0.,1.),
            2.*std::clamp(double(sliders[1]),0.,1.),
            2.*std::clamp(double(sliders[2]),0.,1.),
            2.*std::clamp(double(sliders[3]),0.,1.)};
}
// Dynamics shaping acts on actual frame-to-frame differences only. Defaults
// keep v0.3.11 exactly: no attack accent or pitch kick, identity gate/curve.
// No temporal interpolation or new synthesized motion is introduced.
struct Dynamics {
    double gate=.5;     // More = higher input dead zone (absolute energy gate).
    double snap=.5;     // More = steeper loudness response to scene movement.
    double attack=0.;   // More = accent newly rising activity, duck steady motion.
    double pitchKick=0.;// More = pitch rise on a new positive motion onset.
};
inline Dynamics dynamicsInput(const std::array<float,4>& sliders) noexcept {
    return {std::clamp(double(sliders[0]),0.,1.),
            std::clamp(double(sliders[1]),0.,1.),
            std::clamp(double(sliders[2]),0.,1.),
            std::clamp(double(sliders[3]),0.,1.)};
}
inline double gateMultiplier(double u) noexcept {
    return std::pow(16.,2.*(std::clamp(u,0.,1.)-.5)); // 1/16 ... 16, neutral=1
}
inline double snapPower(double u) noexcept {
    return std::exp2(4.*(std::clamp(u,0.,1.)-.5)); // 0.25 ... 4, neutral=1
}
struct Spatial {
    double focus=0.;      // 0=global RMS, 1=emphasize the strongest local motion cell
    double width=0.;      // Independent L/R motion voices, not only global pan
    double heightPitch=0.;// Motion position in Y mapped to independent voice pitch
    double hits=0.;       // Local rising-activity transient accents
};
inline Spatial spatialInput(const std::array<float,4>& sliders) noexcept {
    return {std::clamp(double(sliders[0]),0.,1.),
            std::clamp(double(sliders[1]),0.,1.),
            std::clamp(double(sliders[2]),0.,1.),
            std::clamp(double(sliders[3]),0.,1.)};
}
// Microscale: 24 independent image-localized, pitched audio voices.
// Each voice has one 8x3 cell of evidence from the already presented image.
// No additional rendering, no GPU readback and no new timing clock.
struct Micro {
    double voices=0.;      // 0 restores v0.3.13 exactly, 1 uses local polyphony
    double contrast=0.;    // Thin motion regions become relatively sharper
    double spark=0.;       // Moving contour accents; still contours stay silent
    double spread=0.;      // Local y/x distinguishable as independent notes
};
inline Micro microInput(const std::array<float,4>& sliders) noexcept {
    return {std::clamp(double(sliders[0]),0.,1.),
            std::clamp(double(sliders[1]),0.,1.),
            std::clamp(double(sliders[2]),0.,1.),
            std::clamp(double(sliders[3]),0.,1.)};
}
// Precision adds 144 3x3 change detectors and a regularized 2D motion
// estimate to the existing 24 voices. With all dials zero, the complete
// v0.3.14 rendering and sound-to-image mapping is unchanged.
struct Precision {
    double subcell=0.;  // resolve a moving detail narrower than one voice tile
    double flowPitch=0.; // signed estimated local image velocity -> pitch bend
    double impact=0.;    // high-frequency local motion onset -> transient
    double flowPan=0.;   // motion direction steers the localized stereo image
};
inline Precision precisionInput(const std::array<float,4>& sliders) noexcept {
    return {std::clamp(double(sliders[0]),0.,1.),
            std::clamp(double(sliders[1]),0.,1.),
            std::clamp(double(sliders[2]),0.,1.),
            std::clamp(double(sliders[3]),0.,1.)};
}
// Equal-power stereo routing of one of the 24 localized motion cells.
inline double microPanForCell(int cell,double width) noexcept {
    if(cell<0 || cell>=kLocalCount)return 0.;
    const double x=2.*(double(cell%kLocalCols)+.5)/kLocalCols-1.;
    return std::clamp(x*std::clamp(width,0.,1.),-.95,.95);
}
struct Note {
    double activity=0.;
    double level=0.;
    double frequency=220.;
    double pan=0.;
    double brightness=.5;
    double rms=0.; // Relative RGB RMS, before hearing-response compression.
    // Optional independent local stereo voices. Disabled at Spatial.width=0.
    double leftActivity=0.,rightActivity=0.;
    double leftLevel=0.,rightLevel=0.;
    double leftFrequency=220.,rightFrequency=220.;
    double spatialWidth=0.;
    double microMix=0.;
    std::array<double,kLocalCount> microActivity{},microLevel{},microFrequency{},microSpark{};
    std::array<double,kLocalCount> microFlowX{},microFlowY{},microSteer{};
};
inline Signature capture(const std::vector<std::uint32_t>& pixels,int w,int h) {
    Signature result;
    if(w<=0 || h<=0 || static_cast<std::size_t>(w)>pixels.size()/static_cast<std::size_t>(h))return result;
    result.aspect=double(w)/double(h);
    for(int y=0;y<kGridH;++y){
        const int sy=std::min(h-1,int((std::int64_t(2*y+1)*h)/(2*kGridH)));
        for(int x=0;x<kGridW;++x){
            const int sx=std::min(w-1,int((std::int64_t(2*x+1)*w)/(2*kGridW)));
            const auto px=pixels[static_cast<std::size_t>(sy)*w+sx];
            const std::size_t i=3*static_cast<std::size_t>(y*kGridW+x);
            result.rgb[i]=static_cast<std::uint8_t>(px&255u);
            result.rgb[i+1]=static_cast<std::uint8_t>((px>>8)&255u);
            result.rgb[i+2]=static_cast<std::uint8_t>((px>>16)&255u);
        }
    }
    result.valid=true;
    return result;
}
inline Note compare(const Signature& previous,const Signature& next,double sensitivity=1.,
                    const InputMix& input=InputMix{},const Dynamics& dynamics=Dynamics{},
                    const Spatial& spatial=Spatial{},const Micro& micro=Micro{},
                    const Precision& precision=Precision{}) {
    Note note;
    if(!previous.valid || !next.valid || std::fabs(previous.aspect-next.aspect)>0.035)return note;
    double sumSquares=0., luminanceSquares=0.,chromaSquares=0.,edgeSquares=0.;
    double sumWeights=0., sumPosition=0., red=0.,green=0.,blue=0.,brightness=0.;
    int edgePairs=0;
    const bool microEnabled=(micro.voices>0. && spatial.width>0.);
    const bool precisionEnabled=microEnabled &&
        (precision.subcell>0. || precision.flowPitch>0. ||
         precision.impact>0. || precision.flowPan>0.);
    const bool localEnabled=(spatial.focus>0. || spatial.width>0. || microEnabled);
    std::array<double,kLocalCount> cellEnergy{},cellContour{};
    std::array<double,kLocalCount> localRGB{},localLuma{},localChroma{},localEdges{};
    std::array<int,kLocalCount> localEdgePairs{};
    // Spatially finer input evidence; each subcell is exactly nine image
    // signature samples. Muted visual channels cannot excite these bins.
    std::array<double,kDetailCount> subcellEnergy{};
    for(int i=0;i<kGridSize;++i){
        const std::size_t k=static_cast<std::size_t>(3*i);
        const double dr=double(next.rgb[k])-previous.rgb[k];
        const double dg=double(next.rgb[k+1])-previous.rgb[k+1];
        const double db=double(next.rgb[k+2])-previous.rgb[k+2];
        const double d2=dr*dr+dg*dg+db*db;
        const double weight=std::sqrt(d2);
        sumSquares+=d2;
        const int localId=localEnabled?
            ((i/kGridW)/(kGridH/kLocalRows))*kLocalCols+
            ((i%kGridW)/(kGridW/kLocalCols)):0;
        const int detailId=precisionEnabled?
            ((i/kGridW)/kDetailH)*kDetailCols+(i%kGridW)/kDetailW:0;
        if(precisionEnabled && input.rgb>0.)
            subcellEnergy[static_cast<std::size_t>(detailId)]+=
                std::clamp(input.rgb,0.,2.)*d2/3.;
        if(localEnabled && input.rgb>0.)localRGB[static_cast<std::size_t>(localId)]+=d2;
        // Brightness isolates common-channel variation. Chroma isolates
        // opponent-channel variation. All channels compare *two images*;
        // a static high-contrast image always produces exact silence.
        if(input.luminance>0.){
            const double dy=.2126*dr+.7152*dg+.0722*db;
            luminanceSquares+=dy*dy;
            if(localEnabled)localLuma[static_cast<std::size_t>(localId)]+=dy*dy;
            if(precisionEnabled)subcellEnergy[static_cast<std::size_t>(detailId)]+=
                std::clamp(input.luminance,0.,2.)*dy*dy;
        }
        if(input.chroma>0.){
            const double rg=dr-dg,gb=dg-db,br=db-dr;
            const double chromaEnergy=(rg*rg+gb*gb+br*br)/6.;
            chromaSquares+=chromaEnergy;
            if(localEnabled)localChroma[static_cast<std::size_t>(localId)]+=chromaEnergy;
            if(precisionEnabled)subcellEnergy[static_cast<std::size_t>(detailId)]+=
                std::clamp(input.chroma,0.,2.)*chromaEnergy;
        }
        if(input.edges>0. || (microEnabled && micro.spark>0.)){
            // Temporal change of spatial gradients, not static edge density.
            // Horizontal and vertical neighbors yield an input that reacts
            // to evolving contours but not uniform-frame brightness shifts.
            const int x=i%kGridW,y=i/kGridW;
            if(x){
                const std::size_t j=k-3;
                const double nr=double(next.rgb[j])-previous.rgb[j];
                const double ng=double(next.rgb[j+1])-previous.rgb[j+1];
                const double nb=double(next.rgb[j+2])-previous.rgb[j+2];
                const double edgeEnergy=(dr-nr)*(dr-nr)+(dg-ng)*(dg-ng)+(db-nb)*(db-nb);
                edgeSquares+=edgeEnergy;
                ++edgePairs;
                if(precisionEnabled && input.edges>0.)
                    subcellEnergy[static_cast<std::size_t>(detailId)]+=
                        std::clamp(input.edges,0.,2.)*edgeEnergy/3.;
                if(localEnabled){
                    localEdges[static_cast<std::size_t>(localId)]+=edgeEnergy;
                    ++localEdgePairs[static_cast<std::size_t>(localId)];
                    // A moving contour belongs to BOTH adjacent local cells;
                    // without this, a uniform tile has no visible onset in
                    // its own cell when its border falls exactly on the grid.
                    if(microEnabled && x%(kGridW/kLocalCols)==0){
                        const auto neighbor=static_cast<std::size_t>(localId-1);
                        localEdges[neighbor]+=edgeEnergy;
                        ++localEdgePairs[neighbor];
                    }
                }
            }
            if(y){
                const std::size_t j=k-3*kGridW;
                const double nr=double(next.rgb[j])-previous.rgb[j];
                const double ng=double(next.rgb[j+1])-previous.rgb[j+1];
                const double nb=double(next.rgb[j+2])-previous.rgb[j+2];
                const double edgeEnergy=(dr-nr)*(dr-nr)+(dg-ng)*(dg-ng)+(db-nb)*(db-nb);
                edgeSquares+=edgeEnergy;
                ++edgePairs;
                if(precisionEnabled && input.edges>0.)
                    subcellEnergy[static_cast<std::size_t>(detailId)]+=
                        std::clamp(input.edges,0.,2.)*edgeEnergy/3.;
                if(localEnabled){
                    localEdges[static_cast<std::size_t>(localId)]+=edgeEnergy;
                    ++localEdgePairs[static_cast<std::size_t>(localId)];
                    if(microEnabled && y%(kGridH/kLocalRows)==0){
                        const auto neighbor=static_cast<std::size_t>(localId-kLocalCols);
                        localEdges[neighbor]+=edgeEnergy;
                        ++localEdgePairs[neighbor];
                    }
                }
            }
        }
        sumWeights+=weight;
        sumPosition+=weight*((double(i%kGridW)+.5)/kGridW);
        red+=weight*next.rgb[k];green+=weight*next.rgb[k+1];blue+=weight*next.rgb[k+2];
        brightness+=weight*(next.rgb[k]+next.rgb[k+1]+next.rgb[k+2]);
    }
    // Flow estimates use the symmetric average of old/new luminance
    // gradients and temporal luminance difference (regularized Lucas-Kanade).
    // The ridge prevents a flat cell or one-dimensional edge from producing
    // infinite/unreliable motion. The confidence suppresses flat-field noise.
    if(precisionEnabled && (precision.flowPitch>0. || precision.flowPan>0.)){
        std::array<double,kLocalCount> xx{},xy{},yy{},xt{},yt{};
        const auto lum=[](const Signature& s,int x,int y){
            const std::size_t k=3*static_cast<std::size_t>(y*kGridW+x);
            return .2126*s.rgb[k]+.7152*s.rgb[k+1]+.0722*s.rgb[k+2];
        };
        for(int y=1;y+1<kGridH;++y)for(int x=1;x+1<kGridW;++x){
            const std::size_t c=static_cast<std::size_t>(
                (y/(kGridH/kLocalRows))*kLocalCols+x/(kGridW/kLocalCols));
            const double dx=.25*(lum(previous,x+1,y)-lum(previous,x-1,y)+
                                  lum(next,x+1,y)-lum(next,x-1,y));
            const double dy=.25*(lum(previous,x,y+1)-lum(previous,x,y-1)+
                                  lum(next,x,y+1)-lum(next,x,y-1));
            const double dt=lum(next,x,y)-lum(previous,x,y);
            xx[c]+=dx*dx;xy[c]+=dx*dy;yy[c]+=dy*dy;
            xt[c]+=dx*dt;yt[c]+=dy*dt;
        }
        for(int cell=0;cell<kLocalCount;++cell){
            const auto c=static_cast<std::size_t>(cell);
            const double texture=xx[c]+yy[c];
            const double ridge=250.+.04*texture;
            const double a=xx[c]+ridge,d=yy[c]+ridge;
            const double determinant=a*d-xy[c]*xy[c];
            const double confidence=texture/(texture+5000.);
            if(determinant>0.){
                const double vx=(xy[c]*yt[c]-d*xt[c])/determinant;
                const double vy=(xy[c]*xt[c]-a*yt[c])/determinant;
                note.microFlowX[c]=std::clamp(vx/1.5,-1.,1.)*confidence;
                note.microFlowY[c]=std::clamp(vy/1.5,-1.,1.)*confidence;
                note.microSteer[c]=std::clamp(precision.flowPan,0.,1.)*note.microFlowX[c];
            }
        }
    }
    const double rms=std::sqrt(sumSquares/(3.*kGridSize*255.*255.));
    // The RGB-only defaults preserve the original level *exactly*.
    // Independent input gains are additive energies; all zero => silence.
    // Input energy is never normalized by the current frame, so static
    // regions and small perturbations cannot be spuriously amplified.
    const double mixedRms=std::sqrt((
        std::clamp(input.rgb,0.,2.)*sumSquares/(3.*kGridSize) +
        std::clamp(input.luminance,0.,2.)*luminanceSquares/kGridSize +
        std::clamp(input.chroma,0.,2.)*chromaSquares/kGridSize +
        (edgePairs?std::clamp(input.edges,0.,2.)*edgeSquares/(3.*edgePairs):0.)
    )/(255.*255.));
    // Locality is computed from independent cells, without replacing the
    // global RMS baseline. Uniform movement remains equally audible.
    double effectiveRms=mixedRms;
    double leftRms=0.,rightRms=0.,leftHeight=.5,rightHeight=.5;
    if(localEnabled){
        double maxCell=0.,leftE=0.,rightE=0.;
        double leftPeak=-1.,rightPeak=-1.;
        for(int cell=0;cell<kLocalCount;++cell){
            const std::size_t c=static_cast<std::size_t>(cell);
            const double energy=(
                std::clamp(input.rgb,0.,2.)*localRGB[c]/(3.*kSamplesPerCell) +
                std::clamp(input.luminance,0.,2.)*localLuma[c]/kSamplesPerCell +
                std::clamp(input.chroma,0.,2.)*localChroma[c]/kSamplesPerCell +
                (localEdgePairs[c]?std::clamp(input.edges,0.,2.)*localEdges[c]/
                  (3.*localEdgePairs[c]):0.));
            cellEnergy[c]=energy;
            if(localEdgePairs[c])cellContour[c]=std::sqrt(localEdges[c]/(3.*localEdgePairs[c]))/255.;
            maxCell=std::max(maxCell,energy);
            if(cell%kLocalCols < kLocalCols/2){
                leftE+=energy;
                if(energy>leftPeak){
                    leftPeak=energy;
                    leftHeight=(double(cell/kLocalCols)+.5)/kLocalRows;
                }
            }else{
                rightE+=energy;
                if(energy>rightPeak){
                    rightPeak=energy;
                    rightHeight=(double(cell/kLocalCols)+.5)/kLocalRows;
                }
            }
        }
        const double peak=std::sqrt(maxCell)/255.;
        const double focus=std::clamp(spatial.focus,0.,1.);
        effectiveRms=std::max(mixedRms,(1.-focus)*mixedRms+focus*.8*peak);
        leftRms=std::sqrt(leftE/(kLocalCount/2))/255.;
        rightRms=std::sqrt(rightE/(kLocalCount/2))/255.;
    }
    note.rms=rms;
    const double safeSensitivity=std::clamp(sensitivity,.2,5.);
    const double gate=.0006*gateMultiplier(dynamics.gate)/std::sqrt(safeSensitivity);
    const double span=.065/safeSensitivity;
    const double exponent=snapPower(dynamics.snap);
    const auto activityFromRms=[&](double motion){
        const double activity=std::clamp((motion-gate)/span,0.,1.);
        return exponent==1.?activity:std::pow(activity,exponent);
    };
    note.activity=activityFromRms(effectiveRms);
    note.level=.28*std::pow(note.activity,.65);
    if(spatial.width>0.){
        const double width=std::clamp(spatial.width,0.,1.);
        note.spatialWidth=width;
        note.leftActivity=activityFromRms(leftRms);
        note.rightActivity=activityFromRms(rightRms);
        // Left and right can sound independently, even when each local
        // movement is too small to exceed the global-image hearing gate.
        note.leftLevel=.15*width*std::pow(note.leftActivity,.65);
        note.rightLevel=.15*width*std::pow(note.rightActivity,.65);
    }
    if(localEnabled){
        if(microEnabled)
            note.microMix=std::clamp(micro.voices,0.,1.)*std::clamp(spatial.width,0.,1.);
        const double contrastExp=.65+2.*std::clamp(micro.contrast,0.,1.);
        const double microGain=.20*note.microMix/std::sqrt(double(kLocalCount)/2.);
        for(int cell=0;cell<kLocalCount;++cell){
            const std::size_t c=static_cast<std::size_t>(cell);
            const double tileMotion=std::sqrt(cellEnergy[c])/255.;
            const double activity=activityFromRms(tileMotion);
            // Maintain the unmodified local history for physical onsets;
            // a slider movement cannot fabricate an image acceleration.
            note.microActivity[c]=activity;
            if(microEnabled){
                double fineMotion=tileMotion;
                if(precisionEnabled && precision.subcell>0.){
                    double strongest=0.;
                    const int bx=(cell%kLocalCols)*(kGridW/kLocalCols)/kDetailW;
                    const int by=(cell/kLocalCols)*(kGridH/kLocalRows)/kDetailH;
                    for(int sy=0;sy<(kGridH/kLocalRows)/kDetailH;++sy)
                    for(int sx=0;sx<(kGridW/kLocalCols)/kDetailW;++sx){
                        const std::size_t sub=static_cast<std::size_t>(
                            (by+sy)*kDetailCols+bx+sx);
                        strongest=std::max(strongest,subcellEnergy[sub]);
                    }
                    const double peakMotion=std::sqrt(strongest/kDetailSamples)/255.;
                    // A feature smaller than one 6x9 voice tile becomes audible
                    // without increasing a uniformly moving tile's level.
                    fineMotion=std::max(tileMotion,
                        (1.-precision.subcell)*tileMotion+
                        precision.subcell*.70*peakMotion);
                }
                const double detailedActivity=activityFromRms(fineMotion);
                note.microLevel[c]=microGain*std::pow(detailedActivity,contrastExp);
                // Added local impulsiveness uses genuine changing pixels and
                // the existing onset tracker; static contours never excite it.
                const double spectralEdge=std::clamp(4.*cellContour[c],0.,1.);
                const double click=precisionEnabled?
                    precision.impact*std::pow(detailedActivity,.8)*
                    (.35+.65*spectralEdge):0.;
                note.microSpark[c]=std::clamp(
                    std::clamp(micro.spark,0.,1.)*spectralEdge*std::pow(activity,.7)
                    +click,0.,1.);
            }
        }
    }
    if(sumWeights>1e-9){
        note.pan=std::clamp(2.*sumPosition/sumWeights-1.,-.85,.85);
        note.brightness=std::clamp(brightness/(765.*sumWeights),0.,1.);
        const double total=std::max(1.,red+green+blue);
        const double chroma=std::clamp((blue+.55*green)/total,0.,1.);
        const double shade=.55*chroma+.45*note.brightness;
        static constexpr int kMinorPentatonic[]{0,3,5,7,10,12,15,17};
        const auto step=std::min(7,int(shade*8.));
        note.frequency=146.83238396*std::pow(2.,kMinorPentatonic[step]/12.);
    }
    if(note.spatialWidth>0.){
        const double pitchHeight=std::clamp(spatial.heightPitch,0.,1.);
        note.leftFrequency=std::clamp(note.frequency*
            std::exp2(pitchHeight*(1.-2.*leftHeight)),80.,1600.);
        note.rightFrequency=std::clamp(note.frequency*
            std::exp2(pitchHeight*(1.-2.*rightHeight)),80.,1600.);
    }
    if(microEnabled){
        const double spread=std::clamp(micro.spread,0.,1.);
        const double vertical=spread*(.25+.5*std::clamp(spatial.heightPitch,0.,1.));
        for(int cell=0;cell<kLocalCount;++cell){
            const int row=cell/kLocalCols,col=cell%kLocalCols;
            const double y=1.-2.*(double(row)+.5)/kLocalRows;
            const double x=2.*(double(col)+.5)/kLocalCols-1.;
            const auto c=static_cast<std::size_t>(cell);
            const double chirp=precisionEnabled?precision.flowPitch*
                (.60*note.microFlowX[c]+.85*note.microFlowY[c]):0.;
            note.microFrequency[c]=std::clamp(note.frequency*
                std::exp2(vertical*y+spread*.22*x+chirp),80.,1600.);
        }
    }
    return note;
}
class Tracker {
    Signature previous_{};
    double previousActivity_=0.; // only previously PRESENTED frames affect the accent
    double previousLocalLeft_=0.,previousLocalRight_=0.;
    std::array<double,kLocalCount> previousMicro_{};
public:
    void reset(){previous_={};previousActivity_=0.;previousLocalLeft_=previousLocalRight_=0.;previousMicro_.fill(0.);}
    bool hasBaseline() const {return previous_.valid;}
    Note advance(const Signature& s,double sensitivity=1.,const InputMix& input=InputMix{},
                 const Dynamics& dynamics=Dynamics{},const Spatial& spatial=Spatial{},
                 const Micro& micro=Micro{},const Precision& precision=Precision{}){
        Note note=compare(previous_,s,sensitivity,input,dynamics,spatial,micro,precision);
        // The onset is positive temporal acceleration of IMAGE motion, not
        // static edges or the elapsed-wall-clock duration. A still frame
        // always has exactly zero audio output, regardless of controls.
        const double onset=std::clamp(note.activity-previousActivity_,0.,1.);
        if(note.activity>0.){
            const double attack=std::clamp(dynamics.attack,0.,1.);
            if(attack>0.){
                const double gate=1.-.88*attack*(1.-onset);
                note.level=std::clamp(note.level*gate*(1.+.7*attack*onset),0.,.28);
            }
            const double kick=std::clamp(dynamics.pitchKick,0.,1.);
            if(kick>0.)note.frequency=std::clamp(note.frequency*
                std::exp2(1.75*kick*onset),60.,1600.);
        }
        // Rapid activity onset within the left/right halves drives distinct
        // percussive attacks. Constant activity is deliberately softer.
        if(note.spatialWidth>0. && spatial.hits>0.){
            const double strength=std::clamp(spatial.hits,0.,1.);
            const double onsetL=std::clamp(note.leftActivity-previousLocalLeft_,0.,1.);
            const double onsetR=std::clamp(note.rightActivity-previousLocalRight_,0.,1.);
            note.leftLevel=std::clamp(note.leftLevel*(1.-.65*strength+1.5*strength*onsetL),0.,.20);
            note.rightLevel=std::clamp(note.rightLevel*(1.-.65*strength+1.5*strength*onsetR),0.,.20);
        }
        if(note.microMix>0.){
            for(int cell=0;cell<kLocalCount;++cell){
                const std::size_t c=static_cast<std::size_t>(cell);
                const double onset=std::clamp(note.microActivity[c]-previousMicro_[c],0.,1.);
                note.microSpark[c]*=onset;
            }
        }
        // Track the actual observed levels, even when the microlocal output
        // dial is zero: switching a dial never fabricates an onset.
        for(int cell=0;cell<kLocalCount;++cell)
            previousMicro_[static_cast<std::size_t>(cell)]=note.microActivity[static_cast<std::size_t>(cell)];
        previousLocalLeft_=note.leftActivity;
        previousLocalRight_=note.rightActivity;
        previousActivity_=note.activity;
        previous_=s;
        return note;
    }
};

// Stereo output is fully separate from the existing WASAPI loopback capture.
// Fixed-size bounded PCM buffers; no sound synthesis on the UI/render thread.
#ifdef _WIN32
class Output {
    static constexpr int kRate=48000,kSamples=960,kSlots=6;
    HWAVEOUT device_=nullptr;
    std::thread worker_;
    std::atomic<bool> stopping_{false};
    // Failure reported asynchronously; never claim output is healthy merely
    // because waveOutOpen succeeded and a thread launched.
    std::atomic<int> failure_{0};
    std::atomic<std::uint64_t> noteSerial_{0};
    std::atomic<float> level_{0},frequency_{220},pan_{0};
    std::atomic<float> localLevelL_{0},localLevelR_{0};
    std::atomic<float> localFrequencyL_{220},localFrequencyR_{220},localWidth_{0};
    std::array<std::atomic<float>,kLocalCount> microLevels_{},microFreqs_{},microSparks_{},microSteers_{};
    std::atomic<float> microMix_{0.f};
    // Application-local gain, independent of the OS mixer and audio capture.
    // 0% always mutes both the test sample and image-delta notes.
    std::atomic<float> volume_{1.f};
    // Audio-thread-only shaping; never affects a renderer, frame or cache key.
    std::atomic<float> pitch_{1.f},texture_{.5f},decay_{1.6f};
    std::array<std::atomic<float>,4> effects_{}; // UI -> existing audio thread only
    std::array<std::atomic<float>,4> cuts_{};    // independent sharper-cut DSP
    struct Buffer {
        std::array<std::int16_t,kSamples*2> pcm{};
        WAVEHDR hdr{};
        bool prepared=false,submitted=false;
    };
    void threadMain() noexcept {
        // Do not let a saturated CPU renderer starve WinMM audio replenishment.
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_HIGHEST);
        std::array<Buffer,kSlots> buffers{};
        double phase1=0.,phase2=0.,phase3=0.,frequency=220.,pan=0.,amplitude=0.,age=100.;
        double level=0.,targetFrequency=220.,targetPan=0.,gain=1.,timbre=.5;
        double baseFrequency=220.;
        double phaseL=0.,phaseR=0.,voiceL=0.,voiceR=0.,freqL=220.,freqR=220.;
        double localBaseL=0.,localBaseR=0.,localFreqL=220.,localFreqR=220.,localWidth=0.;
        double microMix=0.;
        StereoEffects dspFx; // 2 fixed heap rings; no per-sample allocation
        StereoCuts dspCuts; // fixed-state, no per-sample allocations
        StereoCleanOutput dspClean; // protective last-stage 48 kHz output conditioner
        std::array<double,kLocalCount> microBase{},microFrequency{},microSpark{},
            microEnv{},microPerc{},microPhase{},microPitch{},microPanL{},microPanR{},
            microTargetPanL{},microTargetPanR{};
        for(int i=0;i<kLocalCount;++i){
            microPitch[static_cast<std::size_t>(i)]=220.;
            microPhase[static_cast<std::size_t>(i)]=6.2831853071795864769*
                std::fmod(.6180339887498949*i,1.);
        }
        std::uint64_t seen=0;
        bool failed=false;
        for(auto& slot:buffers){
            slot.hdr.lpData=reinterpret_cast<LPSTR>(slot.pcm.data());
            slot.hdr.dwBufferLength=static_cast<DWORD>(slot.pcm.size()*sizeof(std::int16_t));
            if(waveOutPrepareHeader(device_,&slot.hdr,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){
                failure_.store(2,std::memory_order_release);failed=true;break;
            }
            slot.prepared=true;
        }
        while(!stopping_.load(std::memory_order_acquire)&&!failed){
            bool advanced=false;
            for(auto& slot:buffers){
                if(slot.submitted && !(slot.hdr.dwFlags&WHDR_DONE))continue;
                if(!slot.prepared)continue;
                const auto serial=noteSerial_.load(std::memory_order_acquire);
                if(serial!=seen){
                    seen=serial;age=0.;level=std::clamp(double(level_.load()),0.,.22);
                    baseFrequency=std::clamp(double(frequency_.load()),100.,1600.);
                    targetPan=std::clamp(double(pan_.load()),-.85,.85);
                    localBaseL=std::clamp(double(localLevelL_.load()),0.,.20);
                    localBaseR=std::clamp(double(localLevelR_.load()),0.,.20);
                    localFreqL=std::clamp(double(localFrequencyL_.load()),80.,1600.);
                    localFreqR=std::clamp(double(localFrequencyR_.load()),80.,1600.);
                    localWidth=std::clamp(double(localWidth_.load()),0.,1.);
                    microMix=std::clamp(double(microMix_.load()),0.,1.);
                    for(int i=0;i<kLocalCount;++i){
                        const std::size_t c=static_cast<std::size_t>(i);
                        microBase[c]=std::clamp(double(microLevels_[c].load()),0.,.06);
                        microFrequency[c]=std::clamp(double(microFreqs_[c].load()),80.,1600.);
                        microSpark[c]=std::clamp(double(microSparks_[c].load()),0.,1.);
                        // Preserve local image position; actual estimated
                        // horizontal motion supplies a bounded pan deflection.
                        const double pan=std::clamp(microPanForCell(i,localWidth)+
                            .40*std::clamp(double(microSteers_[c].load()),-1.,1.),-.95,.95);
                        microTargetPanL[c]=std::sqrt((1.-pan)*.5);
                        microTargetPanR[c]=std::sqrt((1.+pan)*.5);
                    }
                }
                const double targetGain=std::clamp(double(volume_.load(std::memory_order_relaxed)),0.,1.);
                const double shapePitch=std::clamp(double(pitch_.load(std::memory_order_relaxed)),.5,2.);
                const double shapeTexture=std::clamp(double(texture_.load(std::memory_order_relaxed)),0.,1.);
                const double shapeDecay=std::clamp(double(decay_.load(std::memory_order_relaxed)),.6,4.6);
                EffectsSettings fx{double(effects_[0].load(std::memory_order_relaxed)),
                    double(effects_[1].load(std::memory_order_relaxed)),
                    double(effects_[2].load(std::memory_order_relaxed)),
                    double(effects_[3].load(std::memory_order_relaxed))};
                CutSettings cuts{double(cuts_[0].load(std::memory_order_relaxed)),
                    double(cuts_[1].load(std::memory_order_relaxed)),
                    double(cuts_[2].load(std::memory_order_relaxed)),
                    double(cuts_[3].load(std::memory_order_relaxed))};
                // Pitch/texture/decay remain responsive during an active note.
                targetFrequency=std::clamp(baseFrequency*shapePitch,60.,1600.);
                bool microAudible=false;
                for(int i=0;i<kLocalCount;++i){
                    const auto c=static_cast<std::size_t>(i);
                    if(microEnv[c]>1e-6 || microPerc[c]>1e-6 ||
                       (age<7. && (microBase[c]>0. || microSpark[c]>0.))){
                        microAudible=true;break;
                    }
                }
                if(age>12. && amplitude<1e-6 && voiceL<1e-6 && voiceR<1e-6 && !microAudible) {
                    slot.pcm.fill(0);
                    age+=double(kSamples)/kRate;
                } else for(int i=0;i<kSamples;++i){
                    const double delta=1./kRate;
                    age+=delta;
                    const double target=level*std::exp(-age*shapeDecay);
                    const double targetL=localBaseL*std::exp(-age*(shapeDecay+1.4));
                    const double targetR=localBaseR*std::exp(-age*(shapeDecay+1.4));
                    gain+=(targetGain-gain)*.003; // smooth rapid slider movement without clicks
                    timbre+=(shapeTexture-timbre)*.002;
                    const double alpha=target>amplitude?.0008:.00014;
                    amplitude+=(target-amplitude)*alpha;
                    voiceL+=(targetL-voiceL)*(targetL>voiceL?.0013:.00022);
                    voiceR+=(targetR-voiceR)*(targetR>voiceR?.0013:.00022);
                    frequency+=(targetFrequency-frequency)*.00015;
                    pan+=(targetPan-pan)*.00018;
                    freqL+=(std::clamp(localFreqL*shapePitch,60.,1600.)-freqL)*.00018;
                    freqR+=(std::clamp(localFreqR*shapePitch,60.,1600.)-freqR)*.00018;
                    phaseL+=6.2831853071795864769*freqL/kRate;
                    phaseR+=6.2831853071795864769*freqR/kRate;
                    if(phaseL>6.2831853071795864769)phaseL-=6.2831853071795864769;
                    if(phaseR>6.2831853071795864769)phaseR-=6.2831853071795864769;
                    const double step=6.2831853071795864769*frequency/kRate;
                    phase1+=step;phase2+=step*1.4983070769;phase3+=step*2.002;
                    if(phase1>6.2831853071795864769)phase1-=6.2831853071795864769;
                    if(phase2>6.2831853071795864769)phase2-=6.2831853071795864769;
                    if(phase3>6.2831853071795864769)phase3-=6.2831853071795864769;
                    // Default texture=.5 reproduces the original triad exactly.
                    double microLeft=0.,microRight=0.;
                    if(microAudible){
                        // Compute common envelopes once per output sample;
                        // per-cell synthesis remains bounded at 24 voices.
                        const double cellDecay=std::exp(-age*(shapeDecay+1.4));
                        const double sparkDecay=std::exp(-24.*age);
                        for(int j=0;j<kLocalCount;++j){
                            const std::size_t c=static_cast<std::size_t>(j);
                            const double targetCell=microBase[c]*cellDecay;
                            microEnv[c]+=(targetCell-microEnv[c])*(targetCell>microEnv[c]?.004:.0003);
                            const double targetSpark=.046*microMix*microSpark[c]*sparkDecay;
                            microPerc[c]+=(targetSpark-microPerc[c])*(targetSpark>microPerc[c]?.016:.0012);
                            if(microEnv[c]<1e-7 && microPerc[c]<1e-7)continue;
                            const double targetPitch=std::clamp(microFrequency[c]*shapePitch,60.,1600.);
                            microPitch[c]+=(targetPitch-microPitch[c])*.0015;
                            microPhase[c]+=6.2831853071795864769*microPitch[c]/kRate;
                            if(microPhase[c]>6.2831853071795864769)
                                microPhase[c]-=6.2831853071795864769;
                            const double body=std::sin(microPhase[c]);
                            const double spark=microPerc[c]>1e-7?
                                microPerc[c]*std::sin(3.*microPhase[c]):0.;
                            const double voice=body*microEnv[c]+spark;
                            // Smooth directional motion to prevent a sudden
                            // per-frame pan change from becoming a digital click.
                            microPanL[c]+=(microTargetPanL[c]-microPanL[c])*.01;
                            microPanR[c]+=(microTargetPanR[c]-microPanR[c])*.01;
                            microLeft+=voice*microPanL[c];
                            microRight+=voice*microPanR[c];
                        }
                    }
                    const double signal=amplitude*((1.-.7*timbre)*std::sin(phase1)+
                        .5*timbre*std::sin(phase2)+.2*timbre*std::sin(phase3));
                    // Local voices are independent: e.g. motion left of the
                    // image produces a left-channel voice, not a panned mono mix.
                    const double core=1.-.4*localWidth;
                    const double soundL=core*signal*std::sqrt((1.-pan)*.5)+
                        .8*(1.-microMix)*voiceL*(.85*std::sin(phaseL)+.15*std::sin(2.*phaseL))+
                        microLeft;
                    const double soundR=core*signal*std::sqrt((1.+pan)*.5)+
                        .8*(1.-microMix)*voiceR*(.85*std::sin(phaseR)+.15*std::sin(2.*phaseR))+
                        microRight;
                    const auto processed=dspFx.process(soundL,soundR,fx);
                    const auto sharpened=dspCuts.process(processed[0],processed[1],cuts);
                    const auto clean=dspClean.process(gain*sharpened[0],gain*sharpened[1]);
                    slot.pcm[2*i]=static_cast<std::int16_t>(32700.*std::clamp(clean[0],-.98,.98));
                    slot.pcm[2*i+1]=static_cast<std::int16_t>(32700.*std::clamp(clean[1],-.98,.98));
                }
                if(waveOutWrite(device_,&slot.hdr,sizeof(WAVEHDR))!=MMSYSERR_NOERROR){
                    failure_.store(3,std::memory_order_release);failed=true;break;
                }
                slot.submitted=true;advanced=true;
            }
            if(!advanced&&!failed)Sleep(1);
        }
        waveOutReset(device_);
        for(auto& slot:buffers)if(slot.prepared)waveOutUnprepareHeader(device_,&slot.hdr,sizeof(WAVEHDR));
        waveOutClose(device_);
        // device_ is cleared by the UI only after the worker has joined.
    }
public:
    Output()=default;
    Output(const Output&)=delete;Output& operator=(const Output&)=delete;
    ~Output(){stop();}
    bool start(){
        if(device_)return failure_.load(std::memory_order_acquire)==0;
        if(worker_.joinable())stop();
        failure_.store(0,std::memory_order_release);
        WAVEFORMATEX format{};format.wFormatTag=WAVE_FORMAT_PCM;
        format.nChannels=2;format.nSamplesPerSec=kRate;
        format.wBitsPerSample=16;format.nBlockAlign=4;format.nAvgBytesPerSec=kRate*4;
        const MMRESULT opened=waveOutOpen(&device_,WAVE_MAPPER,&format,0,0,CALLBACK_NULL);
        if(opened!=MMSYSERR_NOERROR){
            failure_.store(1,std::memory_order_release);device_=nullptr;return false;
        }
        stopping_.store(false);
        try{worker_=std::thread([this]{threadMain();});}
        catch(...){failure_.store(4,std::memory_order_release);waveOutClose(device_);device_=nullptr;return false;}
        return true;
    }
    void setVolume(float v) noexcept {volume_.store(std::clamp(v,0.f,1.f),std::memory_order_release);}
    void setShape(float pitchUnit,float textureUnit,float tailUnit) noexcept {
        pitch_.store(float(pitchMultiplier(pitchUnit)),std::memory_order_relaxed);
        texture_.store(std::clamp(textureUnit,0.f,1.f),std::memory_order_relaxed);
        decay_.store(float(decayRate(tailUnit)),std::memory_order_release);
    }
    void setEffects(const std::array<float,4>& units) noexcept {
        for(int i=0;i<4;++i)
            effects_[static_cast<std::size_t>(i)].store(std::clamp(units[static_cast<std::size_t>(i)],0.f,1.f),
                std::memory_order_release);
    }
    void setCuts(const std::array<float,4>& units) noexcept {
        for(int i=0;i<4;++i)
            cuts_[static_cast<std::size_t>(i)].store(std::clamp(units[static_cast<std::size_t>(i)],0.f,1.f),
                std::memory_order_release);
    }
    void submit(const Note& n){
        level_.store(float(std::clamp(n.level,0.,.22)));
        frequency_.store(float(n.frequency));pan_.store(float(n.pan));
        localLevelL_.store(float(std::clamp(n.leftLevel,0.,.20)));
        localLevelR_.store(float(std::clamp(n.rightLevel,0.,.20)));
        localFrequencyL_.store(float(n.leftFrequency));
        localFrequencyR_.store(float(n.rightFrequency));
        localWidth_.store(float(n.spatialWidth));
        for(int i=0;i<kLocalCount;++i){
            const std::size_t c=static_cast<std::size_t>(i);
            microLevels_[c].store(float(n.microLevel[c]),std::memory_order_relaxed);
            microFreqs_[c].store(float(n.microFrequency[c]),std::memory_order_relaxed);
            microSparks_[c].store(float(n.microSpark[c]),std::memory_order_relaxed);
            microSteers_[c].store(float(n.microSteer[c]),std::memory_order_relaxed);
        }
        microMix_.store(float(n.microMix),std::memory_order_relaxed);
        noteSerial_.fetch_add(1,std::memory_order_release);
    }
    // Independent diagnostics: a test tone verifies the output path even when
    // the current renderer is static or its first frame is only a baseline.
    void testTone(){
        Note n;n.activity=1.;n.level=.22;n.frequency=391.99543598175;n.pan=0.;
        submit(n);
    }
    bool healthy() const {return device_!=nullptr && failure_.load(std::memory_order_acquire)==0;}
    int failureCode() const {return failure_.load(std::memory_order_acquire);}
    void silence(){submit(Note{});}
    void stop(){
        stopping_.store(true,std::memory_order_release);
        if(worker_.joinable())worker_.join();
        device_=nullptr;
    }
};
#else
// Pure analysis/test builds do not require a Windows audio subsystem.
class Output {
public:
    bool start(){return false;}
    void submit(const Note&){}
    void setVolume(float) noexcept {}
    void setShape(float,float,float) noexcept {}
    void setEffects(const std::array<float,4>&) noexcept {}
    void setCuts(const std::array<float,4>&) noexcept {}
    void testTone(){}
    bool healthy() const {return false;}
    int failureCode() const {return 1;}
    void silence(){}
    void stop(){}
};
#endif
} // namespace visual_sonification
