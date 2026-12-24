#==============================================================================
# Lumenika - Top-level CMake configuration
#==============================================================================

#----------------------------------------------
# Project definition
#----------------------------------------------

cmake_minimum_required(VERSION 3.25)

project(Lumenika
    VERSION 0.0.0
    DESCRIPTION "A lightweight, C++20 OpenGL graphics library"
    HOMEPAGE_URL "https://github.com/ronan-fesselier/Lumenika"
    LANGUAGES CXX
)

#----------------------------------------------
# C++ standard
#----------------------------------------------

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(LUMENIKA_DEBUG_POSTFIX "-d")

#----------------------------------------------
# Directory paths
#----------------------------------------------

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

#----------------------------------------------
# Build type
#----------------------------------------------

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type (Debug/Release)" FORCE)
endif()

#----------------------------------------------
# Build options
#----------------------------------------------

option(LUMENIKA_WARNINGS           "Enable strict compiler warnings"   OFF)
option(LUMENIKA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

#----------------------------------------------
# CMake modules configuration
#----------------------------------------------

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(LumenikaWarnings)

#----------------------------------------------
# Sources
#----------------------------------------------

add_subdirectory(src)
