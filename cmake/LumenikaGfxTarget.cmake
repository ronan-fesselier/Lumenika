#==============================================================================
# Lumenika::gfx - Target configuration
#==============================================================================

#----------------------------------------------
# Library target
#----------------------------------------------

add_library(lumenika-gfx
    ${LUMENIKA_GFX_MESH_SOURCES}
    ${LUMENIKA_GFX_PIPELINE_SOURCES}
)
add_library(lumenika::gfx ALIAS lumenika-gfx)

set_target_properties(lumenika-gfx
    PROPERTIES
        CXX_STANDARD              20
        CXX_STANDARD_REQUIRED     ON
        CXX_EXTENSIONS            OFF
        POSITION_INDEPENDENT_CODE ON
        DEBUG_POSTFIX             "${LUMENIKA_DEBUG_POSTFIX}"
)

#----------------------------------------------
# Include directories
#----------------------------------------------

target_include_directories(lumenika-gfx
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_BINARY_DIR}/include
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

#----------------------------------------------
# Link libraries
#----------------------------------------------

target_link_libraries(lumenika-gfx
    PRIVATE
        lumenika::warnings
)
