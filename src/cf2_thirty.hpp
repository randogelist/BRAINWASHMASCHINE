#pragma once
// WORKFLOW[WF03]: second CLOWNFIESTA set; no NSE proof or live GPU kernel.
#include "cf2_a.hpp"
#include "cf2_b.hpp"
#include "cf2_c.hpp"
#include <iterator>
#include <stdexcept>
namespace cf2_thirty {
using C=twenty_common::C;using Result=twenty_common::Result;
inline constexpr int count=30;
static_assert(std::size(cf2_a::specs)==10 && std::size(cf2_b::specs)==10 && std::size(cf2_c::specs)==10,"Each group must have ten maps");
inline constexpr bool valid_mode(int i){return i>=0&&i<count;}
inline constexpr const a48_common::Spec& spec(int i){return !valid_mode(i)?throw std::out_of_range("CF2 mode"):i<10?cf2_a::specs[i]:i<20?cf2_b::specs[i-10]:cf2_c::specs[i-20];}
struct Prepared {int mode=-1;cf2_a::Prepared a{};cf2_b::Prepared b{};cf2_c::Prepared c{};};
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;if(!valid_mode(mode)||!std::isfinite(strength)||strength< -2.||strength>2.)return p;
 p.mode=mode;
 if(mode<10)p.a=cf2_a::prepare(mode,selected,julia,strength,aux);
 else if(mode<20)p.b=cf2_b::prepare(mode-10,selected,julia,strength,aux);
 else p.c=cf2_c::prepare(mode-20,selected,julia,strength,aux);
 return p;
}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 if(!valid_mode(p.mode)){Result r;r.cutoff=true;r.final_z=pixel;return r;}
 if(p.mode<10)return cf2_a::evaluatePrepared(pixel,p.a,iterations,bailout);
 if(p.mode<20)return cf2_b::evaluatePrepared(pixel,p.b,iterations,bailout);
 return cf2_c::evaluatePrepared(pixel,p.c,iterations,bailout);
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){
 return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);
}
}
