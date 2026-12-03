@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "qft_cc=%FRAKTAL_CC%"
if not defined qft_cc if exist "C:\msys64\ucrt64\bin\gcc.exe" set "qft_cc=C:\msys64\ucrt64\bin\gcc.exe"
if not defined qft_cc set "qft_cc=gcc.exe"
for %%C in ("%qft_cc%") do if exist "%%~fC" set "PATH=%%~dpC;%PATH%"
if not exist build mkdir build
if not exist build exit /b 1
set "qft_flags=-std=c17 -O2 -Wall -Wextra -Wpedantic -Werror"
if /i "%~1"=="bench" goto benchmark
if /i "%~1"=="test" goto test
"%qft_cc%" %qft_flags% logic\main.c logic\qft_critical_dual.c logic\qft_batch.c -o build\qft_logic.exe
exit /b %errorlevel%
:test
"%qft_cc%" %qft_flags% logic\test.c logic\qft_critical_dual.c logic\qft_batch.c -o build\qft_logic_test.exe
if errorlevel 1 exit /b 1
build\qft_logic_test.exe
exit /b %errorlevel%
:benchmark
if "%~2"=="" goto bench_build
for %%T in (1 2 4 8 16 32 64 128 256) do if "%~2"=="%%T" (
    set "qft_flags=%qft_flags% -DQFT_BATCH_TILE=%%T"
    goto bench_build
)
echo Expected tile size 1, 2, 4, 8, 16, 32, 64, 128 or 256. 1>&2
exit /b 2
:bench_build
call :test 1>&2
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% -DQFT_BENCH_PROFILE -c logic\qft_critical_dual.c -o build\qft_profile.o
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% logic\bench.c logic\qft_critical_dual.c logic\qft_batch.c build\qft_profile.o -o build\qft_bench.exe
if errorlevel 1 exit /b 1
build\qft_bench.exe
exit /b %errorlevel%
