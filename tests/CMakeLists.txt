find_package(GTest REQUIRED)

add_executable(astro_tests
    unit/test_source_location.cpp
    unit/test_source_manager.cpp
    unit/test_diagnostics.cpp
    unit/test_logger.cpp
    unit/test_config.cpp
    integration/test_core.cpp
)
target_include_directories(astro_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(astro_tests PRIVATE astro_core GTest::gtest_main Threads::Threads)

include(GoogleTest)
gtest_discover_tests(astro_tests)

add_test(NAME AstroEDA.Startup
    COMMAND "${CMAKE_COMMAND}"
        "-DASTROEDA=$<TARGET_FILE:astroeda>"
        "-DTEST_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/startup"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/integration/check_startup.cmake"
)
