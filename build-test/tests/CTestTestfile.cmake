# CMake generated Testfile for 
# Source directory: /home/sammihan/AstroEDA/tests
# Build directory: /home/sammihan/AstroEDA/build-test/tests
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
include("/home/sammihan/AstroEDA/build-test/tests/astro_tests[1]_include.cmake")
add_test([=[AstroEDA.Startup]=] "/usr/bin/cmake" "-DASTROEDA=/home/sammihan/AstroEDA/build-test/astroeda" "-DTEST_DIRECTORY=/home/sammihan/AstroEDA/build-test/tests/startup" "-P" "/home/sammihan/AstroEDA/tests/integration/check_startup.cmake")
set_tests_properties([=[AstroEDA.Startup]=] PROPERTIES  _BACKTRACE_TRIPLES "/home/sammihan/AstroEDA/tests/CMakeLists.txt;17;add_test;/home/sammihan/AstroEDA/tests/CMakeLists.txt;0;")
