@echo off
setlocal
pushd "%~dp0"
set "VS="
for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (
  echo MSVC x64 not found. Install the C++ desktop workload.
  exit /b 1
)
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
if errorlevel 1 exit /b 1
if not exist build mkdir build
cl /MP4 /nologo /std:c++17 /W4 /utf-8 /EHsc /MT /O2 /Fo:build\ /Fe:Luojia_Team.exe /Iinclude src\*.cpp tests\*.cpp user32.lib gdi32.lib gdiplus.lib
if errorlevel 1 exit /b 1
popd
