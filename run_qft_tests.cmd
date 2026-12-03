@echo off
setlocal EnableExtensions DisableDelayedExpansion
call "%~dp0run.cmd" --qft-self-test
if errorlevel 1 exit /b %errorlevel%
call "%~dp0run.cmd" --qft-gpu-self-test
set "qft_test_exit=%errorlevel%"
if "%qft_test_exit%"=="2" (
  echo QFT_GPU_SELF_TEST=UNAVAILABLE
  exit /b 0
)
exit /b %qft_test_exit%
