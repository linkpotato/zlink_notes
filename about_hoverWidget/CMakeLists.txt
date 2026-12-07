# ---------------------------------------------------------------------------
#  demos/18_layout_container —— 只有「布局 + 容器 + 标题栏」
#
#  学习用骨架：没有视频窗、没有悬浮层、没有定时器、没有 SDK 相关代码。
#  build.cmd 已经把 MinGW 这条路包好；也可以手敲：
#    cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release ^
#          -DQT_ROOT=D:/SoftWare/Qt/5.9.4/mingw53_32 ^
#          -DCMAKE_CXX_COMPILER=D:/SoftWare/Qt/Tools/mingw530_32/bin/g++.exe ^
#          -DCMAKE_MAKE_PROGRAM=D:/SoftWare/Qt/Tools/mingw530_32/bin/mingw32-make.exe
#    cmake --build build -j 4
# ---------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.10)

# Qt 5.9 的 Qt5Config.cmake 里写着 cmake_minimum_required(VERSION 2.8.x)，
# CMake 4.x 默认拒绝 <3.5 的兼容级别，这里抬到 3.5。
if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
endif()

project(layout-container-demo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(QT_ROOT "" CACHE PATH "Qt 5 安装根目录，例如 D:/SoftWare/Qt/5.9.4/mingw53_32")
if(NOT QT_ROOT AND DEFINED ENV{QT_ROOT})
    set(QT_ROOT "$ENV{QT_ROOT}")
endif()
if(QT_ROOT)
    list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")
endif()

find_package(Qt5 5.9 REQUIRED COMPONENTS Core Gui Widgets)

# ── 分层：app/ = 产品代码，test/ = 测试/模拟实现 ────────────────────────
set(APP_SOURCES
    main.cpp
    app/MainWindow.cpp
    app/MonitorTile.cpp
    app/MonitorTitleBar.cpp
    app/MonitorContent.cpp
    app/VideoWindow.cpp
    app/HoverBar.cpp
    app/HoverWatcher.cpp
    test/SdkProxyMock.cpp
)

set(APP_HEADERS
    app/MainWindow.h
    app/MonitorTile.h
    app/MonitorTitleBar.h
    app/MonitorContent.h
    app/VideoWindow.h
    app/HoverBar.h
    app/HoverWatcher.h
    app/SdkPlayer.h
    test/SdkProxyMock.h
)

qt5_wrap_cpp(APP_MOC ${APP_HEADERS})

add_executable(layout-container-demo WIN32
    ${APP_SOURCES}
    ${APP_HEADERS}
    ${APP_MOC}
)

target_include_directories(layout-container-demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/app
    ${CMAKE_CURRENT_SOURCE_DIR}/test
)

target_link_libraries(layout-container-demo PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
)

if(MSVC)
    target_compile_options(layout-container-demo PRIVATE /utf-8)
endif()
