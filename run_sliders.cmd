@echo off
setlocal
if not exist "%~dp0build\qft_sliders.exe" (
    call "%~dp0build.cmd" sliders
    if errorlevel 1 exit /b 1
)
start "" "%~dp0build\qft_sliders.exe"
exit /b %errorlevel%
