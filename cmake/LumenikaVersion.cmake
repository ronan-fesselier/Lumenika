#==============================================================================
# Lumenika - Version configuration
#==============================================================================

set(LUMENIKA_VERSION_MAJOR ${PROJECT_VERSION_MAJOR} CACHE INTERNAL "Lumenika major version")
set(LUMENIKA_VERSION_MINOR ${PROJECT_VERSION_MINOR} CACHE INTERNAL "Lumenika minor version")
set(LUMENIKA_VERSION_PATCH ${PROJECT_VERSION_PATCH} CACHE INTERNAL "Lumenika patch version")
set(LUMENIKA_VERSION       ${PROJECT_VERSION}       CACHE INTERNAL "Lumenika version")

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/include/Version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/include/Version.h"
    @ONLY
)

if(WIN32)
    set(LUMENIKA_RC_FILE_DESCRIPTION  "C++20 OpenGL graphics library")
    set(LUMENIKA_RC_INTERNAL_NAME     "lumenika-gl")
    set(LUMENIKA_RC_ORIGINAL_FILENAME "lumenika-gl.dll")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Lumenika.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/gl/Lumenika.rc"
        @ONLY
    )

    set(LUMENIKA_RC_FILE_DESCRIPTION  "C++20 backend-neutral graphics data layer")
    set(LUMENIKA_RC_INTERNAL_NAME     "lumenika-gfx")
    set(LUMENIKA_RC_ORIGINAL_FILENAME "lumenika-gfx.dll")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Lumenika.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/gfx/Lumenika.rc"
        @ONLY
    )
endif()
