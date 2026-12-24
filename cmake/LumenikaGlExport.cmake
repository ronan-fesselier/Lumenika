#==============================================================================
# Lumenika::gl - Export
#==============================================================================

include(GenerateExportHeader)

generate_export_header(lumenika-gl
    EXPORT_MACRO_NAME     LUMENIKA_GL_API
    EXPORT_FILE_NAME      "${CMAKE_CURRENT_BINARY_DIR}/include/GlExport.h"
)

if(BUILD_SHARED_LIBS)
    set_target_properties(lumenika-gl
        PROPERTIES
            CXX_VISIBILITY_PRESET        hidden
            VISIBILITY_INLINES_HIDDEN    ON
            VERSION                      ${PROJECT_VERSION}
            SOVERSION                    ${PROJECT_VERSION_MAJOR}
    )

    if(WIN32)
        target_sources(lumenika-gl
            PRIVATE
                "${CMAKE_CURRENT_BINARY_DIR}/gl/Lumenika.rc"
        )
    endif()
endif()
