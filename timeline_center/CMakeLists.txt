# ---------------------------------------------------------------------------
#  demos/21_timeline_center —— 中点固定时间轴（C++ QWidget）
#
#  中线固定在正中，centerMs 是唯一基准；拖动摇摆 centerMs，滚轮切换档位。
#  档位：24h/12h/6h/2h/1h/12min；大刻度步长 = 跨度/12。
#  C++ 时间轴 + C++ QProgressBar + QML 回放按钮条。
# ---------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.10)

# Qt 5.9 的 Qt5Config.cmake 里还写着 cmake_minimum_required(VERSION 2.8.x)，
# CMake 4.x 默认拒绝 <3.5 的兼容级别，这里统一抬到 3.5。
if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
endif()

project(timeline-center-demo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

# Qt 定位：-DQT_ROOT=... > 环境变量 QT_ROOT > CMAKE_PREFIX_PATH
set(QT_ROOT "" CACHE PATH "Qt 5 安装根目录，例如 D:/SoftWare/Qt/5.9.4/mingw53_32")
if(NOT QT_ROOT AND DEFINED ENV{QT_ROOT})
    set(QT_ROOT "$ENV{QT_ROOT}")
endif()
if(QT_ROOT)
    list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")
endif()

find_package(Qt5 5.9 REQUIRED COMPONENTS Core Gui Widgets Quick QuickWidgets Svg)

# 一个类一个 cpp：CenterTimeline 的全部实现都在 CenterTimeline.cpp。
set(TIMELINE_SOURCES
    timeline/CenterTimeline.cpp
)

set(TIMELINE_HEADERS
    timeline/TimelineTypes.h
    timeline/CenterTimeline.h
)

set(APP_SOURCES
    app/main.cpp
    app/MainWindow.cpp
    app/DemoData.cpp
)

set(APP_HEADERS
    app/MainWindow.h
    app/DemoData.h
)

# 底部控制区：自包含（QML 图标按钮条 + PlayerController + QML/SVG 资源）
set(CONTROLS_SOURCES
    controls/PlaybackControlBar.cpp
    controls/PlayerController.cpp
    controls/SvgIconProvider.cpp
)

set(CONTROLS_HEADERS
    controls/PlaybackControlBar.h
    controls/PlayerController.h
    controls/SvgIconProvider.h
)

qt5_wrap_cpp(TIMELINE_MOC
    timeline/CenterTimeline.h
    app/MainWindow.h
    controls/PlaybackControlBar.h
    controls/PlayerController.h
)

add_executable(timeline-center-demo WIN32
    ${TIMELINE_SOURCES}
    ${TIMELINE_HEADERS}
    ${APP_SOURCES}
    ${APP_HEADERS}
    ${CONTROLS_SOURCES}
    ${CONTROLS_HEADERS}
    ${TIMELINE_MOC}
    controls/qml.qrc
)

target_include_directories(timeline-center-demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(timeline-center-demo PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Quick
    Qt5::QuickWidgets
    Qt5::Svg
)

if(MSVC)
    target_compile_options(timeline-center-demo PRIVATE /utf-8)
endif()
