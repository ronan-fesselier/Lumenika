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

#----------------------------------------------
# Third-party sample dependencies
#----------------------------------------------

# stb_image.h - https://github.com/nothings/stb - MIT License
set(LUMENIKA_SAMPLES_STB_DIR "${CMAKE_CURRENT_SOURCE_DIR}/app/3rdParty/stb")
set(LUMENIKA_SAMPLES_STB_IMAGE_HEADER "${LUMENIKA_SAMPLES_STB_DIR}/stb_image.h")

if(NOT EXISTS "${LUMENIKA_SAMPLES_STB_IMAGE_HEADER}")
    file(MAKE_DIRECTORY "${LUMENIKA_SAMPLES_STB_DIR}")
    message(STATUS "[lumenika] Downloading stb_image.h ...")
    file(DOWNLOAD
        "https://raw.githubusercontent.com/nothings/stb/1da9ade1e66195252114f5da497f244704a6c58d/stb_image.h"
        "${LUMENIKA_SAMPLES_STB_IMAGE_HEADER}"
        SHOW_PROGRESS
        STATUS LUMENIKA_SAMPLES_STB_DL_STATUS
        EXPECTED_HASH SHA256=dfc2aadda6295f67f677587773f25e5bf8c8ad427ed0db7c518525c91e72e020
    )
    list(GET LUMENIKA_SAMPLES_STB_DL_STATUS 0 LUMENIKA_SAMPLES_STB_DL_CODE)
    if(NOT LUMENIKA_SAMPLES_STB_DL_CODE EQUAL 0)
        list(GET LUMENIKA_SAMPLES_STB_DL_STATUS 1 LUMENIKA_SAMPLES_STB_DL_ERR)
        message(FATAL_ERROR "[lumenika] Failed to download stb_image.h: ${LUMENIKA_SAMPLES_STB_DL_ERR}")
    endif()
endif()

if(NOT MSVC)
    set_source_files_properties(
        ${CMAKE_CURRENT_SOURCE_DIR}/app/src/StbImageImpl.cpp
        PROPERTIES
            COMPILE_OPTIONS "-Wno-unused-value"
    )
endif()

#----------------------------------------------
# Shared sample framework
#----------------------------------------------

add_library(lumenika-samples-common SHARED
    ${LUMENIKA_SAMPLES_APP_SRC}
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src/StbImageImpl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/app/src/ObjLoader.cpp
)
add_library(lumenika::samples::common ALIAS lumenika-samples-common)

set_target_properties(lumenika-samples-common
    PROPERTIES
        WINDOWS_EXPORT_ALL_SYMBOLS ON
)

target_include_directories(lumenika-samples-common
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/app/3rdParty
    PRIVATE
        ${PROJECT_SOURCE_DIR}/src/gfx/mesh
)

target_link_libraries(lumenika-samples-common
    PRIVATE
        lumenika::gl
        lumenika::warnings
)

add_subdirectory(basic)
add_subdirectory(direct-rendering)

#----------------------------------------------
# Embedded resources
#----------------------------------------------

function(lumenika_download_assets)
    cmake_parse_arguments(PARSE_ARGV 0 ARG "" "DIR;BASE_URL" "FILES;HASHES")

    list(LENGTH ARG_FILES LUMENIKA_ASSET_FILE_COUNT)
    list(LENGTH ARG_HASHES LUMENIKA_ASSET_HASH_COUNT)
    if(NOT LUMENIKA_ASSET_FILE_COUNT EQUAL LUMENIKA_ASSET_HASH_COUNT)
        message(FATAL_ERROR "lumenika_download_assets: FILES and HASHES must have the same length")
    endif()

    math(EXPR LUMENIKA_ASSET_LAST_INDEX "${LUMENIKA_ASSET_FILE_COUNT} - 1")
    foreach(LUMENIKA_ASSET_INDEX RANGE ${LUMENIKA_ASSET_LAST_INDEX})
        list(GET ARG_FILES ${LUMENIKA_ASSET_INDEX} LUMENIKA_ASSET)
        list(GET ARG_HASHES ${LUMENIKA_ASSET_INDEX} LUMENIKA_ASSET_HASH)

        if(NOT EXISTS "${ARG_DIR}/${LUMENIKA_ASSET}")
            message(STATUS "[lumenika] Downloading ${LUMENIKA_ASSET} ...")
            file(DOWNLOAD
                "${ARG_BASE_URL}/${LUMENIKA_ASSET}"
                "${ARG_DIR}/${LUMENIKA_ASSET}"
                SHOW_PROGRESS
                STATUS LUMENIKA_ASSET_DL_STATUS
                EXPECTED_HASH SHA256=${LUMENIKA_ASSET_HASH}
            )
            list(GET LUMENIKA_ASSET_DL_STATUS 0 LUMENIKA_ASSET_DL_CODE)
            if(NOT LUMENIKA_ASSET_DL_CODE EQUAL 0)
                list(GET LUMENIKA_ASSET_DL_STATUS 1 LUMENIKA_ASSET_DL_ERR)
                message(WARNING "[lumenika] Failed to download ${LUMENIKA_ASSET}: ${LUMENIKA_ASSET_DL_ERR}")
            endif()
        endif()
    endforeach()
endfunction()

# LearnOpenGL resources (Joey de Vries) - MIT License
lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures/container"
    BASE_URL "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/f28ad1e256168687e9e065c49a72a93b896cf0c7/resources/textures"
    FILES
        container.jpg
    HASHES
        631d2de115760fc772e34372d181dc0b69c98df710fccbb79f5551b756c2262a
)

lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures/toybox"
    BASE_URL "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/c4c3221de9b97f041631b7d8cb2336c38773f196/resources/textures"
    FILES
        toy_box_diffuse.png
        toy_box_normal.png
    HASHES
        1992de82d0235934ddb72616cfc91e9b9f394e58970854fa2be3f1e1e733dd03
        75ba8dfd6042b4182d1c6c2e25d69ac153066b0d29e3f17d1801d024771db01d
)

lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures/brickwall"
    BASE_URL "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/2a0a415c8fd7186df5218fc62c58ee5473dd36f4/resources/textures"
    FILES
        brickwall.jpg
        brickwall_normal.jpg
    HASHES
        e000982883a188b9ee3efeca5b3a263593a04d0159b247cf1cb383cde87189a1
        dd2cd1bf41a2e4d76b25cee2eb74d1b9560bc16fa2df2addad4882bb124e8561
)

lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures/skyboxes/fjords"
    BASE_URL "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/3309ae604b192278fbf84bc6b3b902e2dbfee6b1/resources/textures/skybox"
    FILES
        back.jpg
        bottom.jpg
        front.jpg
        left.jpg
        right.jpg
        top.jpg
    HASHES
        da4938039f6a536c7db3fba35ffdd905861ce36608ceadf4412479c5fcacd138
        088f074272f731abdc9da601cf925aeb80060d048ef33d2a60dd1b215d41feec
        dd6f9d8bb04466c06387e8dc736eb453bcb92a09750be520b8d5e00e8bd484fe
        087df0cdc2d28b7e9f5f6b2d82795aa6b10684ce51d3104e8dd3c128b485a960
        d4a1b6fd9daffdfb6c42d0dc169cffba7129a8d7da3fab52531e4df4a203191d
        ff0aa54d15b7c69fc6fae738f943854950a67afd7b1a4e297809668b2380e055
)

lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/models/obj/rock"
    BASE_URL "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/f36653f7366c3eb2d30756e05845b65b1ceb3acb/resources/objects/rock"
    FILES
        rock.obj
        rock.png
    HASHES
        0cdeb2c95671b163781ac3ae9bea2e79df887c45eeae99412496c9127a74d22e
        e0ccb08d27950bbdd6a7ac4e8513e1c0dbcc355c86ce50963f2f2c6b537edd42
)

lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/models/obj/backpack"
    BASE_URL "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/66d51ae6681f43cfc3729ee0f2ed293569695505/resources/objects/backpack"
    FILES
        backpack.obj
        diffuse.jpg
        normal.png
        specular.jpg
        source_attribution.txt
    HASHES
        8d3253f4032314c72353b79cbe589ec5751f50c294668cfd55fe70988e1d64ea
        bbac15f06974d2ff27ea3aa3c4c555025b4d90bef533a23bd6c89630efc8f582
        d4a2f93658af8c4881cfa6ac329993879adfb7b3ce48000a3928f20593a9908d
        0910fcd8e7d84b8891c054ec03da32aae4bf242a8ce2271b62a09d90edfbf828
        5ea1cde488972d0092e453083e255ec0cec1b36a8abedc76a218639a89b5a8e7
)

# polyhaven.com resources - CC0
lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures/rocky_terrain_1k"
    BASE_URL "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rocky_terrain"
    FILES
        rocky_terrain_diff_1k.jpg
        rocky_terrain_nor_gl_1k.jpg
        rocky_terrain_rough_1k.jpg
    HASHES
        429315865fd89c150272592f6d93def174c6f69804a565ff08e53627a885579b
        a6556e1220c6e6c822e68ceeb9589719e4db8c87340199657cc705fea6ecf391
        b37dfff29fff10a219bfe73886940625df63b345289ea6b71ec5f6ddadc8adcb
)

lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures/rusty_metal_04_1k"
    BASE_URL "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rusty_metal_04"
    FILES
        rusty_metal_04_diff_1k.jpg
        rusty_metal_04_nor_gl_1k.jpg
        rusty_metal_04_arm_1k.jpg
    HASHES
        37c6757c5b6b2229f61423c7e5013f970e4dafb48070d35f53ed6d08958ed288
        9c432bee334e65e73ff0b20676dd3f0efbed3f91d261a13dc03b9c8c1a4f4eec
        b040e35ed5e885d04b465761782a5d0ebd241175f562821f8fba35a12dccb789
)

lumenika_download_assets(
    DIR      "${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures/rusty_metal_grid_1k"
    BASE_URL "https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/rusty_metal_grid"
    FILES
        rusty_metal_grid_diff_1k.jpg
        rusty_metal_grid_nor_gl_1k.jpg
        rusty_metal_grid_arm_1k.jpg
    HASHES
        c98f16ed7a712922c80f5cf1c385eb3188c155b187256e531f6146d6a535f779
        65b91710af67c8fc45f6852583cd8d685ebebbe75a82a1cc723e8f4b6bb55ef8
        af6e597bc8c810d3fa460e7c7d6fb3f423c0581abc3c375adc30d354a46b3cdb
)

lumenika_embed_resources(
    TARGET          lumenika-samples-common
    RESOURCE_DIR    ${CMAKE_CURRENT_SOURCE_DIR}/app/resources/textures
    OUTPUT_DIR      ${CMAKE_BINARY_DIR}/gen/samples/textures
    NAMESPACE       lmnk::samples::textures
    REGISTRY_NAME   embedded_textures
    PATTERN         "*.jpg" "*.png"
    RECURSE
)

lumenika_embed_resources(
    TARGET          lumenika-samples-common
    RESOURCE_DIR    ${CMAKE_CURRENT_SOURCE_DIR}/app/resources/models
    OUTPUT_DIR      ${CMAKE_BINARY_DIR}/gen/samples/models
    NAMESPACE       lmnk::samples::models
    REGISTRY_NAME   embedded_objects
    PATTERN         "*.obj" "*.jpg" "*.png"
    RECURSE
)
