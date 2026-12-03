#pragma once
#include "performance_config.hpp"
#include <iostream>
#include <string>
#include <vector>

// Independent format/validation checks for a user-editable config. No
// files are written, so running self-tests is independent of local settings.
namespace performance_config_tests {
inline bool run(std::ostream& out) {
  int n=0,failed=0;
  auto ck=[&](bool b,const char* name){++n;if(!b){++failed;out<<"PERFORMANCE_CONFIG_TEST_FAIL="<<name<<'\n';}};
  auto valid=[&](const std::string& s){try{(void)performance_config::parseText(s);return true;}catch(...){return false;}};
  auto invalid=[&](const std::string& s){return !valid(s);};
  auto tokens=[&](const std::string& s,const std::vector<std::wstring>& want){
    try{return performance_config::parseText(s)==want;}catch(...){return false;}
  };
  ck(tokens("",{}),"EMPTY");
  ck(tokens("\xEF\xBB\xBF# test\r\n; comment\r\n  threads = 8  \r\n",
      {L"--threads",L"8"}),"BOM_CRLF_COMMENTS_WHITESPACE");
  ck(tokens("threads=auto\nbackend=auto\n",{L"--threads-auto",L"--auto-backend"}),"AUTO_TOKENS");
  ck(tokens("backend=cpu\nstable_curvature=on\nrh_colour_cache=off\n",
      {L"--cpu",L"--stable-curvature",L"--no-colour-cache"}),"ON_OFF_TOKENS");
  ck(tokens("stable_curvature=off\nrh_colour_cache=on\n",
      {L"--no-stable-curvature",L"--colour-cache"}),"REVERSE_BOOLEAN_TOKENS");
  ck(tokens("max_render=on\n",{L"--max-render"}),"MAX_RENDER_ON_TOKEN");
  ck(tokens("max_render=off\n",{L"--responsive-render"}),"MAX_RENDER_OFF_TOKEN");
  ck(tokens("  max_render = off  \r\n",{L"--responsive-render"}),"MAX_RENDER_WHITESPACE_CRLF");
  ck(tokens("threads=7\nmax_render=on\nbackend=cpu\n",
      {L"--threads",L"7",L"--max-render",L"--cpu"}),"MAX_RENDER_PRESERVES_EXPLICIT_THREAD_OPTION");
  ck(tokens("max_render=off\nthreads=auto\nrefine=fast\n",
      {L"--responsive-render",L"--threads-auto",L"--refine",L"fast"}),"RESPONSIVE_RENDER_PRESERVES_OTHER_OPTIONS");
  for(const auto& s:{"max_render=auto\n","max_render=true\n","max_render=yes\n","max_render=1\n",
      "max_render=ON\n","max_render=Off\n","MAX_RENDER=on\n","max_render=\n",
      "max_render=--max-render\n","max_render=on;--cpu\n","max_render=on # comment\n"})
      ck(invalid(s),"MAX_RENDER_STRICT_VALUE");
  ck(invalid("max_render=off\nmax_render=on\n"),"MAX_RENDER_CONFLICTING_DUPLICATE");
  ck(invalid("max_render=on\nmax_render=on\n"),"MAX_RENDER_IDENTICAL_DUPLICATE");
  bool profileLine=false;
  try{(void)performance_config::parseText("# first\nmax_render=invalid\n");}
    catch(const std::exception& e){
      const std::string message=e.what();
      profileLine=message.find("line 2")!=std::string::npos&&
          message.find("max_render")!=std::string::npos&&message.find("on or off")!=std::string::npos;
    }
  ck(profileLine,"MAX_RENDER_LINE_AND_VALUE_DIAGNOSTIC");
  ck(tokens("refine=fast\ninteraction=coalesced\npreview_device=gpu\nrh_backend=cpu\n",
      {L"--refine",L"fast",L"--interaction",L"coalesced",L"--preview-device",L"gpu",L"--rh-backend",L"cpu"}),"ENUM_TOKENS");
  ck(tokens("gpu_schedule=adaptive\ngpu_batch_ms=4\ngpu_wait=legacy-sleep\ngpu_wait_ms=.35\ngpu_min_pixels=32\ngpu_batch_pixels=0\n",
      {L"--gpu-schedule",L"adaptive",L"--gpu-batch-ms",L"4",L"--gpu-wait",L"legacy-sleep",L"--gpu-wait-ms",L".35",L"--gpu-min-pixels",L"32",L"--gpu-batch-pixels",L"0"}),"GPU_TOKENS");
  for(const auto& s:{"threads=1\n","threads=64\n","threads=256\n","gpu_batch_ms=100\n","gpu_wait_ms=.25\n","gpu_wait_ms=.5\n","gpu_min_pixels=65536\n","gpu_batch_pixels=32\n","gpu_batch_pixels=65536\n"}) ck(valid(s),"VALID_BOUNDARY");
  for(const auto& s:{"threads=0\n","threads=257\n","threads=-1\n","threads=1x\n","threads=1.0\n","gpu_batch_ms=0\n","gpu_batch_ms=101\n","gpu_batch_ms=nan\n","gpu_batch_ms=inf\n","gpu_batch_ms=1x\n","gpu_wait_ms=.249\n","gpu_wait_ms=.501\n","gpu_min_pixels=31\n","gpu_min_pixels=65537\n","gpu_batch_pixels=1\n","gpu_batch_pixels=65537\n"}) ck(invalid(s),"INVALID_NUMERIC");
  for(const auto& s:{"unknown=1\n","threads=2\nthreads=4\n","threads\n","=2\n","threads=\n","backend=gpu\n","interaction=smooth\n","stable_curvature=yes\n","rh_colour_cache=1\n","threads=2;--cpu\n","threads=2 # comment\n"}) ck(invalid(s),"INVALID_TEXT");
  ck(invalid("threads=\xFF\n"),"INVALID_UTF8");
  ck(invalid("threads=\xEF\xBB\xBF" "2\n"),"MISPLACED_BOM");
  ck(invalid(std::string("threads=2\0junk\n",15)),"EMBEDDED_NUL");
  ck(invalid(std::string(1025,'x')+"\n"),"LINE_LIMIT");
  ck(invalid(std::string(65537,'\n')),"FILE_LIMIT");
  bool line=false;try{(void)performance_config::parseText("# first\nnot_a_key=x\n");}
    catch(const std::exception& e){line=std::string(e.what()).find("line 2")!=std::string::npos;}
  ck(line,"LINE_DIAGNOSTIC");
  out<<"PERFORMANCE_CONFIG_TEST="<<(failed?"FAIL":"PASS")<<" CHECKS="<<n<<'\n';
  return failed==0;
}
}
