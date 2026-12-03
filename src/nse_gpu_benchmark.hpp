#pragma once
// Explicit, opt-in per-candidate diagnostics. This is never run at startup.
// Timings include the whole production render (including readback); pixel
// differences are visual diagnostics, not a proof of fractal equivalence.
#include "amp_gpu.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace nse_gpu_benchmark {
inline std::string csvQuote(const std::string& s) {
    std::string out="\"";
    for(const char c:s){if(c=='\"')out+='\"';out+=c;}
    out+='\"';return out;
}
inline int run(std::ostream& out, const std::filesystem::path& destination) {
    using Clock=std::chrono::steady_clock;
    constexpr int width=320, height=180;
    constexpr double maxMeanChannelError=1.5, maxSevereFraction=.02;
    std::ofstream csv(destination);
    if(!csv)throw std::runtime_error("Cannot write NSE-B GPU benchmark CSV");
    csv<<"candidate,plane,width,height,compile_state,cold_to_ready_ms,"
          "gpu_total_ms,cpu_total_ms,actual_backend,mean_channel_error,"
          "severe_fraction,max_channel_error,different_pixels,status\n";
    amp::Renderer gpu,cpu;
    const auto gpuStart=Clock::now();
    const bool available=gpu.init(false,0);
    const double initMs=std::chrono::duration<double,std::milli>(Clock::now()-gpuStart).count();
    cpu.init(true,0);
    gpu.setExperimentalNse(true);
    out<<"NSE_B_GPU_BENCHMARK=START SIZE="<<width<<'x'<<height
       <<" INIT_MS="<<std::fixed<<std::setprecision(3)<<initMs<<'\n';
    if(!available){out<<"NSE_B_GPU_BENCHMARK=UNAVAILABLE REASON="<<gpu.diagnostic<<'\n';return 2;}
    int failures=0,gpuCases=0;
    // Newton and Halley currently remain CPU-only: the FP32 implementation
    // cannot reliably satisfy their residual and root-classification tests.
    for(int i=0;i<8;++i) {
        auto state=amp::defaults(25,229+i);
        // The first render starts compilation on its background thread.
        state.plane=1;
        const auto coldStart=Clock::now();
        std::vector<std::uint32_t> first;
        const auto initial=amp::scene(state);
        if(!gpu.render(initial,width,height,double(height)/width,1,first))
            throw std::runtime_error("NSE-B benchmark cold render cancelled");
        gpu.nseWaitCompiles();
        const double coldMs=std::chrono::duration<double,std::milli>(Clock::now()-coldStart).count();
        const int compileState=gpu.nseCompileState(i);
        for(int plane : {0,1}) {
            state.plane=plane;
            const auto scene=amp::scene(state);
            std::vector<std::uint32_t> actual,reference;
            // A rejected nearby scene triggers a live-preview cooldown. Each
            // benchmark case must independently attempt its own GPU gate.
            gpu.resetNseParityCooldown();
            auto start=Clock::now();
            if(!gpu.render(scene,width,height,double(height)/width,1,actual))
                throw std::runtime_error("NSE-B benchmark GPU render cancelled");
            const double gpuMs=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            const std::string backend=gpu.currentBackend(scene,width);
            const bool usedGpu=backend.find("Direct3D")!=std::string::npos;
            start=Clock::now();
            if(!cpu.render(scene,width,height,double(height)/width,1,reference))
                throw std::runtime_error("NSE-B benchmark CPU render cancelled");
            const double cpuMs=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
            if(actual.size()!=reference.size() || actual.empty())
                throw std::runtime_error("NSE-B benchmark frame dimensions disagree");
            std::uint64_t total=0,different=0,severe=0;int worst=0;
            for(std::size_t k=0;k<actual.size();++k){
                int largest=0;
                for(int shift : {0,8,16}){
                    const int d=std::abs(int((actual[k]>>shift)&255)-int((reference[k]>>shift)&255));
                    total+=std::uint64_t(d);largest=std::max(largest,d);
                }
                worst=std::max(worst,largest);different+=largest!=0;severe+=largest>30;
            }
            const double mean=double(total)/(3.*actual.size()), fraction=double(severe)/actual.size();
            const bool ok=usedGpu && mean<=maxMeanChannelError && fraction<=maxSevereFraction;
            gpuCases+=usedGpu;failures+=!ok;
            const char* status=!usedGpu?"CPU_FALLBACK":ok?"WITHIN_DIAGNOSTIC_TOLERANCE":"OUTSIDE_DIAGNOSTIC_TOLERANCE";
            out<<"NSE_B_GPU_CASE="<<(247+i)<<" PLANE="<<plane<<" COMPILE_STATE="<<compileState
               <<" COLD_TO_READY_MS="<<coldMs<<" GPU_TOTAL_MS="<<gpuMs<<" CPU_TOTAL_MS="<<cpuMs
               <<" BACKEND="<<backend<<" MEAN_CHANNEL_ERROR="<<mean<<" SEVERE_FRACTION="<<fraction
               <<" MAX_CHANNEL_ERROR="<<worst<<" DIFFERENT_PIXELS="<<different<<" STATUS="<<status<<'\n';
            csv<<(247+i)<<','<<plane<<','<<width<<','<<height<<','<<compileState<<','<<coldMs<<','
               <<gpuMs<<','<<cpuMs<<','<<csvQuote(backend)<<','<<mean<<','<<fraction<<','<<worst<<','
               <<different<<','<<status<<'\n';
        }
    }
    for(int i=8;i<10;++i) {
        out<<"NSE_B_GPU_CASE="<<(247+i)<<" STATUS=CPU_SAFE_UNSUPPORTED"
           <<" REASON=FP32_ROOT_PRECISION\n";
        csv<<(247+i)<<",-1,"<<width<<','<<height
           <<",0,0,0,0,\"CPU / FP32 root precision\",0,0,0,0,CPU_SAFE_UNSUPPORTED\n";
    }
    csv.flush();if(!csv)throw std::runtime_error("Cannot finish NSE-B GPU benchmark CSV");
    out<<"NSE_B_GPU_BENCHMARK="<<(failures?"FAIL":"PASS")<<" GPU_CASES="<<gpuCases
       <<" CASES=16 CPU_SAFE_CANDIDATES=2 FAILURES="<<failures<<" CSV=nse_gpu_benchmark.csv\n";
    return failures?1:0;
}
}
