@echo off
setlocal
call "%~dp0run_explorer.cmd" --zeta-generators-3 --fullscreen
exit /b %errorlevel%