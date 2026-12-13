@echo off
setlocal
call "%~dp0run_explorer.cmd" --zeta-generators --fullscreen
exit /b %errorlevel%