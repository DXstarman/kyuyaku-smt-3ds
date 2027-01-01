@echo off
rem Builds the app from your own ROM dumps. Put them into the "roms" folder first, then double-click this file. See README.md.
setlocal
cd /d "%~dp0"
set "DKP=C:\devkitPro"
if not exist "%DKP%\msys2\usr\bin\bash.exe" if exist "D:\devkitPro\msys2\usr\bin\bash.exe" set "DKP=D:\devkitPro"
if not exist "%DKP%\msys2\usr\bin\bash.exe" (
  echo devkitPro was not found in C:\devkitPro. Install it with "3DS Development" ticked: https://devkitpro.org/wiki/Getting_Started
  pause
  exit /b 1
)
"%DKP%\msys2\usr\bin\bash.exe" setup.sh %*
echo.
pause
