cmake_minimum_required(VERSION 3.31)

project(HyIO VERSION 0.1.0)

option(HYIO_BUILD_TEST "Build CTest target for HyIO" OFF)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(HyIODependencies)

add_subdirectory(src)

if (HYIO_BUILD_TEST)
    include(CTest)
    enable_testing()
    add_subdirectory(test)
endif ()