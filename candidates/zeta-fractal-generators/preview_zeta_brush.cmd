@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~2"=="" goto usage
set "restore="
set "input="
if /i "%~x1"==".zck" (
    set "restore=1"
    set "input=%~f1"
)
if defined restore goto check_input
set "id=%~1"
if not defined id set "id=01"
set "valid="
for %%I in (01 02 03 04 05 06 08 09 10 11 12 13 14) do if "%id%"=="%%I" set "valid=1"
if not defined valid goto usage
goto select_compiler
:check_input
if not exist "%input%" goto usage
:select_compiler
set "cc=%FRAKTAL_CC%"
if not defined cc if exist "C:\msys64\ucrt64\bin\gcc.exe" set "cc=C:\msys64\ucrt64\bin\gcc.exe"
if not defined cc set "cc=gcc.exe"
for %%C in ("%cc%") do if exist "%%~fC" set "PATH=%%~dpC;%PATH%"
if not exist "%SystemRoot%\System32\amdhip64_7.dll" goto missing_hip
if not exist "%SystemRoot%\System32\amd_comgr_3.dll" goto missing_hip
pushd "%~dp0..\.." || exit /b 1
set "out=build\zeta-brush-preview-%RANDOM%-%RANDOM%"
mkdir "%out%" || goto failed_dir
echo Output: %CD%\%out%
"%cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -DZETA_INTERACTIVE_PREVIEW "%~dp0pixel_hip_bench.c" visual\bench_hip_compile.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -lgdi32 -luser32 -o "%out%\zeta_brush_preview.exe" > "%out%\brush_preview_build.txt" 2>&1
if errorlevel 1 goto failed_brush_preview_build
if defined restore goto restore_session
"%cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -DZETA_PIXEL_REFERENCE "%~dp0reference_renderer.c" -lm -o "%out%\rgb565_reference.exe" > "%out%\reference_build.txt" 2>&1
if errorlevel 1 goto failed_ref_build
pushd "%out%" || goto failed_dir
rgb565_reference.exe 9 0 256 > reference_results.txt 2>&1
set "rc=%errorlevel%"
popd
if not "%rc%"=="0" goto failed_reference
"%out%\zeta_brush_preview.exe" --brush-preview "%CD%\%out%\zeta-%id%-base.bmp" "%CD%\%out%" > "%out%\brush_preview_results.txt" 2>&1
set "rc=%errorlevel%"
goto finish
:restore_session
"%out%\zeta_brush_preview.exe" --brush-restore "%input%" "%CD%\%out%" > "%out%\brush_preview_results.txt" 2>&1
set "rc=%errorlevel%"
:finish
type "%out%\brush_preview_results.txt"
if "%rc%"=="0" echo BRUSH PREVIEW CLOSED: %CD%\%out%
if not "%rc%"=="0" echo BRUSH PREVIEW FAILED: %CD%\%out%\brush_preview_results.txt 1>&2
popd
exit /b %rc%
:failed_ref_build
type "%out%\reference_build.txt" 1>&2
goto failed_dir
:failed_brush_preview_build
type "%out%\brush_preview_build.txt" 1>&2
goto failed_dir
:failed_reference
type "%out%\reference_results.txt" 1>&2
:failed_dir
popd
exit /b 1
:missing_hip
echo AMD HIP 7 / COMGR 3 runtime DLLs are required. No fallback. 1>&2
exit /b 2
:usage
echo Usage: preview_zeta_brush.cmd [01-06 or 08-14 or existing checkpoint.zck] 1>&2
exit /b 2
