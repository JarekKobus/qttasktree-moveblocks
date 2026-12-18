cmake_minimum_required(VERSION 3.16)
project(qttasktree-moveblocks LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets TaskTree)

qt_add_executable(qttasktree-moveblocks
    main.cpp
)

target_link_libraries(qttasktree-moveblocks PRIVATE
    Qt6::Widgets
    Qt6::TaskTree
)
