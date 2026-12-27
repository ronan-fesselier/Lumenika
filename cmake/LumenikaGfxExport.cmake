#==============================================================================
# Lumenika::gfx - Export
#==============================================================================

include(GenerateExportHeader)

generate_export_header(lumenika-gfx
    EXPORT_MACRO_NAME     LUMENIKA_GFX_API
    EXPORT_FILE_NAME      "${CMAKE_CURRENT_BINARY_DIR}/include/GfxExport.h"
)

if(BUILD_SHARED_LIBS)
    set_target_properties(lumenika-gfx
        PROPERTIES
            CXX_VISIBILITY_PRESET        hidden
            VISIBILITY_INLINES_HIDDEN    ON
            VERSION                      ${PROJECT_VERSION}
            SOVERSION                    ${PROJECT_VERSION_MAJOR}
    )

    if(WIN32)
        target_sources(lumenika-gfx
            PRIVATE
                "${CMAKE_CURRENT_BINARY_DIR}/gfx/Lumenika.rc"
        )
    endif()
endif()
