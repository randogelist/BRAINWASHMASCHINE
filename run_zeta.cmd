@echo off
setlocal
call "%~dp0run_explorer.cmd" --zeta --fullscreen
exit /b %errorlevel%
