cmake_minimum_required(VERSION 3.10)
project(MirrorAdjust LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# 如果 CMake 找不到 Qt5，请按实际安装路径修改：
# set(CMAKE_PREFIX_PATH "D:/Qt/Qt5.12.11/5.12.11/msvc2017_64")
# set(CMAKE_PREFIX_PATH "D:/Qt/Qt5.12.11/5.12.11/mingw73_64")

find_package(Qt5 5.12 REQUIRED COMPONENTS Widgets)

add_executable(${PROJECT_NAME}
    main.cpp
    mainwindow.h
    mainwindow.cpp
    calculator.h
    calculator.cpp
)

target_link_libraries(${PROJECT_NAME} PRIVATE Qt5::Widgets)
