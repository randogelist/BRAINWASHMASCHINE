@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem WORKFLOW[WF07]: separate native catalogue gate. Production launch/build is unchanged.
rem WORKFLOW[WF08]: No baseline generation. Invoke --allow-append only for an authorized addition.
rem Release gate: 441 total, frozen legacy 326 plus 115 pinned release identities.
set "workflow_root=%~dp0"
pushd "%workflow_root%"
if errorlevel 1 goto folder_error
set "workflow_exit=1"
set "workflow_cxx="
if not exist "workflow\check.cpp" goto source_error
if not exist "workflow\legacy_catalogue.tsv" goto baseline_error
if not exist "workflow\build" mkdir "workflow\build"
if not exist "workflow\build" goto output_error
if defined FRAKTAL_CXX goto override
if exist "C:\msys64\ucrt64\bin\g++.exe" set "workflow_cxx=C:\msys64\ucrt64\bin\g++.exe"
if defined workflow_cxx goto compiler_ready
if exist "D:\msys64\ucrt64\bin\g++.exe" set "workflow_cxx=D:\msys64\ucrt64\bin\g++.exe"
if defined workflow_cxx goto compiler_ready
for /f "delims=" %%G in ('where g++.exe 2^>nul') do if not defined workflow_cxx set "workflow_cxx=%%G"
if defined workflow_cxx goto compiler_ready
if exist "C:\msys64\mingw64\bin\g++.exe" set "workflow_cxx=C:\msys64\mingw64\bin\g++.exe"
if defined workflow_cxx goto compiler_ready
if exist "D:\msys64\mingw64\bin\g++.exe" set "workflow_cxx=D:\msys64\mingw64\bin\g++.exe"
if defined workflow_cxx goto compiler_ready
echo WORKFLOW_CHECK=FAIL CHECK=COMPILER_MISSING
echo Set FRAKTAL_CXX to an existing native Windows x64 MinGW-w64 g++.exe.
goto done

:override
set "workflow_cxx=%FRAKTAL_CXX:"=%"
if not exist "%workflow_cxx%" goto compiler_error

:compiler_ready
for %%G in ("%workflow_cxx%") do set "workflow_compiler_dir=%%~dpG"
set "PATH=%workflow_compiler_dir%;%PATH%"
>"workflow\build\build.log" echo COMPILER="%workflow_cxx%"
if errorlevel 1 goto output_error
"%workflow_cxx%" -dumpmachine >"workflow\build\compiler-target.tmp" 2>>"workflow\build\build.log"
if errorlevel 1 goto compiler_error
findstr /x /i /c:"x86_64-w64-mingw32" "workflow\build\compiler-target.tmp" >nul
if errorlevel 1 goto target_error
rem Always compile this small gate: no stale checker can validate changed source.
if exist "workflow\build\workflow-check.tmp.exe" del /q "workflow\build\workflow-check.tmp.exe"
if exist "workflow\build\workflow-check.tmp.exe" goto output_error
"%workflow_cxx%" -std=c++17 -O0 -static -static-libgcc -static-libstdc++ -o "workflow\build\workflow-check.tmp.exe" "workflow\check.cpp" >>"workflow\build\build.log" 2>&1
set "workflow_exit=%errorlevel%"
if not "%workflow_exit%"=="0" goto compile_error
if not exist "workflow\build\workflow-check.tmp.exe" goto output_error
move /y "workflow\build\workflow-check.tmp.exe" "workflow\build\workflow-check.exe" >nul
if errorlevel 1 goto output_error
".\workflow\build\workflow-check.exe" --root "." %*
set "workflow_exit=%errorlevel%"
goto done

:source_error
echo WORKFLOW_CHECK=FAIL CHECK=SOURCE_MISSING
goto done
:baseline_error
echo WORKFLOW_CHECK=FAIL CHECK=BASELINE_MISSING
goto done
:compiler_error
echo WORKFLOW_CHECK=FAIL CHECK=COMPILER_INVALID
set "workflow_exit=1"
goto done
:target_error
echo WORKFLOW_CHECK=FAIL CHECK=COMPILER_TARGET EXPECTED=x86_64-w64-mingw32
type "workflow\build\compiler-target.tmp"
set "workflow_exit=1"
goto done
:compile_error
echo WORKFLOW_CHECK=FAIL CHECK=COMPILE EXIT=%workflow_exit%
type "workflow\build\build.log"
goto done
:output_error
echo WORKFLOW_CHECK=FAIL CHECK=OUTPUT_UNWRITABLE_OR_MISSING
set "workflow_exit=1"
goto done
:done
popd
exit /b %workflow_exit%

:folder_error
echo WORKFLOW_CHECK=FAIL CHECK=ROOT_UNAVAILABLE
exit /b 1
