cmake_minimum_required(VERSION 3.16)
project(ShortVideoRanking LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Gui Core)

# Core source files
add_executable(ShortVideoRanking
    main.cpp
    data_structures.cpp
    data_structures.h
    visual_widgets.cpp
    visual_widgets.h
    mainwindow.cpp
    mainwindow.h
)

target_link_libraries(ShortVideoRanking PRIVATE Qt6::Widgets Qt6::Gui Qt6::Core)
