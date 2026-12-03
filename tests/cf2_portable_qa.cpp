#include "frk_extra_tests.hpp"
#include "native_control_updates_tests.hpp"
#include "render_worker_tests.hpp"
#include "audio_circle_tests.hpp"
#include "audio_circle_cache_tests.hpp"
#include "slider_circle_tests.hpp"
#include "audio_frame_cache_tests.hpp"
#include "gpu_cache_plan_tests.hpp"
#include "prerender_batch_tests.hpp"
#include <iostream>
int main(){bool ok=true;auto run=[&](bool r){ok=r&&ok;};run(frk_extra_tests::run(std::cout));run(native_control_updates_tests::run(std::cout));run(render_worker_tests::run(std::cout));run(audio_circle_tests::run(std::cout));run(audio_circle_cache_tests::run(std::cout));run(slider_circle_tests::run(std::cout));run(audio_frame_cache_tests::run(std::cout));run(gpu_cache_plan_tests::run(std::cout));run(prerender_batch_tests::run(std::cout));return ok?0:1;}
