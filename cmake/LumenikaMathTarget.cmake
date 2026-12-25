#==============================================================================
# Lumenika::math - Target configuration
#==============================================================================

#----------------------------------------------
# Library target
#----------------------------------------------

add_library(lumenika-math INTERFACE)
add_library(lumenika::math ALIAS lumenika-math)

set_target_properties(lumenika-math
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

target_include_directories(lumenika-math
    INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

#----------------------------------------------
# Link libraries
#----------------------------------------------

target_link_libraries(lumenika-math
    INTERFACE
        lumenika::warnings
)
