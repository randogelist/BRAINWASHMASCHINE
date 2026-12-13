@echo off
setlocal
call "%~dp0run_explorer.cmd" --zeta-gallery --fullscreen
exit /b %errorlevel%
