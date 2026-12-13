@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not "%~1"=="" exit /b 2
set "cc=%FRAKTAL_CC%"
if not defined cc if exist "C:\msys64\ucrt64\bin\gcc.exe" set "cc=C:\msys64\ucrt64\bin\gcc.exe"
if not defined cc set "cc=gcc.exe"
for %%C in ("%cc%") do if exist "%%~fC" set "PATH=%%~dpC;%PATH%"
pushd "%~dp0..\.." || exit /b 1
set "out=build\zeta-checkpoint-files-%RANDOM%-%RANDOM%"
mkdir "%out%" || goto failed_dir
echo Output: %CD%\%out%
"%cc%" -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror "%~dp0test_zeta_checkpoint_files.c" -o "%out%\test_zeta_checkpoint_files.exe" > "%out%\build.txt" 2>&1
if errorlevel 1 goto failed_compile
pushd "%out%" || goto failed_dir
test_zeta_checkpoint_files.exe > results.txt 2>&1
set "rc=%errorlevel%"
type results.txt
popd
if "%rc%"=="0" echo COMPLETE: %CD%\%out%
if not "%rc%"=="0" echo FAILED: %CD%\%out% 1>&2
popd
exit /b %rc%
:failed_compile
type "%out%\build.txt" 1>&2
:failed_dir
popd
exit /b 1
