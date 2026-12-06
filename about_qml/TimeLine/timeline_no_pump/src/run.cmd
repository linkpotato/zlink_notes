@echo off
REM ---------------------------------------------------------------------------
REM  Run demos\15_timeline_no_pump. Needs build.cmd to have been run once.
REM  GUI note: Qt GUI apps need a real desktop session.
REM ---------------------------------------------------------------------------
setlocal
set "QT_ROOT=D:\SoftWare\Qt\5.9.4\mingw53_32"
set "MINGW_BIN=D:\SoftWare\Qt\Tools\mingw530_32\bin"
set "PATH=%MINGW_BIN%;%QT_ROOT%\bin;%PATH%"
set "QT_PLUGIN_PATH=%QT_ROOT%\plugins"

if not exist "%~dp0build\timeline-no-pump-demo.exe" (
    echo [x] not built yet: run build.cmd first
    exit /b 1
)
"%~dp0build\timeline-no-pump-demo.exe"
