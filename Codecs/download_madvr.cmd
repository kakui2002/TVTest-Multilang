@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0download_madvr.ps1"
exit /b %ERRORLEVEL%
