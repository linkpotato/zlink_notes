@echo off
setlocal
set "QT_ROOT=D:\SoftWare\Qt\5.9.4\mingw53_32"
set "PATH=%QT_ROOT%\bin;%PATH%"
if not exist "%~dp0build\layout-container-demo.exe" call "%~dp0build.cmd"
if not exist "%~dp0build\layout-container-demo.exe" exit /b 1
start "" "%~dp0build\layout-container-demo.exe"
