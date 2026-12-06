# ---------------------------------------------------------------------------
#  demos/15_timeline_no_pump —— 回放时间轴（C++ QWidget 自绘，无动画泵）
#
#  基于 demos/14_timeline_cpp 去掉 16ms 动画泵：缩放/播放位置立即生效，
#  拖动仍 1:1 跟手，信号仍 50ms 节流。
#  Qt 5.9.4 有两套套件，任选其一：
#    MinGW:  cmake -S . -B build -G "MinGW Makefiles" ^
#                 -DCMAKE_PREFIX_PATH=D:/SoftWare/Qt/5.9.4/mingw53_32 ^
#                 -DCMAKE_CXX_COMPILER=D:/SoftWare/Qt/Tools/mingw530_32/bin/g++.exe ^
#                 -DCMAKE_MAKE_PROGRAM=D:/SoftWare/Qt/Tools/mingw530_32/bin/mingw32-make.exe ^
#                 -DQT_ROOT=D:/SoftWare/Qt/5.9.4/mingw53_32
#    MSVC:   cmake -S . -B build-vs -G Ninja ^
#                 -DCMAKE_BUILD_TYPE=Release ^
#                 -DQT_ROOT=D:/SoftWare/Qt/5.9.4/msvc2017_64
#
#  build.cmd 已经把 MinGW 这条路包好；直接双击即可。
# ---------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.10)

# Qt 5.9 的 Qt5Config.cmake 里还写着 cmake_minimum_required(VERSION 2.8.x)，
# CMake 4.x 默认拒绝 <3.5 的兼容级别，这里统一抬到 3.5。
if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
endif()

project(timeline-no-pump-demo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 定位：-DQT_ROOT=... > 环境变量 QT_ROOT > CMAKE_PREFIX_PATH
set(QT_ROOT "" CACHE PATH "Qt 5 安装根目录，例如 D:/SoftWare/Qt/5.9.4/mingw53_32")
if(NOT QT_ROOT AND DEFINED ENV{QT_ROOT})
    set(QT_ROOT "$ENV{QT_ROOT}")
endif()
if(QT_ROOT)
    list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")
endif()

find_package(Qt5 5.9 REQUIRED COMPONENTS Core Gui Widgets)

# ── 一个 TimelineWidget 对应一个 .cpp，内部按职责分区（见文件头）────────────
set(TIMELINE_SOURCES
    timeline/TimelineWidget.cpp
)

set(TIMELINE_HEADERS
    timeline/TimelineTypes.h
    timeline/TimelineWidget.h
)

# ── demo 业务：窗口/工具栏/播放定时器 + 假数据 ──────────────────────────────
set(APP_SOURCES
    app/main.cpp
    app/MainWindow.cpp
    app/DemoData.cpp
)

set(APP_HEADERS
    app/MainWindow.h
    app/DemoData.h
)

# Qt 5.9 时代的标准写法：显式 moc。比 AUTOMOC 多一行，但生成规则直接落在
# make/ninja 里，不依赖 CMake 自带的 autogen 进程，老 Qt + 新 CMake 更稳。
qt5_wrap_cpp(TIMELINE_MOC timeline/TimelineWidget.h app/MainWindow.h)

add_executable(timeline-no-pump-demo WIN32
    ${TIMELINE_SOURCES}
    ${TIMELINE_HEADERS}
    ${APP_SOURCES}
    ${APP_HEADERS}
    ${TIMELINE_MOC}
)

target_include_directories(timeline-no-pump-demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(timeline-no-pump-demo PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
)

if(MSVC)
    # 源码是 UTF-8 无 BOM，MSVC 默认按 GBK 读中文注释会报 C2059/C4819
    target_compile_options(timeline-no-pump-demo PRIVATE /utf-8)
endif()
