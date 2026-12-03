@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "fraktal_run_dir=%~dp0"
pushd "%fraktal_run_dir%"
if errorlevel 1 goto folder_error

echo LAUNCHER=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_36
echo DEFAULT_SCREEN=MAIN_CATALOGUE_QFT_SELECTED
rem WORKFLOW[WF07]: Validate current compiler selection before executable reuse.
if not exist "build_tools\prepare.cmd" goto cache_error
call ".\build_tools\prepare.cmd"
if errorlevel 1 goto cache_error
if not exist "fraktalfaktur.exe" goto build
if not exist "fraktalfaktur-qft-structure-v0.3.36.ok" goto build
if not exist "fraktal-qft-structure-v0.3.36-sources.sig" goto build
rem WORKFLOW[WF07]: Keys cover project bytes, compiler components/specs/native ISA.
rem External C++ SDK header/library changes require explicit build.cmd.
rem The receipt also verifies published executable bytes.
rem WORKFLOW[WF08]: workflow_check.cmd remains an independent catalogue gate.
"%fraktal_cache_exe%" source-key "." "%fraktal_cxx%" "%fraktal_compiler_info%" >"fraktal-qft-structure-v0.3.36-sources.check.tmp"
if errorlevel 1 goto cache_error
"%fraktal_cache_exe%" verify "fraktal-qft-structure-v0.3.36-sources.check.tmp" "fraktalfaktur.exe" "fraktal-qft-structure-v0.3.36-sources.sig"
set "fraktal_cache_exit=%errorlevel%"
del /q "fraktal-qft-structure-v0.3.36-sources.check.tmp" >nul 2>nul
if "%fraktal_cache_exit%"=="1" goto build
if not "%fraktal_cache_exit%"=="0" goto cache_error
goto launch

:build
if not exist ".\build.cmd" goto missing_build
call ".\build.cmd"
set "fraktal_exit=%errorlevel%"
if not "%fraktal_exit%"=="0" goto build_error
if not exist "fraktalfaktur.exe" goto missing_exe
if not exist "fraktalfaktur-qft-structure-v0.3.36.ok" goto missing_exe

:launch
rem The application resolves configuration, environment and explicit options.
".\fraktalfaktur.exe" %*
set "fraktal_exit=%errorlevel%"

:launch_done
popd
exit /b %fraktal_exit%

:build_error
echo ERROR: Build or mathematical self-test failed. The runner was not launched.
echo Read build.log for the compiler or test result.
if exist "build.log" echo BUILD_LOG=build.log
popd
exit /b %fraktal_exit%

:missing_build
echo ERROR: build.cmd is missing. Extract the complete ZIP and retry.
popd
exit /b 1

:missing_exe
echo ERROR: Build success marker or executable is missing.
popd
exit /b 1

:cache_error
echo ERROR: Cannot validate source, executable or compiler inputs. Runner not launched.
echo DETAILS=build_tools\cache\prepare.log
if exist "fraktal-qft-structure-v0.3.36-sources.check.tmp" del /q "fraktal-qft-structure-v0.3.36-sources.check.tmp" >nul 2>nul
popd
exit /b 1

:folder_error
echo ERROR: Cannot open the extracted runner folder.
echo Folder: "%fraktal_run_dir%"
exit /b 1
