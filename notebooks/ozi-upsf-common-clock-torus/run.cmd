@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
call build.cmd
if errorlevel 1 exit /b 1
if not exist output mkdir output
if not exist output exit /b 1
build\qft_torus_clock_notebook.exe "output\ozi_upfs_common_clock_1080.bmp" "output\ozi_upfs_common_clock_1080.tsv"
if errorlevel 1 exit /b 1
echo RUN_COMPLETE %CD%\output\ozi_upfs_common_clock_1080.bmp
if /i not "%QFT_NO_OPEN%"=="1" start "" "%CD%\output\ozi_upfs_common_clock_1080.bmp"
exit /b 0
