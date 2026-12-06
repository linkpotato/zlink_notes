@echo off
REM ===========================================================================
REM  demos/15_timeline_no_pump - CMake + MinGW build (no animation pump)
REM
REM  Usage:
REM    build.cmd           Release build into build\
REM    build.cmd Debug     Debug build
REM    build.cmd clean     remove build\ then Release build
REM
REM  Overridable environment variables: QT_ROOT, MINGW_BIN, CMAKE_EXE
REM ===========================================================================
setlocal EnableExtensions

if not defined QT_ROOT   set "QT_ROOT=D:\SoftWare\Qt\5.9.4\mingw53_32"
if not defined MINGW_BIN set "MINGW_BIN=D:\SoftWare\Qt\Tools\mingw530_32\bin"
set "PATH=%MINGW_BIN%;%QT_ROOT%\bin;%PATH%"

set "BUILD_TYPE=Release"
if /I "%~1"=="Debug" set "BUILD_TYPE=Debug"

set "BUILD_DIR=%~dp0build"
if /I "%~1"=="clean" (
    echo [clean] removing "%BUILD_DIR%"
    if exist "%BUILD_DIR%" rmdir /s /q "%BUILD_DIR%"
)

if not exist "%QT_ROOT%\lib\cmake\Qt5\Qt5Config.cmake" (
    echo [x] Qt5 CMake config not found: %QT_ROOT%\lib\cmake\Qt5\Qt5Config.cmake
    echo     set QT_ROOT=... before running this script
    exit /b 1
)
if not exist "%MINGW_BIN%\g++.exe" (
    echo [x] g++ not found: %MINGW_BIN%\g++.exe
    echo     set MINGW_BIN=... before running this script
    exit /b 1
)

REM ---- locate cmake: PATH -> standalone install -> Visual Studio bundled ----
if not defined CMAKE_EXE where cmake >nul 2>nul && set "CMAKE_EXE=cmake"
if not defined CMAKE_EXE if exist "C:\Program Files\CMake\bin\cmake.exe" set "CMAKE_EXE=C:\Program Files\CMake\bin\cmake.exe"
if not defined CMAKE_EXE call :find_vs_cmake
if not defined CMAKE_EXE (
    echo [x] cmake.exe not found. Install CMake or set CMAKE_EXE=path\to\cmake.exe
    exit /b 1
)

echo [cmake] %CMAKE_EXE%
"%CMAKE_EXE%" -S "%~dp0." -B "%BUILD_DIR%" -G "MinGW Makefiles" ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
    -DQT_ROOT="%QT_ROOT%" ^
    -DCMAKE_CXX_COMPILER="%MINGW_BIN%\g++.exe" ^
    -DCMAKE_MAKE_PROGRAM="%MINGW_BIN%\mingw32-make.exe"
if errorlevel 1 (
    echo [x] cmake configure failed.
    exit /b 1
)

"%CMAKE_EXE%" --build "%BUILD_DIR%" -j 4
if errorlevel 1 (
    echo [x] build failed.
    exit /b 1
)

echo [ok] %BUILD_DIR%\timeline-no-pump-demo.exe
exit /b 0

:find_vs_cmake
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" exit /b 0
set "VS_INSTALL="
for /f "tokens=*" %%i in ('"%VSWHERE%" -latest -products * -property installationPath 2^>nul') do set "VS_INSTALL=%%i"
if not defined VS_INSTALL exit /b 0
if exist "%VS_INSTALL%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" (
    set "CMAKE_EXE=%VS_INSTALL%\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
)
exit /b 0
