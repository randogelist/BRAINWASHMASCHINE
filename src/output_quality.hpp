#pragma once
#include <cmath>
#include <cstdint>

// HQ output settings are independent of the mathematical candidate and
// sampled at export submission, so an in-flight job keeps its own snapshot.
namespace output_quality {
struct Settings {
    int widthIndex=0; // 0=Auto, 1..4=fixed width
    int samples=2;    // per axis for ordinary pixel-based maps
};
struct Result {
    bool ok=false;
    int width=0,height=0,samples=0;
    const char* error="";
};
inline int widthValue(int index) {
    switch(index) {case 1:return 1280;case 2:return 1920;case 3:return 2560;case 4:return 3840;default:return 0;}
}
inline Result evaluate(const Settings& setting,int viewportWidth,int viewportHeight) {
    constexpr int maxDimension=8192;
    constexpr std::uint64_t maxPixels=32ull*1024ull*1024ull;
    Result result;
    if(setting.widthIndex<0||setting.widthIndex>4) {result.error="Invalid output width option";return result;}
    if(setting.samples<1||setting.samples>3) {result.error="Invalid output sampling option";return result;}
    if(viewportWidth<=0||viewportHeight<=0) {result.error="Canvas dimensions must be positive";return result;}
    const int target=setting.widthIndex==0 ? (viewportWidth>1920?viewportWidth:1920) : widthValue(setting.widthIndex);
    if(target>maxDimension) {result.error="Output width exceeds 8192 pixels";return result;}
    // Do the bounds check in floating point before conversion, avoiding
    // overflow for extremely tall or malformed viewport sizes.
    const double rawHeight=double(viewportHeight)*double(target)/double(viewportWidth);
    if(!std::isfinite(rawHeight)||rawHeight>=double(maxDimension)+.5) {
        result.error="Output height exceeds 8192 pixels";return result;
    }
    const long rounded=std::lround(rawHeight);
    const int height=rounded<1 ? 1 : int(rounded);
    if(std::uint64_t(target)*std::uint64_t(height)>maxPixels) {
        result.error="Output exceeds 32 Mi pixels";return result;
    }
    result.ok=true;result.width=target;result.height=height;result.samples=setting.samples;
    return result;
}
}
