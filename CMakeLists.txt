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
# C++ standard guard
#----------------------------------------------

if(CMAKE_CXX_STANDARD AND CMAKE_CXX_STANDARD LESS 20)
    message(FATAL_ERROR
        "Lumenika requires at least C++20. "
        "CMAKE_CXX_STANDARD is set to ${CMAKE_CXX_STANDARD}."
    )
endif()

#----------------------------------------------
# Build options
#----------------------------------------------

if(NOT DEFINED BUILD_SHARED_LIBS)
    set(BUILD_SHARED_LIBS OFF)
endif()

option(LUMENIKA_BUILD_TESTS        "Build unit tests"                  OFF)
option(LUMENIKA_BUILD_SAMPLES      "Build sample executables"          OFF)
option(LUMENIKA_WARNINGS           "Enable strict compiler warnings"   OFF)
option(LUMENIKA_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

if(WIN32 AND LUMENIKA_BUILD_SAMPLES AND NOT BUILD_SHARED_LIBS)
    message(STATUS "lumenika: forcing BUILD_SHARED_LIBS ON (lumenika-samples-common is always SHARED on Windows)")
    set(BUILD_SHARED_LIBS ON)
endif()

#----------------------------------------------
# CMake modules configuration
#----------------------------------------------

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(LumenikaWarnings)

include(LumenikaVersion)

include(LumenikaGfxSources)
include(LumenikaGfxTarget)
include(LumenikaGfxExport)

include(LumenikaGlThirdParty)
include(LumenikaGlSources)
include(LumenikaGlTarget)
include(LumenikaGlExport)

include(LumenikaMathTarget)

#----------------------------------------------
# Tests
#----------------------------------------------

if(LUMENIKA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

#----------------------------------------------
# Samples
#----------------------------------------------

if(LUMENIKA_BUILD_SAMPLES)
    add_subdirectory(samples)
endif()
