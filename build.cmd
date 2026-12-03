@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0" || exit /b 1
set "qft_cc=%FRAKTAL_CC%"
if not defined qft_cc if exist "C:\msys64\ucrt64\bin\gcc.exe" set "qft_cc=C:\msys64\ucrt64\bin\gcc.exe"
if not defined qft_cc set "qft_cc=gcc.exe"
for %%C in ("%qft_cc%") do if exist "%%~fC" set "PATH=%%~dpC;%PATH%"
if not exist build mkdir build
if not exist build exit /b 1
if /i "%~1"=="test" goto test
"%qft_cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror logic\main.c logic\qft_critical_dual.c -o build\qft_logic.exe
exit /b %errorlevel%
:test
"%qft_cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror logic\test.c logic\qft_critical_dual.c -o build\qft_logic_test.exe
if errorlevel 1 exit /b 1
build\qft_logic_test.exe
exit /b %errorlevel%
