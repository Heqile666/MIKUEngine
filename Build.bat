@echo off
setlocal
rem Let Windows PowerShell use its own modules when called from PowerShell 7.
set "PSModulePath="
powershell.exe -NoLogo -NoProfile -ExecutionPolicy Bypass -File "%~dp0Tools\Build\BuildEditor.ps1" %*
exit /b %errorlevel%
