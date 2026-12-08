# ---------------------------------------------------------------------------
#  demos/20_tree_widgets —— QML 树接入 C++ Widgets（数据交互 + 动作交互）
#
#  build.cmd 已包好 MinGW 这条路；也可手敲：
#    cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release ^
#          -DQT_ROOT=D:/SoftWare/Qt/5.9.4/mingw53_32 ^
#          -DCMAKE_CXX_COMPILER=D:/SoftWare/Qt/Tools/mingw530_32/bin/g++.exe ^
#          -DCMAKE_MAKE_PROGRAM=D:/SoftWare/Qt/Tools/mingw530_32/bin/mingw32-make.exe
#    cmake --build build -j 4
# ---------------------------------------------------------------------------
cmake_minimum_required(VERSION 3.10)

if(NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
endif()

project(tree-widgets-demo VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTORCC ON)

set(QT_ROOT "" CACHE PATH "Qt 5 安装根目录，例如 D:/SoftWare/Qt/5.9.4/mingw53_32")
if(NOT QT_ROOT AND DEFINED ENV{QT_ROOT})
    set(QT_ROOT "$ENV{QT_ROOT}")
endif()
if(QT_ROOT)
    list(APPEND CMAKE_PREFIX_PATH "${QT_ROOT}")
endif()

find_package(Qt5 5.9 REQUIRED COMPONENTS Widgets Quick QuickWidgets)

set(APP_SOURCES
    main.cpp
    app/MainWindow.cpp
    app/TreeModel.cpp
    app/TreeController.cpp
)

set(APP_HEADERS
    app/MainWindow.h
    app/TreeModel.h
    app/TreeController.h
)

qt5_wrap_cpp(APP_MOC ${APP_HEADERS})

add_executable(tree-widgets-demo WIN32
    ${APP_SOURCES}
    ${APP_HEADERS}
    ${APP_MOC}
    app/qml.qrc
)

target_include_directories(tree-widgets-demo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/app
)

target_link_libraries(tree-widgets-demo PRIVATE
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Quick
    Qt5::QuickWidgets
)

if(MSVC)
    target_compile_options(tree-widgets-demo PRIVATE /utf-8)
endif()
