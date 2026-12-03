@echo off
setlocal EnableExtensions DisableDelayedExpansion
if not exist "%~dp0performance.cfg" (
  echo ERROR: performance.cfg is missing. Extract the complete ZIP and retry.
  exit /b 1
)
start "" notepad.exe "%~dp0performance.cfg"
exit /b 0
