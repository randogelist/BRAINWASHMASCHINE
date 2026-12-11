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
"%qft_cc%" %qft_flags% test.c -lm -o build\qft_torus_clock_test.exe
if errorlevel 1 exit /b 1
build\qft_torus_clock_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% notebook.c -lm -o build\qft_torus_clock_notebook.exe
if errorlevel 1 exit /b 1
echo BUILD_OK OZI_UPSF_COMMON_CLOCK_NOTEBOOK
exit /b 0
