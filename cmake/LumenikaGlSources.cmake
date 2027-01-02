#==============================================================================
# Lumenika::gl - Sources
#==============================================================================

set(LUMENIKA_GL_CORE_SOURCES
    # Buffers
    src/gl/core/buffers/Buffer.cpp
    src/gl/core/buffers/VertexArray.cpp

    # Framebuffers
    src/gl/core/framebuffers/Framebuffer.cpp
    src/gl/core/framebuffers/Renderbuffer.cpp

    # Functions
    $<$<PLATFORM_ID:Linux>:src/gl/core/functions/loader/X11FunctionLoader.cpp>
    $<$<PLATFORM_ID:Windows>:src/gl/core/functions/loader/Win32FunctionLoader.cpp>
    src/gl/core/functions/Functions_1_0.cpp
    src/gl/core/functions/Functions_1_1.cpp
    src/gl/core/functions/Functions_1_2.cpp
    src/gl/core/functions/Functions_1_3.cpp
    src/gl/core/functions/Functions_1_4.cpp
    src/gl/core/functions/Functions_1_5.cpp
    src/gl/core/functions/Functions_2_0.cpp
    src/gl/core/functions/Functions_2_1.cpp
    src/gl/core/functions/Functions_3_0.cpp
    src/gl/core/functions/Functions_3_1.cpp
    src/gl/core/functions/Functions_3_2.cpp
    src/gl/core/functions/Functions_3_3.cpp
    src/gl/core/functions/Functions_4_0.cpp
    src/gl/core/functions/Functions_4_1.cpp
    src/gl/core/functions/Functions_4_2.cpp
    src/gl/core/functions/Functions_4_3.cpp
    src/gl/core/functions/Functions_4_4.cpp
    src/gl/core/functions/Functions_4_5.cpp
    src/gl/core/functions/Functions_4_6.cpp
    src/gl/core/Context.cpp

    # Shaders
    src/gl/core/shaders/ShaderProgram.cpp

    # Textures
    src/gl/core/textures/Sampler.cpp
    src/gl/core/textures/Texture2D.cpp
    src/gl/core/textures/TextureCube.cpp
)

set(LUMENIKA_GL_MATERIAL_SOURCES
    src/gl/material/BlinnPhong.cpp
    src/gl/material/Material.cpp
    src/gl/material/Pbr.cpp
    src/gl/material/Unlit.cpp
)

set(LUMENIKA_GL_MESH_SOURCES
    src/gl/mesh/Mesh.cpp
)

set(LUMENIKA_GL_PIPELINE_SOURCES
    src/gl/pipeline/passes/AxesPass.cpp
    src/gl/pipeline/passes/DirectionalShadowPass.cpp
    src/gl/pipeline/passes/GeometryPass.cpp
    src/gl/pipeline/passes/GridPass.cpp
    src/gl/pipeline/passes/PointShadowPass.cpp
    src/gl/pipeline/passes/PostProcessPass.cpp
    src/gl/pipeline/passes/PresentPass.cpp
    src/gl/pipeline/passes/SkyboxPass.cpp
    src/gl/pipeline/passes/SpotShadowPass.cpp
    src/gl/pipeline/passes/TransparentPass.cpp
    src/gl/pipeline/passes/WboitPass.cpp
    src/gl/pipeline/ForwardRenderPath.cpp
    src/gl/pipeline/Renderer.cpp
    src/gl/pipeline/RenderState.cpp
    src/gl/pipeline/RenderTarget.cpp
)
