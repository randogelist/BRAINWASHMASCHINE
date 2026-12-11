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
"%qft_cc%" %qft_flags% test_reference.c -o build\ozi_upfs_exact_clock_test.exe
if errorlevel 1 exit /b 1
build\ozi_upfs_exact_clock_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% test_gram.c -o build\ozi_upfs_exact_gram_test.exe
if errorlevel 1 exit /b 1
build\ozi_upfs_exact_gram_test.exe
if errorlevel 1 exit /b 1
"%qft_cc%" %qft_flags% test_split_fourier.c -o build\ozi_upfs_split_fourier_test.exe
if errorlevel 1 exit /b 1
build\ozi_upfs_split_fourier_test.exe
if errorlevel 1 exit /b 1
echo BUILD_OK OZI_UPSF_EXACT_CLOCK_GRAM_AND_SPLIT_FOURIER
exit /b 0
