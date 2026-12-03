@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "fraktal_build_dir=%~dp0"
pushd "%fraktal_build_dir%"
if errorlevel 1 goto folder_error

echo BUILD=ENTER VERSION=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_36
set "fraktal_exit=1"
set "fraktal_cxx="
rem WORKFLOW[WF07]: Audio objects use content keys; the C++ runner still rebuilds.
rem Explicit build.cmd refreshes external C++ SDK/header/static-library changes.
rem workflow_check.cmd is a separate catalogue gate; it does not replace tests.
rem Invalidate the receipt before any action that can fail.
if exist "fraktalfaktur-qft-structure-v0.3.36.ok" del /q "fraktalfaktur-qft-structure-v0.3.36.ok"
if exist "fraktalfaktur-qft-structure-v0.3.36.ok" goto marker_error
if exist "fraktalfaktur-build.exe" del /q "fraktalfaktur-build.exe"
if exist "fraktalfaktur-build.exe" goto temp_error
if not exist "src\amp_native.cpp" goto source_error

rem Shared selection validates the current compiler before cache use.
if not exist "build_tools\prepare.cmd" goto cache_error
call ".\build_tools\prepare.cmd"
if errorlevel 1 goto cache_error
>"build.log" echo PACKAGE=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_36
if errorlevel 1 goto log_error
>>"build.log" echo COMPILER="%fraktal_cxx%"
type "%fraktal_compiler_info%" >>"build.log"
"%fraktal_cache_exe%" source-key "." "%fraktal_cxx%" "%fraktal_compiler_info%" >"build_tools\cache\source-before.key" 2>>"build.log"
if errorlevel 1 goto cache_error
rem Reuse one compiler-only snapshot across the five audio object decisions.
"%fraktal_cache_exe%" toolchain-key "%fraktal_cxx%" "%fraktal_compiler_info%" >"build_tools\cache\audio-toolchain.key" 2>>"build.log"
if errorlevel 1 goto cache_error

echo BUILD=START VERSION=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_36
echo COMPILER="%fraktal_cxx%"
echo PROFILE=NATIVE_CPU_STATIC_RUNTIME
echo Build output is being written to build.log. Please wait.
rem Compile the audio capture and DSP implementation as C with the same
rem native MinGW toolchain. No fast-math: preserve finite-value handling.
for %%S in (audio_capture dsp bass audio_bridge audio_signal_tests) do (
  call ".\build_tools\audio.cmd" %%S
  if errorlevel 1 (
    set "fraktal_exit=1"
    goto compile_error
  )
)
"%fraktal_cxx%" -std=c++17 -O3 -march=native -mtune=native -static -static-libgcc -static-libstdc++ -municode -o "fraktalfaktur-build.exe" "src\amp_native.cpp" fraktal-audio_bridge.o fraktal-audio_capture.o fraktal-dsp.o fraktal-bass.o fraktal-audio_signal_tests.o -ld3d11 -ld3dcompiler -ldxgi -lgdi32 -luser32 -lcomdlg32 -lshell32 -lole32 -luuid -lwinmm >>"build.log" 2>&1
set "fraktal_exit=%errorlevel%"
if not "%fraktal_exit%"=="0" goto compile_error
if not exist "fraktalfaktur-build.exe" goto output_error
rem WORKFLOW[WF08]: Preserve compile - CPU tests - GPU tests - temporary EXE publication.
rem Original catalogue GPU failures still prevent publication.
rem QFT GPU tests gate GPU admission; its complete CPU renderer remains available.
echo SELF_TEST=START
".\fraktalfaktur-build.exe" --self-test >>"build.log" 2>&1
set "fraktal_exit=%errorlevel%"
if not "%fraktal_exit%"=="0" goto test_error
echo SELF_TEST=PASS
echo QFT_SELF_TEST=START
".\fraktalfaktur-build.exe" --qft-self-test >>"build.log" 2>&1
set "fraktal_exit=%errorlevel%"
if not "%fraktal_exit%"=="0" goto qft_test_error
echo QFT_SELF_TEST=PASS
echo GPU_SELF_TEST=START
".\fraktalfaktur-build.exe" --gpu-self-test >>"build.log" 2>&1
set "fraktal_exit=%errorlevel%"
if "%fraktal_exit%"=="2" goto gpu_unavailable
if not "%fraktal_exit%"=="0" goto gpu_test_error
echo GPU_SELF_TEST=PASS
goto tests_done
:gpu_unavailable
echo GPU_SELF_TEST=UNAVAILABLE - CPU fallback remains available.
set "fraktal_exit=0"
:tests_done
echo QFT_GPU_SELF_TEST=START
".\fraktalfaktur-build.exe" --qft-gpu-self-test >>"build.log" 2>&1
set "fraktal_exit=%errorlevel%"
if "%fraktal_exit%"=="2" goto qft_gpu_unavailable
if not "%fraktal_exit%"=="0" goto qft_gpu_rejected
echo QFT_GPU_SELF_TEST=PASS
goto qft_tests_done
:qft_gpu_unavailable
echo QFT_GPU_SELF_TEST=UNAVAILABLE - CPU fallback available.
set "fraktal_exit=0"
goto qft_tests_done
:qft_gpu_rejected
echo QFT_GPU_ADMISSION=REJECTED - CPU fallback available. Details: build.log
rem Runtime independently repeats admission before any QFT GPU rendering.
set "fraktal_exit=0"
:qft_tests_done
rem Refuse publication if tracked source/compiler inputs changed during this build.
"%fraktal_cache_exe%" source-key "." "%fraktal_cxx%" "%fraktal_compiler_info%" >"build_tools\cache\source-after.key" 2>>"build.log"
if errorlevel 1 goto cache_error
fc /b "build_tools\cache\source-before.key" "build_tools\cache\source-after.key" >nul 2>nul
if errorlevel 1 goto source_changed
"%fraktal_cache_exe%" seal "build_tools\cache\source-before.key" "fraktalfaktur-build.exe" >"build_tools\cache\runner-receipt.tmp" 2>>"build.log"
if errorlevel 1 goto cache_error
move /y "fraktalfaktur-build.exe" "fraktalfaktur.exe" >nul
if errorlevel 1 goto replace_error
move /y "build_tools\cache\runner-receipt.tmp" "fraktal-qft-structure-v0.3.36-sources.sig" >nul
if errorlevel 1 goto marker_error
>"fraktalfaktur-qft-structure-v0.3.36.ok" echo FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_36
if errorlevel 1 goto marker_error
if not exist "fraktalfaktur-qft-structure-v0.3.36.ok" goto marker_error
>>"build.log" echo BUILD=PASS VERSION=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_36
echo BUILD=PASS VERSION=FRAKTALFAKTUR_QFT_STRUCTURE_NATIVE_v0_3_36
popd
exit /b 0

