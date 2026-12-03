#pragma once
// Generator checks only: these do not compile or validate HLSL on a GPU.
#include "nse_b_gpu_shader.hpp"
#include <array>
#include <ostream>
#include <stdexcept>
#include <string>

namespace nse_b_gpu_shader_tests {
inline bool run(std::ostream& out) {
  bool pass=true;int checks=0;
  auto ck=[&](bool ok,const char* name){++checks;if(!ok){pass=false;out<<"NSE_B_GPU_SOURCE_FAIL="<<name<<'\n';}};
  std::array<std::string,10> sources;
  for(int i=0;i<10;++i){
    sources[std::size_t(i)]=nse_b_gpu_shader::source(i);
    const std::string prefix="#define B_KIND "+std::to_string(i)+"\n";
    ck(sources[std::size_t(i)].compare(0,prefix.size(),prefix)==0,"SPECIALIZED_CANDIDATE");
  }
  bool unique=true,entry=true,layout=true;
  for(int i=0;i<10;++i){
    const auto& s=sources[std::size_t(i)];
    entry &= s.find("void main(uint3 id:SV_DispatchThreadID)")!=std::string::npos;
    layout &= s.find("RWTexture2D<uint> pixels : register(u0)")!=std::string::npos &&
              s.find("uint4 sizeRow; uint4 mode; float4 view; float4 param")!=std::string::npos;
    for(int j=0;j<i;++j)unique &= s!=sources[std::size_t(j)];
  }
  ck(unique,"SOURCES_UNIQUE");ck(entry,"ENTRY_POINT_PRESENT");ck(layout,"EXPECTED_HOST_LAYOUT");
  bool low=false,high=false;
  try{(void)nse_b_gpu_shader::source(-1);}catch(const std::out_of_range&){low=true;}
  try{(void)nse_b_gpu_shader::source(10);}catch(const std::out_of_range&){high=true;}
  ck(low&&high,"INVALID_CANDIDATES_REJECTED");
  out<<"NSE_B_GPU_SOURCE_TEST="<<(pass?"PASS":"FAIL")<<" CHECKS="<<checks<<'\n';
  return pass;
}
}
