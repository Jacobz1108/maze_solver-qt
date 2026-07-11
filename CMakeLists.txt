cmake_minimum_required(VERSION 3.16)
project(MazeSolver VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# Find Qt6
find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Core C algorithm sources
set(CORE_SOURCES
    core/maze.c
    core/solver.c
    core/utils.c
    core/evaluate.c
)

# C++ GUI sources
set(GUI_SOURCES
    main.cpp
    mainwindow.cpp
    mazescene.cpp
    mazewidget.cpp
    controlpanel.cpp
    pathanimator.cpp
)

# Headers (for MOC)
set(GUI_HEADERS
    mainwindow.h
    mazescene.h
    mazewidget.h
    controlpanel.h
    pathanimator.h
)

# Build executable
add_executable(${PROJECT_NAME}
    ${CORE_SOURCES}
    ${GUI_SOURCES}
    ${GUI_HEADERS}
)

# Set C compile options for core files
set_source_files_properties(${CORE_SOURCES} PROPERTIES LANGUAGE C)

# Link Qt libraries
target_link_libraries(${PROJECT_NAME} PRIVATE Qt6::Widgets)

# Include directories
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/core
)

# Compiler flags
if(MINGW)
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra)
endif()
