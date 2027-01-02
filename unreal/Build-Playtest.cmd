@echo off
setlocal
rem Run on a Windows build machine with UE 5.6 and Visual Studio 2022.
pushd "%~dp0" || exit /b 1
powershell.exe -NoProfile -File ".\BuildWindows.ps1" -ZipAfterSmoke
set "result=%errorlevel%"
if not "%result%"=="0" echo Build or smoke failed. Check the messages above and unreal\Saved\Logs.
popd
pause
exit /b %result%
