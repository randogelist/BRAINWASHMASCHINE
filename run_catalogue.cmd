@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0run.cmd" --no-settings %*
exit /b %errorlevel%
