@echo off
setlocal
call "%~dp0run_explorer.cmd" --zeta-generators-2 --fullscreen
exit /b %errorlevel%