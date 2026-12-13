@echo off
setlocal
pushd "%~dp0" || exit /b 1
set "CC=%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
set "FLAGS=/nologo /optimize+ /platform:x64 /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Core.dll"
"%CC%" %FLAGS% /target:winexe /out:NetcupEncoder.exe encoder\*.cs || exit /b 1
"%CC%" %FLAGS% /target:exe /define:CLI /out:StreamTool.exe encoder\*.cs || exit /b 1
exit /b 0
