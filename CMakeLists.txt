cmake_minimum_required(VERSION 3.31)

project(HyIO VERSION 0.1.0)

list(APPEND CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR}/cmake)
include(HyIODependencies)

add_subdirectory(src)