:source_changed
echo BUILD=FAIL INPUTS_CHANGED_DURING_BUILD
echo Retry build.cmd after source edits have finished.
goto fail_one

:cache_error
echo BUILD=FAIL CACHE_INPUT_OR_TOOLCHAIN_ERROR
echo Read build_tools\cache\prepare.log and build.log for details.
goto fail_one

:compile_error
echo BUILD=FAIL
echo ERROR: Your compiler returned exit code %fraktal_exit%.
type "build.log"
goto fail

:test_error
echo SELF_TEST=FAIL
echo ERROR: Bundled mathematical checks returned exit code %fraktal_exit%.
type "build.log"
goto fail

:gpu_test_error
echo GPU_SELF_TEST=FAIL
echo ERROR: GPU shader or short-orbit comparison failed. Read the details below.
type "build.log"
goto fail

:qft_test_error
echo QFT_SELF_TEST=FAIL
type "build.log"
goto fail

:source_error
echo ERROR: src\amp_native.cpp is missing. Extract the complete ZIP and retry.
goto fail_one

:temp_error
echo ERROR: Cannot remove a previous temporary executable.
echo Close the runner and check this folder is writable, then retry.
goto fail_one

:output_error
echo ERROR: The compiler returned success but produced no executable.
goto fail_one

:replace_error
echo ERROR: Cannot replace fraktalfaktur.exe.
echo Close every runner window and check this folder is writable, then retry.
goto fail_one

:marker_error
echo ERROR: Cannot update the build cache or success marker.
echo Check this folder is writable, then retry.
goto fail_one

:log_error
echo ERROR: Cannot write build.log. Check this folder is writable, then retry.
goto fail_one

:fail_one
set "fraktal_exit=1"
:fail
if exist "fraktalfaktur-build.exe" del /q "fraktalfaktur-build.exe" >nul 2>nul
if exist "fraktal-lab-gpu-target.tmp" del /q "fraktal-lab-gpu-target.tmp" >nul 2>nul
if exist "fraktalfaktur-qft-structure-v0.3.36.ok" del /q "fraktalfaktur-qft-structure-v0.3.36.ok" >nul 2>nul
popd
exit /b %fraktal_exit%

:folder_error
echo ERROR: Cannot open the extracted runner folder.
echo Folder: "%fraktal_build_dir%"
exit /b 1
