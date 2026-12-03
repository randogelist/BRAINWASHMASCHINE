#pragma once
#include "../src/qft_render.hpp"
#include <ostream>
namespace qft {
inline int runGpuSelfTest(std::ostream& output){
    Renderer renderer;
    return renderer.selfTestGpu(output);
}
}
