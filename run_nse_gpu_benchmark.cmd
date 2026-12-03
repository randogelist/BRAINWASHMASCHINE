@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
call ".\run.cmd" --nse-gpu-benchmark
set "nse_bench_exit=%errorlevel%"
echo NSE_B_BENCHMARK_EXIT=%nse_bench_exit%
if exist "nse_gpu_benchmark.csv" echo NSE_B_BENCHMARK_CSV=%CD%\nse_gpu_benchmark.csv
popd
exit /b %nse_bench_exit%
