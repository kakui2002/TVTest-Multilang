@echo off
setlocal
cd /d "%~dp0\.."
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" (
  echo Visual Studio was not found.
  exit /b 1
)
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.Component.MSBuild -property installationPath`) do set "VS=%%i"
if not defined VS (
  echo MSBuild was not found.
  exit /b 1
)
call "%VS%\Common7\Tools\VsDevCmd.bat" -arch=amd64
msbuild TVCaptionZh.sln /p:Configuration=Release /p:Platform=x64 /m
if errorlevel 1 exit /b 1
echo Built build\x64\Release\TVCaptionZh.tvtp
