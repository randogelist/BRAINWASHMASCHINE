@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~2"=="" exit /b 2
set "input="
if not "%~1"=="" set "input=%~f1"
if defined input if not exist "%input%" (
    echo Missing RGB565 reference BMP. 1>&2
    exit /b 2
)
set "cc=%FRAKTAL_CC%"
if not defined cc if exist "C:\msys64\ucrt64\bin\gcc.exe" set "cc=C:\msys64\ucrt64\bin\gcc.exe"
if not defined cc set "cc=gcc.exe"
for %%C in ("%cc%") do if exist "%%~fC" set "PATH=%%~dpC;%PATH%"
if not exist "%SystemRoot%\System32\amdhip64_7.dll" goto missing_hip
if not exist "%SystemRoot%\System32\amd_comgr_3.dll" goto missing_hip
pushd "%~dp0..\.." || exit /b 1
set "out=build\zeta-hip-%RANDOM%-%RANDOM%"
mkdir "%out%" || goto failed_dir
echo Output: %CD%\%out%
"%cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror "%~dp0pixel_hip_bench.c" visual\bench_hip_compile.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -o "%out%\pixel_hip_bench.exe" > "%out%\build.txt" 2>&1
if errorlevel 1 goto failed_compile
if defined input (
    "%out%\pixel_hip_bench.exe" "%input%" > "%out%\results.txt" 2>&1
) else (
    "%out%\pixel_hip_bench.exe" > "%out%\results.txt" 2>&1
)
set "rc=%errorlevel%"
type "%out%\results.txt"
if "%rc%"=="0" echo COMPLETE: %CD%\%out%
if not "%rc%"=="0" echo FAILED OR DEADLINE MISSED: %CD%\%out% 1>&2
popd
exit /b %rc%
:failed_compile
type "%out%\build.txt" 1>&2
echo COMPILATION FAILED: %CD%\%out% 1>&2
:failed_dir
popd
exit /b 1
:missing_hip
echo AMD HIP 7 / COMGR 3 runtime DLLs are required. No fallback. 1>&2
exit /b 2
