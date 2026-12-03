@echo off
setlocal
call "%~dp0build.cmd"
if errorlevel 1 exit /b 1
"%~dp0build\qft_logic.exe" %*
exit /b %errorlevel%
