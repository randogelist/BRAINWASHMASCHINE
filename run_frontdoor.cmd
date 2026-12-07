@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0build.cmd" frontdoor
if errorlevel 1 exit /b 1

set "fd_plot=%~dp0build\frontdoor_plot.exe"
if not "%~1"=="" goto custom
set "fd_atlas=%~dp0build\frontdoor-atlas"

call :panel s0 0/1 350000 441
if errorlevel 1 exit /b 1
call :panel s1_4 1/4 550000 442
if errorlevel 1 exit /b 1
call :panel s1_2 1/2 750000 443
if errorlevel 1 exit /b 1
call :panel s3_4 3/4 750000 444
if errorlevel 1 exit /b 1
copy /y "%~dp0visual\frontdoor_atlas.html" "%fd_atlas%\index.html" >nul
if errorlevel 1 exit /b 1
echo ATLAS=%fd_atlas%\index.html
exit /b 0

:panel
"%fd_plot%" --b 2 --s %2 --level 0 --tail 3 --points %3 --size 900 --seed %4 --outdir "%fd_atlas%\%1"
exit /b %errorlevel%

:custom
"%fd_plot%" %*
exit /b %errorlevel%
