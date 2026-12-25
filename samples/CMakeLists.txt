#==============================================================================
# Lumenika - Samples
#==============================================================================

include(LumenikaEmbeddedResource)

if(UNIX AND NOT APPLE)
    set(LUMENIKA_SAMPLES_APP_SRC ${CMAKE_CURRENT_SOURCE_DIR}/app/src/App_x11.cpp)
elseif(WIN32)
    set(LUMENIKA_SAMPLES_APP_SRC ${CMAKE_CURRENT_SOURCE_DIR}/app/src/App_win32.cpp)
else()
    message(STATUS "Samples: skipped (requires Linux/X11 or Windows/WGL)")
    return()
endif()

#----------------------------------------------
# Third-party sample dependencies
#----------------------------------------------

# stb_image.h - https://github.com/nothings/stb - MIT License
set(LUMENIKA_SAMPLES_STB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/app/3rdParty/stb")
set(LUMENIKA_SAMPLES_STB_IMAGE_HEADER "${LUMENIKA_SAMPLES_STB_DIR}/stb_image.h")

if(NOT EXISTS "${LUMENIKA_SAMPLES_STB_IMAGE_HEADER}")
    file(MAKE_DIRECTORY "${LUMENIKA_SAMPLES_STB_DIR}")
    message(STATUS "[lumenika] Downloading stb_image.h ...")
    file(DOWNLOAD
        "https://raw.githubusercontent.com/nothings/stb/1da9ade1e66195252114f5da497f244704a6c58d/stb_image.h"
        "${LUMENIKA_SAMPLES_STB_IMAGE_HEADER}"
        SHOW_PROGRESS
        STATUS LUMENIKA_SAMPLES_STB_DL_STATUS
        EXPECTED_HASH SHA256=dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020
    )
    list(GET LUMENIKA_SAMPLES_STB_DL_STATUS 0 LUMENIKA_SAMPLES_STB_DL_CODE)
    if(NOT LUMENIKA_SAMPLES_STB_DL_CODE EQUAL 0)
        list(GET LUMENIKA_SAMPLES_STB_DL_STATUS 1 LUMENIKA_SAMPLES_STB_DL_ERR)
        message(FATAL_ERROR "[lumenika] Failed to download stb_image.h: ${LUMENIKA_SAMPLES_STB_DL_ERR}")
    endif()
endif()

if(NOT MSVC)
    set_source_files_properties(
        ${CMAKE_CURRENT_SOURCE_DIR}/app/src/StbImageImpl.cpp
        PROPERTIES
            COMPILE_OPTIONS "-Wno-unused-value"
    )
endif()

#----------------------------------------------
# Shared sample framework
#----------------------------------------------

add_library(lumenika-samples-common SHARED
    ${LUMENIKA_SAMPLES_APP_SRC}
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src/StbImageImpl.cpp
)
add_library(lumenika::samples::common ALIAS lumenika-samples-common)

set_target_properties(lumenika-samples-common
    PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
)

target_include_directories(lumenika-samples-common
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/app/3rdParty
)

target_link_libraries(lumenika-samples-common
    PRIVATE
        lumenika::gl
        lumenika::warnings
)

add_subdirectory(basic)
