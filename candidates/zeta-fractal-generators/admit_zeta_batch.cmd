@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" (
    echo Usage: admit_zeta_batch.cmd 1>&2
    exit /b 2
)
set "cc=%FRAKTAL_CC%"
if not defined cc if exist "C:\msys64\ucrt64\bin\gcc.exe" set "cc=C:\msys64\ucrt64\bin\gcc.exe"
if not defined cc set "cc=gcc.exe"
for %%C in ("%cc%") do if exist "%%~fC" set "PATH=%%~dpC;%PATH%"
if not exist "%SystemRoot%\System32\amdhip64_7.dll" goto missing_hip
if not exist "%SystemRoot%\System32\amd_comgr_3.dll" goto missing_hip
pushd "%~dp0..\.." || exit /b 1
set "out=build\zeta-admission-%RANDOM%-%RANDOM%"
mkdir "%out%" || goto failed_dir
echo Output: %CD%\%out%
"%cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -DZETA_PIXEL_REFERENCE "%~dp0reference_renderer.c" -lm -o "%out%\rgb565_reference.exe" > "%out%\reference_build.txt" 2>&1
if errorlevel 1 goto failed_ref_build
"%cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror "%~dp0pixel_hip_bench.c" visual\bench_hip_compile.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -o "%out%\pixel_hip_bench.exe" > "%out%\hip_build.txt" 2>&1
if errorlevel 1 goto failed_hip_build
pushd "%out%" || goto failed_dir
rgb565_reference.exe 9 128 256 > reference_results.txt 2>&1
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" goto failed_reference
type "%out%\reference_results.txt"
"%out%\pixel_hip_bench.exe" --batch "%CD%\%out%" > "%out%\hip_results.txt" 2>&1
set "rc=%errorlevel%"
findstr /b /c:"DEVICE" /c:"INDEX_PARITY_PASS" /c:"EXPORTED_BMP_PARITY_PASS" /c:"SOURCE_BUDGET" /c:"RGB565_PARITY_PASS" /c:"TRANSPORT_BUDGET" "%out%\hip_results.txt"
if "%rc%"=="0" echo BATCH WORK CHECK COMPLETE: %CD%\%out%
if not "%rc%"=="0" echo BATCH FAILED OR DEADLINE MISSED: %CD%\%out%\hip_results.txt 1>&2
popd
exit /b %rc%
:failed_reference
type "%out%\reference_results.txt" 1>&2
echo REFERENCE FAILED: %CD%\%out% 1>&2
goto failed_dir
:failed_ref_build
type "%out%\reference_build.txt" 1>&2
goto failed_dir
:failed_hip_build
type "%out%\hip_build.txt" 1>&2
:failed_dir
popd
exit /b 1
:missing_hip
echo AMD HIP 7 / COMGR 3 runtime DLLs are required. No fallback. 1>&2
exit /b 2
