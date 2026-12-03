@echo off
setlocal
if not exist "%~dp0build\qft_explorer.exe" (
    call "%~dp0build.cmd" explorer
    if errorlevel 1 exit /b 1
)
start "" /d "%~dp0." "%~dp0build\qft_explorer.exe" %*
exit /b %errorlevel%
