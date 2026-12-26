#==============================================================================
# Lumenika::scene - Tests
#==============================================================================

file(GLOB_RECURSE LUMENIKA_SCENE_TESTS_SOURCES CONFIGURE_DEPENDS "*.cpp")

foreach(source IN LISTS LUMENIKA_SCENE_TESTS_SOURCES)
    cmake_path(RELATIVE_PATH source BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" OUTPUT_VARIABLE source_rel)
    string(REPLACE "/" "-" source_id "${source_rel}")
    string(REPLACE ".cpp" "" source_id "${source_id}")
    set(target "lumenika-scene-tests-${source_id}")

    add_executable(${target} ${source})

    set_target_properties(${target}
        PROPERTIES
            CXX_STANDARD          20
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS        OFF
            DEBUG_POSTFIX         "${LUMENIKA_DEBUG_POSTFIX}"
    )

    target_compile_definitions(${target}
        PRIVATE
            DOCTEST_CONFIG_USE_STD_HEADERS
    )

    if(NOT TARGET doctest::doctest_with_main)
        set(LUMENIKA_SCENE_DOCTEST_MAIN_CPP "${CMAKE_CURRENT_BINARY_DIR}/${target}_doctest_main.cpp")
        file(WRITE "${LUMENIKA_SCENE_DOCTEST_MAIN_CPP}"
            "#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN\n#include <doctest/doctest.h>\n")
        target_sources(${target} PRIVATE "${LUMENIKA_SCENE_DOCTEST_MAIN_CPP}")
    endif()

    target_include_directories(${target}
        PRIVATE
            "${CMAKE_SOURCE_DIR}/include"
    )

    target_link_libraries(${target}
        PRIVATE
            $<IF:$<TARGET_EXISTS:doctest::doctest_with_main>,doctest::doctest_with_main,doctest::doctest>
            lumenika::warnings
    )

    doctest_discover_tests(${target})
endforeach()
