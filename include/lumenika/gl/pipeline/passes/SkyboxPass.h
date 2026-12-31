#pragma once

/**
 * \file SkyboxPass.h
 * \brief Declares the render pass drawing a cube map background behind opaque geometry.
 */

#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/VertexArray.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"

#include <GlExport.h>

#include <optional>

namespace lmnk::gl
{
    /**
     * \brief Draws a cube map as a background, visible only where no opaque geometry was drawn.
     */
    class SkyboxPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API SkyboxPass(std::string name = "SkyboxPass");

        /**
         * \brief Sets the target textures the skybox is composited into.
         * \param color Target color texture, typically GeometryPass::colorOutput().
         * \param depth Target depth texture, typically GeometryPass::depthOutput().
         */
        void setTargetTextures(gfx::Texture2DHandle color, gfx::Texture2DHandle depth = {}) noexcept
        {
            m_targetColor = color;
            m_targetDepth = depth;
        }

        /**
         * \brief Sets the cube map sampled as the background.
         */
        void setCubeMap(gfx::TextureCubeHandle cubeMap) noexcept { m_cubeMap = cubeMap; }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        std::optional<Framebuffer> m_targetFbo;
        gfx::Texture2DHandle m_targetColor;
        gfx::Texture2DHandle m_targetDepth;
        gfx::TextureCubeHandle m_cubeMap;
        bool m_targetBound = false;

        std::optional<ShaderProgram> m_shader;
        std::optional<VertexArray> m_vao;

        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;
    };
} // namespace lmnk::gl
