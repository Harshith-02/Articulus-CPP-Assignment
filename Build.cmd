@echo off
setlocal
cd /d "%~dp0"
set "locator=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%locator%" goto missing
pushd "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer"
for /f "usebackq delims=" %%V in (`vswhere.exe -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -version "[17.0,18.0)" -property installationPath`) do set "vsroot=%%V"
popd
if not defined vsroot goto missing
"%vsroot%\MSBuild\Current\Bin\MSBuild.exe" Articulus.sln /t:Rebuild /p:Configuration=Release /p:Platform=Win32 /verbosity:minimal /nologo
if errorlevel 1 exit /b 1
Release\Tests.exe
exit /b %errorlevel%
:missing
echo Install Visual Studio 2022 C++ Build Tools with MSVC x86/x64 and Windows SDK.
exit /b 1
