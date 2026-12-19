cmake_minimum_required(VERSION 4.3)

# `import std` is still experimental in CMake. The gate UUID is tied to the
# CMake version (see Help/dev/experimental.rst) and must be set before
# project() enables the CXX language.
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")

project(test-cpp LANGUAGES CXX)

# Set the required C++ standard
set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Scan for modules and enable import std for all targets
set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_MODULE_STD ON)

# CleanCpp module library
add_library(CleanCpp)
target_sources(CleanCpp
  PUBLIC
    FILE_SET CXX_MODULES FILES
      CleanCpp.cppm
)
target_include_directories(CleanCpp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# Test executable
add_executable(demo)
target_sources(demo
  PRIVATE
    demo.cpp
)
target_link_libraries(demo PRIVATE CleanCpp)
