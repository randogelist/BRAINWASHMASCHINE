@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not exist build mkdir build
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
set "CFLAGS=-O2 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -std=c17"
for %%T in (zg_phase zg_hankel generators zg_phase_extensions generator_extensions zg_controls) do (
    gcc %CFLAGS% logic\test_%%T.c -o build\cpu_%%T.exe || exit /b 1
    build\cpu_%%T.exe || exit /b 1
)
gcc %CFLAGS% -DZG_HANKEL_EXTENDED logic\test_zg_hankel.c -o build\cpu_zg_hankel_ext.exe || exit /b 1
build\cpu_zg_hankel_ext.exe || exit /b 1
if /I "%~1"=="cpu" exit /b 0
gcc %CFLAGS% visual\test_generators.c visual\bench_hip.c visual\bench_hip_compile.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -lwindowscodecs -lole32 -luuid -o build\test_generators.exe || exit /b 1
set "LOG=build\zg-v3-check.txt"
if "%~1"=="2" set "LOG=build\zg-v3-check-2.txt"
if "%~1"=="3" set "LOG=build\zg-v3-check-3.txt"
build\test_generators.exe %~1 >"%LOG%"
set "exitcode=%errorlevel%"
type "%LOG%"
exit /b %exitcode%