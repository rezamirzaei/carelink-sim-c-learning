cmake_minimum_required(VERSION 3.24)

project(carelink_sim VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(CARELINK_BUILD_UI "Build the ImGui-based simulator UI" ON)
option(CARELINK_BUILD_TESTS "Build unit tests" ON)

add_subdirectory(src)

if (CARELINK_BUILD_UI)
    add_subdirectory(app)
endif ()

if (CARELINK_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif ()
