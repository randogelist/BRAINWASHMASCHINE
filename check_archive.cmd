@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not exist build mkdir build
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
gcc -O2 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -std=c17 visual\test_archive.c visual\bench_hip.c visual\bench_hip_compile.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -o build\test_archive.exe
if errorlevel 1 exit /b 1
build\test_archive.exe full
exit /b %errorlevel%
