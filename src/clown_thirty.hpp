#pragma once
// Thirty exploratory finite dynamical maps. Registration and numerical portraits
// do not establish fractality or discharge an NSE analytic premise.
#include "clown_a.hpp"
#include "clown_b.hpp"
#include "clown_c.hpp"
#include <iterator>
#include <stdexcept>

namespace clown_thirty {
using C=twenty_common::C;
using Result=twenty_common::Result;
inline constexpr int count=30;
static_assert(std::size(clown_a::specs)==10 && std::size(clown_b::specs)==10 &&
              std::size(clown_c::specs)==10,"CLOWNFIESTA groups must contain ten modes");
inline constexpr bool valid_mode(int mode) {return mode>=0 && mode<count;}
inline constexpr const a48_common::Spec& spec(int mode) {
    return !valid_mode(mode) ? throw std::out_of_range("CLOWNFIESTA candidate index") :
           mode<10 ? clown_a::specs[mode] :
           mode<20 ? clown_b::specs[mode-10] : clown_c::specs[mode-20];
}
// WORKFLOW[WF02] Keep these hard/UI strength bounds synchronized with preparation,
// native slider ranges and amp::readView; mode is local to this thirty-map group.
inline constexpr double parameterStrengthLo(int mode) {
    return mode==6 ? .05 : mode==23 ? -.95 : mode==28 ? .01 : -2.;
}
inline constexpr double parameterStrengthHi(int mode) {
    return mode==6 ? .95 : mode==23 ? .95 : mode==28 ? 1. : 2.;
}
inline constexpr const char* parameterStrengthName(int mode) {
    switch(mode) {
    case 2:case 6:return "Barrier h";
    case 20:return "Gradient step s";
    case 21:return "Log-jet gain s";
    case 22:return "Cosh gain s";
    case 23:return "Projective r";
    case 24:return "Cayley h";
    case 25:return "Step h";
    case 26:return "Kick strength s";
    case 28:return "Heat time h";
    case 29:return "Sheet strength s";
    default:return "Map strength";
    }
}

// WORKFLOW[WF03] Prepare only the active group's constants once per scene.
// Group-local concrete evaluators own their complete per-pixel state and stopping
// rules; no generic scalar step or dynamic dispatch is introduced inside an orbit.
struct Prepared {
    int mode=-1;
    clown_a::Prepared a{};
    clown_b::Prepared b{};
    clown_c::Prepared c{};
};
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux) {
    Prepared p;
    if(!valid_mode(mode) || !std::isfinite(strength) ||
       strength<parameterStrengthLo(mode) || strength>parameterStrengthHi(mode))return p;
    p.mode=mode;
    if(mode<10)p.a=clown_a::prepare(mode,selected,julia,strength,aux);
    else if(mode<20)p.b=clown_b::prepare(mode-10,selected,julia,strength,aux);
    else p.c=clown_c::prepare(mode-20,selected,julia,strength,aux);
    return p;
}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout) {
    if(!valid_mode(p.mode)) {Result r;r.cutoff=true;r.final_z=pixel;return r;}
    if(p.mode<10)return clown_a::evaluatePrepared(pixel,p.a,iterations,bailout);
    if(p.mode<20)return clown_b::evaluatePrepared(pixel,p.b,iterations,bailout);
    return clown_c::evaluatePrepared(pixel,p.c,iterations,bailout);
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,
                       int iterations,double bailout) {
    return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);
}
} // namespace clown_thirty
