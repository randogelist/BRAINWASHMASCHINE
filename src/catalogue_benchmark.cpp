// Portable CPU pixel-kernel benchmark. It deliberately does not claim GUI,
// GPU, readback, cancellation, or input-to-paint timings.
#include "catalogue.hpp"
#include "render_workers.hpp"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <thread>
#include <vector>

namespace {
struct Options {
    int width=48,height=32,iterations=64,runs=3,warmups=1,index=0;
    unsigned threads=std::min(16u,system_resources::logicalProcessors());
    std::string output="catalogue-benchmark.csv",view;
};
int number(const char* text,int lo,int hi) {
    char* end=nullptr; const long n=std::strtol(text,&end,10);
    if(!text[0] || !end || *end || n<lo || n>hi) throw std::runtime_error("Invalid numeric option");
    return int(n);
}
std::string csv(const std::string& text) {
    std::string out="\"";for(char c:text){if(c=='\"')out+='\"';out+=c;}return out+'\"';
}
double percentile(std::vector<double> values,double p) {
    std::sort(values.begin(),values.end());
    const size_t i=std::min(values.size()-1,size_t(std::ceil(p*values.size()))-1);
    return values[i];
}
uint64_t hashPixels(const std::vector<uint32_t>& pixels) {
    uint64_t h=14695981039346656037ull;
    for(uint32_t p:pixels) {h^=p;h*=1099511628211ull;}
    return h;
}
}
int main(int argc,char** argv) {
  try {
    Options o;
    // WORKFLOW[WF01/WF08]: enumerate the live registry once. Catalogue admission
    // belongs to workflow_check.cmd; this tool must not maintain a second count.
    const auto entries=catalogue::builtins();
    if(entries.empty() || entries.size()>std::size_t(std::numeric_limits<int>::max()))
      throw std::runtime_error("Invalid catalogue size");
    const int candidateCount=int(entries.size());
    for(int i=1;i<argc;++i) {
      const std::string a=argv[i];
      if(a=="--help") {
        std::cout<<"CPU pixel-kernel benchmark; 0 = all catalogue entries.\n"
                    "--index 0.."<<candidateCount<<" --width 4..2048 --height 4..2048 --iterations 1..4096\n"
                    "--runs 1..100 --warmups 0..20 --threads 1..256 --view path --output path\n";
        return 0;
      }
      if(i+1>=argc) throw std::runtime_error("Missing option value: "+a);
      const char* v=argv[++i];
      if(a=="--index")o.index=number(v,0,candidateCount);
      else if(a=="--width")o.width=number(v,4,2048);
      else if(a=="--height")o.height=number(v,4,2048);
      else if(a=="--iterations")o.iterations=number(v,1,4096);
      else if(a=="--runs")o.runs=number(v,1,100);
      else if(a=="--warmups")o.warmups=number(v,0,20);
      else if(a=="--threads")o.threads=unsigned(number(v,1,256));
      else if(a=="--view")o.view=v;
      else if(a=="--output")o.output=v;
      else throw std::runtime_error("Unknown option: "+a);
    }
    if(!o.view.empty() && o.index) throw std::runtime_error("Use --view or --index, not both");
    amp::State selected;
    if(!o.view.empty()) {
      selected=amp::readView(o.view);
      for(size_t i=0;i<entries.size();++i)
        if(entries[i].family==selected.family && entries[i].generation==selected.generation) {o.index=int(i)+1;break;}
      if(!o.index)throw std::runtime_error("Saved view is not a built-in candidate");
    }
    std::ofstream out(o.output,std::ios::trunc);
    if(!out)throw std::runtime_error("Cannot open output file");
    out<<"index,id,title,family,generation,width,height,iterations,requested_threads,actual_threads,warmups,runs,median_ms,p95_ms,min_ms,max_ms,pixel_hash\n";
    renderworkers::Pool pool;
    const int begin=o.index?o.index-1:0,end=o.index?o.index:int(entries.size());
    std::cout<<"BENCHMARK=CPU_PIXEL_KERNEL_ONLY CANDIDATES="<<(end-begin)<<" OUTPUT="<<o.output<<"\n";
    for(int k=begin;k<end;++k) {
      const auto& entry=entries[size_t(k)];
      auto state=o.view.empty()?amp::defaults(entry.family,entry.generation):selected;
      state.iterations=o.iterations;
      const auto scene=amp::scene(state); // Prebuilt outside timed loops.
      std::vector<uint32_t> pixels(size_t(o.width)*size_t(o.height));
      std::vector<double> times;times.reserve(size_t(o.runs));
      uint64_t expected=0;
      for(int trial=0;trial<o.warmups+o.runs;++trial) {
        std::atomic<int> row{0};
        const auto start=std::chrono::steady_clock::now();
        pool.run(std::min(o.threads,unsigned(o.height)),[&] {
          for(int y;(y=row.fetch_add(1))<o.height;)
            for(int x=0;x<o.width;++x) {
              const auto point=amp::world(state.cameras[state.plane],x+.5,y+.5,o.width,o.height);
              pixels[size_t(y)*o.width+x]=amp::pack(amp::renderColor(point,scene));
            }
        });
        const double elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        const uint64_t hash=hashPixels(pixels);
        if(trial==0)expected=hash;else if(hash!=expected)throw std::runtime_error("Nondeterministic pixel hash in candidate "+std::to_string(k+1));
        if(trial>=o.warmups)times.push_back(elapsed);
      }
      const double med=percentile(times,.50),p95=percentile(times,.95);
      const auto mm=std::minmax_element(times.begin(),times.end());
      out<<k+1<<','<<csv(entry.id)<<','<<csv(entry.title)<<','<<entry.family<<','<<entry.generation<<','
         <<o.width<<','<<o.height<<','<<o.iterations<<','<<o.threads<<','<<pool.lastWorkerCount()<<','
         <<o.warmups<<','<<o.runs<<','<<std::setprecision(9)<<med<<','<<p95<<','<<*mm.first<<','<<*mm.second<<','
         <<std::hex<<expected<<std::dec<<'\n';
      if(!out)throw std::runtime_error("Cannot write benchmark output");
      std::cout<<"BENCHMARK_CANDIDATE="<<k+1<<'/'<<candidateCount<<" ID="<<entry.id<<" MEDIAN_MS="<<std::fixed<<std::setprecision(3)<<med<<" P95_MS="<<p95<<"\n";
    }
    std::cout<<"BENCHMARK=PASS OUTPUT="<<o.output<<"\n";
    return 0;
  } catch(const std::exception& e) {std::cerr<<"BENCHMARK=FAIL ERROR="<<e.what()<<'\n';return 1;}
}
