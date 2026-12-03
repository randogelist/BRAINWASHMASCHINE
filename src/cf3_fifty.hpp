#pragma once
// WORKFLOW[WF03] Third finite-map set: complex exploratory dynamics.
// This adapter is CPU double and does not prove fractality or NSE regularity.
#include "cf3_a.hpp"
#include "cf3_b.hpp"
#include "cf3_c.hpp"
#include "cf3_d.hpp"
#include <iterator>
#include <stdexcept>
namespace cf3_fifty {
using C=twenty_common::C;using Result=twenty_common::Result;
inline constexpr int count=50;
static_assert(std::size(cf3_a::specs)==10 && std::size(cf3_b::specs)==10 && std::size(cf3_c::specs)==10 && std::size(cf3_d::specs)==20,"CF3 group counts");
inline constexpr bool valid_mode(int i){return i>=0&&i<count;}
inline constexpr const a48_common::Spec& spec(int i){return !valid_mode(i)?throw std::out_of_range("CF3 mode"):i<10?cf3_a::specs[i]:i<20?cf3_b::specs[i-10]:i<30?cf3_c::specs[i-20]:cf3_d::specs[i-30];}
struct Prepared{int mode=-1;cf3_a::Prepared a{};cf3_b::Prepared b{};cf3_c::Prepared c{};cf3_d::Prepared d{};};
inline Prepared prepare(int mode,C selected,bool julia,double strength,double aux){
 Prepared p;if(!valid_mode(mode)||!std::isfinite(strength)||strength< -2.||strength>2.)return p;
 p.mode=mode;
 if(mode<10)p.a=cf3_a::prepare(mode,selected,julia,strength,aux);
 else if(mode<20)p.b=cf3_b::prepare(mode-10,selected,julia,strength,aux);
 else if(mode<30)p.c=cf3_c::prepare(mode-20,selected,julia,strength,aux);
 else p.d=cf3_d::prepare(mode-30,selected,julia,strength,aux);
 return p;
}
inline Result evaluatePrepared(C pixel,const Prepared& p,int iterations,double bailout){
 if(!valid_mode(p.mode)){Result r;r.cutoff=true;r.final_z=pixel;return r;}
 if(p.mode<10)return cf3_a::evaluatePrepared(pixel,p.a,iterations,bailout);
 if(p.mode<20)return cf3_b::evaluatePrepared(pixel,p.b,iterations,bailout);
 if(p.mode<30)return cf3_c::evaluatePrepared(pixel,p.c,iterations,bailout);
 return cf3_d::evaluatePrepared(pixel,p.d,iterations,bailout);
}
inline Result evaluate(int mode,C pixel,C selected,bool julia,double strength,double aux,int iterations,double bailout){
 return evaluatePrepared(pixel,prepare(mode,selected,julia,strength,aux),iterations,bailout);
}
}
