@echo off
rem Double-click this file to build R-Type on Windows.
rem It runs windows-build.ps1 without changing the PowerShell execution policy of the machine.
rem Arguments are passed through, e.g.:  windows-build.bat -Config Debug -Clean
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0windows-build.ps1" %*
set RESULT=%ERRORLEVEL%
if "%~1"=="" pause
exit /b %RESULT%
