@echo off
setlocal
pushd "%~dp0.."
if not exist build-tests mkdir build-tests
"%SystemRoot%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /codepage:65001 /r:System.Drawing.dll /out:build-tests\HudArt.exe tools\HudArt.cs || goto fail
build-tests\HudArt.exe || goto fail
popd
exit /b 0
:fail
popd
exit /b 1
