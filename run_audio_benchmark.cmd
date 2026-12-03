@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0"
if errorlevel 1 exit /b 1
set "audio_bench_cxx="
if defined FRAKTAL_CXX set "audio_bench_cxx=%FRAKTAL_CXX:"=%"
if defined audio_bench_cxx goto compiler_ready
if exist "C:\msys64\ucrt64\bin\g++.exe" set "audio_bench_cxx=C:\msys64\ucrt64\bin\g++.exe"
if defined audio_bench_cxx goto compiler_ready
if exist "D:\msys64\ucrt64\bin\g++.exe" set "audio_bench_cxx=D:\msys64\ucrt64\bin\g++.exe"
if defined audio_bench_cxx goto compiler_ready
for /f "delims=" %%G in ('where g++.exe 2^>nul') do if not defined audio_bench_cxx set "audio_bench_cxx=%%G"
if defined audio_bench_cxx goto compiler_ready
if exist "C:\msys64\mingw64\bin\g++.exe" set "audio_bench_cxx=C:\msys64\mingw64\bin\g++.exe"
if defined audio_bench_cxx goto compiler_ready
if exist "D:\msys64\mingw64\bin\g++.exe" set "audio_bench_cxx=D:\msys64\mingw64\bin\g++.exe"
if defined audio_bench_cxx goto compiler_ready
echo AUDIO_BENCHMARK=FAIL No installed g++ found. Set FRAKTAL_CXX to the compiler path.
popd
exit /b 1

:compiler_ready
if not exist "%audio_bench_cxx%" goto build_error
for %%G in ("%audio_bench_cxx%") do set "audio_bench_dir=%%~dpG"
set "PATH=%audio_bench_dir%;%PATH%"
echo AUDIO_BENCHMARK_BUILD=START
"%audio_bench_cxx%" -x c -std=c11 -O2 -static -static-libgcc -static-libstdc++ -o "audio-benchmark.tmp.exe" "src\audio_benchmark.c" "src\dsp.c" "src\bass.c" >"audio-benchmark-build.log" 2>&1
if errorlevel 1 goto build_error
if not exist "audio-benchmark.tmp.exe" goto build_error
move /y "audio-benchmark.tmp.exe" "audio-benchmark.exe" >nul
if errorlevel 1 goto build_error
echo AUDIO_BENCHMARK_BUILD=PASS
".\audio-benchmark.exe" %*
set "audio_bench_exit=%errorlevel%"
popd
exit /b %audio_bench_exit%

:build_error
if exist "audio-benchmark.tmp.exe" del /q "audio-benchmark.tmp.exe" >nul 2>nul
echo AUDIO_BENCHMARK=FAIL Compiler or build failed.
if exist "audio-benchmark-build.log" type "audio-benchmark-build.log"
popd
exit /b 1
