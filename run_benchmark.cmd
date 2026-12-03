@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0"
if errorlevel 1 exit /b 1
set "bench_cxx="
if defined FRAKTAL_CXX set "bench_cxx=%FRAKTAL_CXX:"=%"
if defined bench_cxx goto compiler_ready
if exist "C:\msys64\ucrt64\bin\g++.exe" set "bench_cxx=C:\msys64\ucrt64\bin\g++.exe"
if defined bench_cxx goto compiler_ready
if exist "D:\msys64\ucrt64\bin\g++.exe" set "bench_cxx=D:\msys64\ucrt64\bin\g++.exe"
if defined bench_cxx goto compiler_ready
for /f "delims=" %%G in ('where g++.exe 2^>nul') do if not defined bench_cxx set "bench_cxx=%%G"
if defined bench_cxx goto compiler_ready
if exist "C:\msys64\mingw64\bin\g++.exe" set "bench_cxx=C:\msys64\mingw64\bin\g++.exe"
if defined bench_cxx goto compiler_ready
if exist "D:\msys64\mingw64\bin\g++.exe" set "bench_cxx=D:\msys64\mingw64\bin\g++.exe"
if defined bench_cxx goto compiler_ready
echo BENCHMARK=FAIL No installed g++ found. Set FRAKTAL_CXX to the compiler path.
popd
exit /b 1

:compiler_ready
if not exist "%bench_cxx%" goto compiler_error
for %%G in ("%bench_cxx%") do set "bench_compiler_dir=%%~dpG"
set "PATH=%bench_compiler_dir%;%PATH%"
(
for /r "src" %%F in (*.cpp *.hpp *.h *.inl) do @echo "%%~fF" %%~zF "%%~tF"
for %%F in ("run_benchmark.cmd" "%bench_cxx%") do @echo "%%~fF" %%~zF "%%~tF"
) >"catalogue-benchmark-sources.check.tmp"
if errorlevel 1 goto build_error
if not exist "catalogue-benchmark.exe" goto build
if not exist "catalogue-benchmark-sources.sig" goto build
fc /b "catalogue-benchmark-sources.sig" "catalogue-benchmark-sources.check.tmp" >nul 2>nul
if not errorlevel 1 goto launch

:build
echo BENCHMARK_BUILD=START
echo Benchmark compilation output is being written to catalogue-benchmark-build.log.
"%bench_cxx%" -std=c++17 -O3 -march=native -mtune=native -static -static-libgcc -static-libstdc++ -pthread -o "catalogue-benchmark.tmp.exe" "src\catalogue_benchmark.cpp" >"catalogue-benchmark-build.log" 2>&1
if errorlevel 1 goto build_error
if not exist "catalogue-benchmark.tmp.exe" goto build_error
move /y "catalogue-benchmark.tmp.exe" "catalogue-benchmark.exe" >nul
if errorlevel 1 goto build_error
move /y "catalogue-benchmark-sources.check.tmp" "catalogue-benchmark-sources.sig" >nul
if errorlevel 1 goto build_error
echo BENCHMARK_BUILD=PASS

:launch
if exist "catalogue-benchmark-sources.check.tmp" del /q "catalogue-benchmark-sources.check.tmp" >nul 2>nul
".\catalogue-benchmark.exe" %*
set "bench_status=%errorlevel%"
popd
exit /b %bench_status%

:compiler_error
echo BENCHMARK=FAIL Compiler path does not exist: "%bench_cxx%"
popd
exit /b 1
:build_error
if exist "catalogue-benchmark.tmp.exe" del /q "catalogue-benchmark.tmp.exe" >nul 2>nul
if exist "catalogue-benchmark-sources.check.tmp" del /q "catalogue-benchmark-sources.check.tmp" >nul 2>nul
echo BENCHMARK=FAIL Could not build the CPU benchmark.
if exist "catalogue-benchmark-build.log" type "catalogue-benchmark-build.log"
popd
exit /b 1
