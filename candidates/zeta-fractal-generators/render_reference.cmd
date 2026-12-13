@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~4"=="" exit /b 2
set "depth=%~1"
if not defined depth set "depth=9"
set "tick=%~2"
set "bend=%~3"
if not defined tick if defined bend exit /b 2
if not defined bend set "bend=256"
set "cc=%FRAKTAL_CC%"
if not defined cc if exist "C:\msys64\ucrt64\bin\gcc.exe" set "cc=C:\msys64\ucrt64\bin\gcc.exe"
if not defined cc set "cc=gcc.exe"
for %%C in ("%cc%") do if exist "%%~fC" set "PATH=%%~dpC;%PATH%"
pushd "%~dp0..\.." || exit /b 1
set "out=build\zeta-reference-%RANDOM%-%RANDOM%"
mkdir "%out%" || goto failed_root
pushd "%out%" || goto failed_root
echo Output: %CD%
"%cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror "%~dp0reference_renderer.c" -lm -o reference_renderer.exe
if errorlevel 1 goto failed_output
if defined tick (
    reference_renderer.exe "%depth%" "%tick%" "%bend%"
) else (
    reference_renderer.exe "%depth%"
)
if errorlevel 1 goto failed_output
echo COMPLETE: %CD%
popd
popd
exit /b 0
:failed_output
echo FAILED: retained diagnostics and any partial output in %CD% 1>&2
popd
:failed_root
popd
exit /b 1
