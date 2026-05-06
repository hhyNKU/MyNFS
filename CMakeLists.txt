cmake_minimum_required(VERSION 3.20)
project(MyNFS VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.11.0 REQUIRED COMPONENTS Core Gui Widgets)

qt_standard_project_setup()

# 源文件列表
set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

add_executable(MyNFS ${PROJECT_SOURCES})

target_link_libraries(MyNFS PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
)