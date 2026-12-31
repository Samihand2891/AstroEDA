cmake_minimum_required(VERSION 3.22)

project(AstroEDA lLANGUAGES  CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ASTROEDA app/main.cpp)

target_include_directories(ASTROEDA PRIVATE include)

add_executable(astroeda
    app/main.cpp
    src/core/source_manager.cpp
)

target_include_directories(astroeda PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)