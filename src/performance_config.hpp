#pragma once
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

// The settings file is data, not a command line or script. Each accepted
// entry produces fixed option tokens that are consumed by the normal parser.
namespace performance_config {
inline std::string trim(const std::string& s) {
    std::size_t a=0,b=s.size();
    while(a<b && (s[a]==' ' || s[a]=='\t' || s[a]=='\r'))++a;
    while(b>a && (s[b-1]==' ' || s[b-1]=='\t' || s[b-1]=='\r'))--b;
    return s.substr(a,b-a);
}
inline bool isInteger(const std::string& v, long long lo, long long hi) {
    if(v.empty())return false;
    for(unsigned char c:v)if(c<'0'||c>'9')return false;
    try {std::size_t n=0; const auto x=std::stoll(v,&n);return n==v.size()&&x>=lo&&x<=hi;}catch(...){return false;}
}
inline bool isDecimal(const std::string& v,double lo,double hi,bool strictLower) {
    if(v.empty())return false;
    // A strict, locale-independent decimal grammar; no signs, exponents,
    // infinities, NaNs or trailing text are needed by these positive settings.
    bool digit=false,dot=false;
    for(unsigned char c:v) {
        if(c>='0'&&c<='9'){digit=true;continue;}
        if(c=='.'&&!dot){dot=true;continue;}
        return false;
    }
    if(!digit)return false;
    try {std::size_t n=0;const double x=std::stod(v,&n);return n==v.size()&&std::isfinite(x)&&
          (strictLower ? x>lo : x>=lo)&&x<=hi;}catch(...){return false;}
}
inline std::vector<std::wstring> parseText(const std::string& input) {
    if(input.size()>65536)throw std::runtime_error("performance.cfg: file exceeds 65536 bytes");
    std::string text=input;
    if(text.size()>=3 && static_cast<unsigned char>(text[0])==0xef &&
       static_cast<unsigned char>(text[1])==0xbb && static_cast<unsigned char>(text[2])==0xbf)text.erase(0,3);
    std::istringstream in(text);std::string line;std::size_t lineNo=0;
    std::set<std::string> seen;std::vector<std::wstring> args;
    while(std::getline(in,line)) {
        ++lineNo;
        auto fail=[&](const std::string& why){throw std::runtime_error("performance.cfg line "+std::to_string(lineNo)+": "+why);};
        if(line.size()>1024)fail("line exceeds 1024 bytes");
        line=trim(line);
        if(line.empty() || line[0]=='#' || line[0]==';')continue;
        const auto equal=line.find('=');
        if(equal==std::string::npos || line.find('=',equal+1)!=std::string::npos)fail("expected key=value");
        const std::string key=trim(line.substr(0,equal)),v=trim(line.substr(equal+1));
        if(key.empty() || v.empty())fail("empty key or value");
        if(!seen.insert(key).second)fail("duplicate key '"+key+"'");
        auto emit=[&](const char* flag){args.emplace_back(flag,flag+std::char_traits<char>::length(flag));};
        auto emitValue=[&](const char* flag){emit(flag);args.emplace_back(v.begin(),v.end());};
        auto choice=[&](std::initializer_list<const char*> list){for(const auto* x:list)if(v==x)return true;return false;};
        auto require=[&](bool valid,const char* expected){if(!valid)fail("invalid value for '"+key+"' ("+expected+")");};
        if(key=="threads") {require(v=="auto"||isInteger(v,1,256),"auto or 1..256");if(v=="auto")emit("--threads-auto");else emitValue("--threads");}
        else if(key=="backend") {require(choice({"auto","cpu"}),"auto or cpu");emit(v=="cpu"?"--cpu":"--auto-backend");}
        else if(key=="max_render") {require(choice({"on","off"}),"on or off");emit(v=="on"?"--max-render":"--responsive-render");}
        else if(key=="refine") {require(choice({"default","fast","direct"}),"default, fast or direct");emitValue("--refine");}
        else if(key=="interaction") {require(choice({"coarse","coalesced","latest"}),"coarse, coalesced or latest");emitValue("--interaction");}
        else if(key=="preview_device") {require(choice({"auto","cpu","gpu"}),"auto, cpu or gpu");emitValue("--preview-device");}
        else if(key=="rh_backend") {require(choice({"auto","cpu","gpu"}),"auto, cpu or gpu");emitValue("--rh-backend");}
        else if(key=="gpu_schedule") {require(choice({"legacy","adaptive"}),"legacy or adaptive");emitValue("--gpu-schedule");}
        else if(key=="gpu_batch_ms") {require(isDecimal(v,0,100,true),"greater than 0 and at most 100");emitValue("--gpu-batch-ms");}
        else if(key=="gpu_wait") {require(choice({"responsive","legacy-sleep"}),"responsive or legacy-sleep");emitValue("--gpu-wait");}
        else if(key=="gpu_wait_ms") {require(isDecimal(v,.25,.5,false),"0.25..0.5");emitValue("--gpu-wait-ms");}
        else if(key=="gpu_min_pixels") {require(isInteger(v,32,65536),"32..65536");emitValue("--gpu-min-pixels");}
        else if(key=="gpu_batch_pixels") {require(v=="0"||isInteger(v,32,65536),"0 or 32..65536");emitValue("--gpu-batch-pixels");}
        else if(key=="stable_curvature") {require(choice({"on","off"}),"on or off");emit(v=="on"?"--stable-curvature":"--no-stable-curvature");}
        else if(key=="rh_colour_cache") {require(choice({"on","off"}),"on or off");emit(v=="on"?"--colour-cache":"--no-colour-cache");}
        else fail("unknown key '"+key+"'");
    }
    return args;
}
inline std::vector<std::wstring> readFile(const std::filesystem::path& path) {
    std::ifstream in(path,std::ios::binary);
    if(!in)throw std::runtime_error("Cannot open performance settings file");
    std::string contents;char block[4096];
    while(in) {in.read(block,sizeof(block));auto n=in.gcount();if(n>0)contents.append(block,static_cast<std::size_t>(n));
       if(contents.size()>65536)throw std::runtime_error("performance.cfg: file exceeds 65536 bytes");}
    if(!in.eof())throw std::runtime_error("Cannot read performance settings file");
    return parseText(contents);
}
}
