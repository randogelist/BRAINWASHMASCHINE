@echo off
setlocal
call "%~dp0run_explorer.cmd" --archive-fractals --fullscreen
exit /b %errorlevel%
