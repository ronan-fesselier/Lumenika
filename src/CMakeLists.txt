#==============================================================================
# Lumenika - src
#==============================================================================

#----------------------------------------------
# Sources
#----------------------------------------------

set(LUMENIKA_SOURCES
    main.cpp
)

#----------------------------------------------
# Executable
#----------------------------------------------

add_executable(${PROJECT_NAME}
    ${LUMENIKA_SOURCES}
)

set_target_properties(${PROJECT_NAME}
    PROPERTIES
        DEBUG_POSTFIX "${LUMENIKA_DEBUG_POSTFIX}"
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        lumenika::warnings
)

