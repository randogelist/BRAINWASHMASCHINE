@echo off
setlocal
pushd "%~dp0" || exit /b 1
if not exist build mkdir build
set "PATH=C:\msys64\ucrt64\bin;%PATH%"
set "CFLAGS=-O2 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off -std=c17"
if /I "%~1"=="gui" goto ui
gcc %CFLAGS% visual\test_zg_gallery_frames.c visual\bench_hip.c visual\bench_hip_compile.c "%SystemRoot%\System32\amdhip64_7.dll" "%SystemRoot%\System32\amd_comgr_3.dll" -lwindowscodecs -lole32 -luuid -o build\test_zg_gallery_frames.exe || exit /b 1
build\test_zg_gallery_frames.exe %~1
exit /b %errorlevel%
:ui
if not exist build\qft_explorer.exe exit /b 2
gcc %CFLAGS% -municode visual\test_zg_gallery.c -o build\qft_gallery_gui_test.exe || exit /b 1
build\qft_gallery_gui_test.exe
exit /b %errorlevel%
