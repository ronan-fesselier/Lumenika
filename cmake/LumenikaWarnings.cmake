#==============================================================================
# Lumenika - Warnings
#==============================================================================

if(LUMENIKA_WARNINGS_AS_ERRORS AND NOT LUMENIKA_WARNINGS)
    set(LUMENIKA_WARNINGS ON CACHE BOOL "Enable strict compiler warnings" FORCE)
endif()

add_library(lumenika-warnings INTERFACE)
add_library(lumenika::warnings ALIAS lumenika-warnings)

target_compile_options(lumenika-warnings
    INTERFACE
        $<$<AND:$<BOOL:${LUMENIKA_WARNINGS}>,$<CXX_COMPILER_ID:GNU,Clang>>:-Wall -Wextra -Wpedantic>
        $<$<AND:$<BOOL:${LUMENIKA_WARNINGS}>,$<CXX_COMPILER_ID:MSVC>>:/W4>
        $<$<AND:$<BOOL:${LUMENIKA_WARNINGS_AS_ERRORS}>,$<CXX_COMPILER_ID:GNU,Clang>>:-Werror>
        $<$<AND:$<BOOL:${LUMENIKA_WARNINGS_AS_ERRORS}>,$<CXX_COMPILER_ID:MSVC>>:/WX>
        $<$<CXX_COMPILER_ID:MSVC>:/permissive- /utf-8>
)
