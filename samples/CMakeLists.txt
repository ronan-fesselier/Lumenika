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

add_library(lumenika-samples-common SHARED ${LUMENIKA_SAMPLES_APP_SRC})
add_library(lumenika::samples::common ALIAS lumenika-samples-common)

set_target_properties(lumenika-samples-common
    PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
)

target_include_directories(lumenika-samples-common
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(lumenika-samples-common
    PRIVATE
        lumenika::gl
        lumenika::warnings
)

add_subdirectory(basic)
