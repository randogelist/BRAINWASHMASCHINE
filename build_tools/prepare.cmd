@echo off
rem WORKFLOW[WF07]: called from the project root; exports toolchain paths to the caller.
rem The caller owns SETLOCAL. This helper never launches a previous runner.
set "fraktal_cxx="
set "fraktal_cache_exe=build_tools\cache\build-cache.exe"
set "fraktal_compiler_info=build_tools\cache\compiler-info.txt"
if not exist "build_tools\cache" mkdir "build_tools\cache"
if not exist "build_tools\cache" goto fail
if defined FRAKTAL_CXX goto override
if exist "C:\msys64\ucrt64\bin\g++.exe" set "fraktal_cxx=C:\msys64\ucrt64\bin\g++.exe"
if defined fraktal_cxx goto compiler_ready
if exist "D:\msys64\ucrt64\bin\g++.exe" set "fraktal_cxx=D:\msys64\ucrt64\bin\g++.exe"
if defined fraktal_cxx goto compiler_ready
for /f "delims=" %%G in ('where g++.exe 2^>nul') do if not defined fraktal_cxx set "fraktal_cxx=%%G"
if defined fraktal_cxx goto compiler_ready
if exist "C:\msys64\mingw64\bin\g++.exe" set "fraktal_cxx=C:\msys64\mingw64\bin\g++.exe"
if defined fraktal_cxx goto compiler_ready
if exist "D:\msys64\mingw64\bin\g++.exe" set "fraktal_cxx=D:\msys64\mingw64\bin\g++.exe"
if defined fraktal_cxx goto compiler_ready
echo BUILD_CACHE=ERROR COMPILER_MISSING
goto fail

:override
set "fraktal_cxx=%FRAKTAL_CXX:"=%"
if not exist "%fraktal_cxx%" goto fail

:compiler_ready
for %%G in ("%fraktal_cxx%") do set "fraktal_cxx=%%~fG"
for %%G in ("%fraktal_cxx%") do set "fraktal_compiler_dir=%%~dpG"
rem Keep PATH stable across run.cmd calling build.cmd within the same shell.
if not defined fraktal_original_path set "fraktal_original_path=%PATH%"
set "PATH=%fraktal_compiler_dir%;%fraktal_original_path%"
call :reset_status
>"build_tools\cache\prepare.log" echo COMPILER="%fraktal_cxx%"
if errorlevel 1 goto fail
>"%fraktal_compiler_info%" echo COMPILER="%fraktal_cxx%"
if errorlevel 1 goto fail
"%fraktal_cxx%" --version >>"%fraktal_compiler_info%" 2>>"build_tools\cache\prepare.log"
if errorlevel 1 goto fail
"%fraktal_cxx%" -dumpmachine >"build_tools\cache\target.tmp" 2>>"build_tools\cache\prepare.log"
if errorlevel 1 goto fail
findstr /x /i /c:"x86_64-w64-mingw32" "build_tools\cache\target.tmp" >nul
if errorlevel 1 goto target_error
type "build_tools\cache\target.tmp" >>"%fraktal_compiler_info%"
"%fraktal_cxx%" -Q -march=native -mtune=native --help=target >>"%fraktal_compiler_info%" 2>>"build_tools\cache\prepare.log"
if errorlevel 1 goto fail
"%fraktal_cxx%" -dumpspecs >>"%fraktal_compiler_info%" 2>>"build_tools\cache\prepare.log"
if errorlevel 1 goto fail
>"build_tools\cache\compiler-components.txt" echo FRAKTAL_COMPONENTS_1
if errorlevel 1 goto fail
for %%T in (cc1 cc1plus as ld) do (
  "%fraktal_cxx%" -print-prog-name=%%T >>"build_tools\cache\compiler-components.txt" 2>>"build_tools\cache\prepare.log"
  if errorlevel 1 goto fail
)
if not exist "%fraktal_cache_exe%" goto bootstrap
if not exist "build_tools\cache\helper-source.cpp" goto bootstrap
if not exist "build_tools\cache\helper-compiler.bin" goto bootstrap
if not exist "build_tools\cache\helper-compiler-info.txt" goto bootstrap
fc /b "build_tools\cache.cpp" "build_tools\cache\helper-source.cpp" >nul 2>nul
if errorlevel 1 goto bootstrap
fc /b "%fraktal_cxx%" "build_tools\cache\helper-compiler.bin" >nul 2>nul
if errorlevel 1 goto bootstrap
fc /b "%fraktal_compiler_info%" "build_tools\cache\helper-compiler-info.txt" >nul 2>nul
if errorlevel 1 goto bootstrap
exit /b 0

:bootstrap
if exist "build_tools\cache\build-cache.tmp.exe" del /q "build_tools\cache\build-cache.tmp.exe"
if exist "build_tools\cache\build-cache.tmp.exe" goto fail
"%fraktal_cxx%" -std=c++17 -O2 -static -static-libgcc -static-libstdc++ -o "build_tools\cache\build-cache.tmp.exe" "build_tools\cache.cpp" >>"build_tools\cache\prepare.log" 2>&1
if errorlevel 1 goto fail
".\build_tools\cache\build-cache.tmp.exe" self-test >>"build_tools\cache\prepare.log" 2>&1
if errorlevel 1 goto fail
move /y "build_tools\cache\build-cache.tmp.exe" "%fraktal_cache_exe%" >nul
if errorlevel 1 goto fail
copy /b /y "build_tools\cache.cpp" "build_tools\cache\helper-source.cpp" >nul
if errorlevel 1 goto fail
copy /b /y "%fraktal_cxx%" "build_tools\cache\helper-compiler.bin" >nul
if errorlevel 1 goto fail
copy /b /y "%fraktal_compiler_info%" "build_tools\cache\helper-compiler-info.txt" >nul
if errorlevel 1 goto fail
exit /b 0

:target_error
echo BUILD_CACHE=ERROR COMPILER_TARGET EXPECTED=x86_64-w64-mingw32
type "build_tools\cache\target.tmp"
:fail
echo BUILD_CACHE=FAIL DETAILS=build_tools\cache\prepare.log
echo Set FRAKTAL_CXX to an existing native Windows x64 MinGW-w64 g++.exe if required.
exit /b 1

:reset_status
exit /b 0
