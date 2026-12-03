#pragma once
#include <array>
#include <complex>
#include <cstdint>
#include <vector>
#include <string>

namespace qft {
using C = std::complex<double>;
constexpr int Levels = 32;
constexpr double Pi = 3.1415926535897932384626433832795;
using Vector = std::array<C, Levels>;
using Matrix = std::array<C, Levels * Levels>; // row major
enum class Model : int { Weyl = 0, Phase = 1 };
struct Camera { double cx=0, cy=0, scale=2.6; };
struct WeylSettings {
    double chi=0, q4c=0, q4s=0, q6c=0, q6s=0, q8c=0, q8s=0;
    double dt=1.0/120.0;
};
struct PhaseSettings {
    double epsilon=0, q=.5, rho=.86, dt=.25;
    C anchor{0,0};
    int iterations=20;
    double escapeRadius=12;
    bool matchedStep=false, continuousMemory=false;
    double memoryTime=1.657;
    // Optional finite-kick shaping. Neutral values reproduce the historical
    // quotient byte-for-byte and remain eligible for the validated GPU path.
    double drivePhase=0, linearGain=1, quadraticGain=1, poleGain=1;
    double stepRelaxation=1, incrementPhase=0;
    // Optional finite operator channels. Zero gains preserve the historical map.
    double sourceGain=0, sourcePhase=0, cubicGain=0, cubicPhase=0;
    double conjugateGain=0, conjugatePhase=0;
    // Optional initial-domain shaping around anchor. Neutral values are identity.
    double domainRotation=0, domainScale=1, domainAspect=1, domainShear=0;
    double radialPower=1, angularTwist=0;
    bool timeEnabled=false;
    double time=0;
    // Positive value extends the timed field interval independently of static N.
    // Zero preserves legacy time <= iterations*dt in standalone QFT renderers.
    double timeHorizonOverride=0;
};
struct ViewSettings {
    Model model=Model::Weyl;
    int observable=0, selectedShell=5;
    Camera camera;
    C selectedZ{.8,.2};
    double gain=1;
    // Phase-field display grading only. Defaults preserve every historical byte.
    double colorCycles=1, colorShift=0, colorSaturation=1, colorGamma=1;
    double colorBlack=0, colorWhite=1;
    bool trails=false, useGpu=true; // legacy field accepted; phase overlays removed
    int quality=1;
};
struct Settings { WeylSettings weyl; PhaseSettings phase; ViewSettings view; };
struct PhaseParticle { C z{}, m{}, previous{}, seed{}; std::uint64_t reinjections=0; };
struct PhaseSnapshot {
    std::array<std::vector<PhaseParticle>,2> particles;
    std::array<std::vector<C>,2> trails; // flattened [tracked particle][history]
    int tracked=0, history=0;
    double time=0;
    std::uint64_t steps=0, reinjections=0, poles=0;
};
struct Snapshot {
    Matrix propagator{};
    PhaseSnapshot phase;
    double weylTime=0;
    std::uint64_t weylSteps=0, epoch=0;
};
struct RenderRequest {
    Settings settings;
    Snapshot snapshot;
    int width=640, height=480, stride=1;
    std::uint64_t revision=0;
};
struct RenderResult {
    int width=0, height=0, stride=1;
    std::uint64_t revision=0;
    std::vector<std::uint32_t> pixels; // 0xAARRGGBB / little-endian BGRA
    std::string backend;
    double milliseconds=0;
};
inline C worldAt(const Camera& c,int x,int y,int w,int h) {
    const double aspect=double(w)/double(h);
    return {c.cx+c.scale*aspect*(2.0*(x+.5)/w-1.0),
            c.cy+c.scale*(1.0-2.0*(y+.5)/h)};
}
}
