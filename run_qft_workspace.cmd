@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0run.cmd" --qft %*
exit /b %errorlevel%
