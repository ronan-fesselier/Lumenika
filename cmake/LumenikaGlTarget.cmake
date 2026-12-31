#==============================================================================
# Lumenika::gl - Target configuration
#==============================================================================

#----------------------------------------------
# OpenGL dependencies
#----------------------------------------------

find_package(OpenGL REQUIRED)

#----------------------------------------------
# Embedded GLSL shaders
#----------------------------------------------

include(LumenikaEmbeddedResource)

lumenika_embed_resources(
    TARGET          lumenika-gl-shaders
    RESOURCE_DIR    ${CMAKE_CURRENT_SOURCE_DIR}/resources/glsl
    OUTPUT_DIR      ${CMAKE_BINARY_DIR}/gen/gl/shaders
    NAMESPACE       lmnk::gl::shaders
    REGISTRY_NAME   embedded_shaders
    PATTERN         "*.vert" "*.frag" "*.geom" "*.comp"
    RECURSE
)

#----------------------------------------------
# Library target
#----------------------------------------------

add_library(lumenika-gl
    ${LUMENIKA_GL_CORE_SOURCES}
    ${LUMENIKA_GL_MATERIAL_SOURCES}
    ${LUMENIKA_GL_MESH_SOURCES}
    ${LUMENIKA_GL_PIPELINE_SOURCES}
)
add_library(lumenika::gl ALIAS lumenika-gl)

set_target_properties(lumenika-gl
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

target_include_directories(lumenika-gl
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CMAKE_CURRENT_BINARY_DIR}/include
        $<$<PLATFORM_ID:Windows>:${CMAKE_CURRENT_SOURCE_DIR}/3rdParty>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

#----------------------------------------------
# Link libraries
#----------------------------------------------

target_link_libraries(lumenika-gl
    PUBLIC
        OpenGL::GL
        lumenika::gfx
    PRIVATE
        lumenika::warnings
        lumenika-gl-shaders
)

#----------------------------------------------
# Compile definitions
#----------------------------------------------

target_compile_definitions(lumenika-gl
    PUBLIC
        $<$<CONFIG:Debug>:LUMENIKA_DEBUG_OPENGL>
)
