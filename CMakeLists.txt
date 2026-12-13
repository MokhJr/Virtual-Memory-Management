cmake_minimum_required(VERSION 3.16)
project(RamSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(RamSim
    main.cpp
    algorithms.h
    algorithms.cpp
    ram3dwidget.h
    ram3dwidget.cpp
    comparewidget.h
    comparewidget.cpp
    mainwindow.h
    mainwindow.cpp
)

target_link_libraries(RamSim PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(WIN32)
    set_target_properties(RamSim PROPERTIES WIN32_EXECUTABLE ON)
endif()
