@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0run.cmd" --renderer qft_phaseflow %*
exit /b %errorlevel%
