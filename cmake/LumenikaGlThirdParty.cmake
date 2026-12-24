#==============================================================================
# Lumenika::gl - Third-party headers
#==============================================================================

if(NOT WIN32)
    return()
endif()

set(LUMENIKA_3RDPARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/3rdParty")

set(LUMENIKA_KHRONOS_HEADERS
    "GL/glext.h|https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/main/api/GL/glext.h"
    "GL/wglext.h|https://raw.githubusercontent.com/KhronosGroup/OpenGL-Registry/main/api/GL/wglext.h"
    "KHR/khrplatform.h|https://raw.githubusercontent.com/KhronosGroup/EGL-Registry/main/api/KHR/khrplatform.h"
)

foreach(LUMENIKA_KHRONOS_HEADER_ENTRY ${LUMENIKA_KHRONOS_HEADERS})
    string(REPLACE "|" ";" LUMENIKA_KHRONOS_HEADER_PARTS "${LUMENIKA_KHRONOS_HEADER_ENTRY}")
    list(GET LUMENIKA_KHRONOS_HEADER_PARTS 0 LUMENIKA_KHRONOS_HEADER_REL)
    list(GET LUMENIKA_KHRONOS_HEADER_PARTS 1 LUMENIKA_KHRONOS_HEADER_URL)

    set(LUMENIKA_KHRONOS_HEADER_DEST "${LUMENIKA_3RDPARTY_DIR}/${LUMENIKA_KHRONOS_HEADER_REL}")
    if(NOT EXISTS "${LUMENIKA_KHRONOS_HEADER_DEST}")
        get_filename_component(LUMENIKA_KHRONOS_HEADER_DEST_DIR "${LUMENIKA_KHRONOS_HEADER_DEST}" DIRECTORY)
        file(MAKE_DIRECTORY "${LUMENIKA_KHRONOS_HEADER_DEST_DIR}")
        message(STATUS "[lumenika] Downloading ${LUMENIKA_KHRONOS_HEADER_REL} ...")
        file(DOWNLOAD "${LUMENIKA_KHRONOS_HEADER_URL}" "${LUMENIKA_KHRONOS_HEADER_DEST}" SHOW_PROGRESS STATUS LUMENIKA_KHRONOS_HEADER_DL_STATUS)
        list(GET LUMENIKA_KHRONOS_HEADER_DL_STATUS 0 LUMENIKA_KHRONOS_HEADER_DL_CODE)
        if(NOT LUMENIKA_KHRONOS_HEADER_DL_CODE EQUAL 0)
            list(GET LUMENIKA_KHRONOS_HEADER_DL_STATUS 1 LUMENIKA_KHRONOS_HEADER_DL_ERR)
            message(FATAL_ERROR "[lumenika] Failed to download ${LUMENIKA_KHRONOS_HEADER_REL}: ${LUMENIKA_KHRONOS_HEADER_DL_ERR}")
        endif()
    endif()
endforeach()
