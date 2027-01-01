cmake_minimum_required(VERSION 3.22)

project(AstroEDA LANGUAGES CXX)

find_package(nlohmann_json REQUIRED)
find_package(Threads REQUIRED)

add_library(astro_core STATIC
    src/core/source_manager.cpp
    src/core/diagnostics.cpp
    src/core/logger.cpp
    src/core/config.cpp
)
target_compile_features(astro_core PUBLIC cxx_std_20)
target_include_directories(astro_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(astro_core PRIVATE nlohmann_json::nlohmann_json Threads::Threads)

add_executable(astroeda app/main.cpp)
target_link_libraries(astroeda PRIVATE astro_core)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
