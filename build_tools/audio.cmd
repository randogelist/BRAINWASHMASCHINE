@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem WORKFLOW[WF07]: exact preprocessed C input covers transitive headers and macro values.
rem Preserve C11/O2 and finite-value handling: no fast-math in either phase.
set "fraktal_audio_name=%~1"
if "%fraktal_audio_name%"=="" exit /b 1
set "fraktal_audio_base=build_tools\cache\%fraktal_audio_name%"
if exist "%fraktal_audio_base%.i" del /q "%fraktal_audio_base%.i"
if exist "%fraktal_audio_base%.i" goto fail
"%fraktal_cxx%" -x c -std=c11 -O2 -E "src\%fraktal_audio_name%.c" -o "%fraktal_audio_base%.i" >>"build.log" 2>&1
if errorlevel 1 goto fail
if not exist "%fraktal_audio_base%.i" goto fail
"%fraktal_cache_exe%" object-key "build_tools\cache\audio-toolchain.key" "%fraktal_audio_base%.i" "build_tools\audio.cmd" >"%fraktal_audio_base%.key" 2>>"build.log"
if errorlevel 1 goto fail
"%fraktal_cache_exe%" verify "%fraktal_audio_base%.key" "fraktal-%fraktal_audio_name%.o" "%fraktal_audio_base%.receipt" >>"build.log" 2>&1
set "fraktal_audio_result=%errorlevel%"
if "%fraktal_audio_result%"=="0" goto hit
if not "%fraktal_audio_result%"=="1" goto fail
rem Compile precisely the bytes used for the key; no second preprocessing pass.
if exist "%fraktal_audio_base%.tmp.o" del /q "%fraktal_audio_base%.tmp.o"
if exist "%fraktal_audio_base%.tmp.o" goto fail
"%fraktal_cxx%" -x cpp-output -std=c11 -O2 -c "%fraktal_audio_base%.i" -o "%fraktal_audio_base%.tmp.o" >>"build.log" 2>&1
if errorlevel 1 goto fail
if not exist "%fraktal_audio_base%.tmp.o" goto fail
"%fraktal_cache_exe%" seal "%fraktal_audio_base%.key" "%fraktal_audio_base%.tmp.o" >"%fraktal_audio_base%.receipt.tmp" 2>>"build.log"
if errorlevel 1 goto fail
move /y "%fraktal_audio_base%.tmp.o" "fraktal-%fraktal_audio_name%.o" >nul
if errorlevel 1 goto fail
move /y "%fraktal_audio_base%.receipt.tmp" "%fraktal_audio_base%.receipt" >nul
if errorlevel 1 goto fail
>>"build.log" echo AUDIO_OBJECT=COMPILED NAME=%fraktal_audio_name%
exit /b 0
:hit
>>"build.log" echo AUDIO_OBJECT=CACHED NAME=%fraktal_audio_name%
exit /b 0
:fail
>>"build.log" echo AUDIO_OBJECT=FAIL NAME=%fraktal_audio_name%
exit /b 1
