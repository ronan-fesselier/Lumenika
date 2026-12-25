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

#----------------------------------------------
# Embedded resources
#----------------------------------------------

function(lumenika_download_assets)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "DIR;BASE_URL" "FILES;HASHES")

    list(LENGTH ARG_FILES LUMENIKA_ASSET_FILE_COUNT)
    list(LENGTH ARG_HASHES LUMENIKA_ASSET_HASH_COUNT)
    if(NOT LUMENIKA_ASSET_FILE_COUNT EQUAL LUMENIKA_ASSET_HASH_COUNT)
        message(FATAL_ERROR "lumenika_download_assets: FILES and HASHES must have the same length")
    endif()

    math(EXPR LUMENIKA_ASSET_LAST_INDEX "${LUMENIKA_ASSET_FILE_COUNT} - 1")
    foreach(LUMENIKA_ASSET_INDEX RANGE ${LUMENIKA_ASSET_LAST_INDEX})
        list(GET ARG_FILES ${LUMENIKA_ASSET_INDEX} LUMENIKA_ASSET)
        list(GET ARG_HASHES ${LUMENIKA_ASSET_INDEX} LUMENIKA_ASSET_HASH)

        if(NOT EXISTS "${ARG_DIR}/${LUMENIKA_ASSET}")
            message(STATUS "[lumenika] Downloading ${LUMENIKA_ASSET} ...")
            file(DOWNLOAD
                "${ARG_BASE_URL}/${LUMENIKA_ASSET}"
                "${ARG_DIR}/${LUMENIKA_ASSET}"
                SHOW_PROGRESS
                STATUS LUMENIKA_ASSET_DL_STATUS
                EXPECTED_HASH SHA256=${LUMENIKA_ASSET_HASH}
            )
            list(GET LUMENIKA_ASSET_DL_STATUS 0 LUMENIKA_ASSET_DL_CODE)
            if(NOT LUMENIKA_ASSET_DL_CODE EQUAL 0)
                list(GET LUMENIKA_ASSET_DL_STATUS 1 LUMENIKA_ASSET_DL_ERR)
                message(WARNING "[lumenika] Failed to download ${LUMENIKA_ASSET}: ${LUMENIKA_ASSET_DL_ERR}")
            endif()
        endif()
    endforeach()
endfunction()

# LearnOpenGL resources (Joey de Vries) - MIT License
lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures/container"
    BASE_URL "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/f28ad1e256168687e9e065c49a72a93b896cf0c7/resources/textures"
    FILES
        container.jpg
    HASHES
        631d2de115760fc772e34372d181dc0b69c98df710fccbb79f5551b756c2262a
)

lumenika_embed_resources(
    TARGET          lumenika-samples-common
    RESOURCE_DIR    ${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures
    OUTPUT_DIR      ${CMAKE_BINARY_DIR}/gen/samples/textures
    NAMESPACE       lmnk::samples::textures
    REGISTRY_NAME   embedded_textures
    PATTERN         "*.jpg"
    RECURSE
)
