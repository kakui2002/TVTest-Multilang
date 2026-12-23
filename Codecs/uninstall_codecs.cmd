@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall_codecs.ps1"
exit /b %ERRORLEVEL%
