cmake_minimum_required(VERSION 3.25)

project(Mammut VERSION 0.61.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(MAMMUT_BUILD_APP "Build the JUCE GUI application" ON)
option(MAMMUT_BUILD_TESTS "Build the tests" ON)

add_subdirectory(core)
add_subdirectory(cli)

if(MAMMUT_BUILD_APP)
    find_package(JUCE CONFIG REQUIRED)
    add_subdirectory(app)
endif()

if(MAMMUT_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
