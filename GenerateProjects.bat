@echo off
call "%~dp0Build.bat" -GenerateOnly %*
exit /b %errorlevel%
