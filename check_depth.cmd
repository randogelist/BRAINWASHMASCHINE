@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not exist build mkdir build
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
set "CFLAGS=-O2 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -std=c17"
gcc %CFLAGS% visual\test_zg_depth.c visual\bench_hip.c visual\bench_hip_compile.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -lwindowscodecs -lole32 -luuid -o build\test_zg_depth.exe || exit /b 1
if /I "%~1"=="sweep" goto sweep
build\test_zg_depth.exe
exit /b %errorlevel%
:sweep
build\test_zg_depth.exe sweep
exit /b %errorlevel%
