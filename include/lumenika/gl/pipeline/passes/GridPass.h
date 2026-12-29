#pragma once

/**
 * \file GridPass.h
 * \brief Declares the overlay render pass drawing an infinite ground grid.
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
     * \brief Overlay render pass drawing an anti-aliased ground grid into a target texture pair.
     */
    class GridPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API GridPass(std::string name = "GridPass");

        /**
         * \brief Sets the target textures that receive the grid overlay.
         * \param color Target color texture, typically GeometryPass::colorOutput().
         * \param depth Optional target depth texture, typically GeometryPass::depthOutput().
         */
        void setTargetTextures(gfx::Texture2DHandle color, gfx::Texture2DHandle depth = {}) noexcept
        {
            m_targetColor = color;
            m_targetDepth = depth;
        }

        /**
         * \brief Sets the logical grid cell size.
         * \param size Grid cell size in world units.
         */
        void setGridSize(float size) noexcept { m_params.gridSize = size; }

        /**
         * \brief Sets the distance at which the grid fades out.
         * \param dist Fade distance in world units.
         */
        void setFadeDistance(float dist) noexcept { m_params.fadeDistance = dist; }

        /**
         * \brief Sets the grid line color.
         */
        void setColor(float r, float g, float b) noexcept
        {
            m_params.color[0] = r;
            m_params.color[1] = g;
            m_params.color[2] = b;
        }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        std::optional<Framebuffer> m_targetFbo;
        gfx::Texture2DHandle m_targetColor;
        gfx::Texture2DHandle m_targetDepth;
        bool m_targetBound = false;
        std::optional<ShaderProgram> m_gridShader;
        std::optional<VertexArray> m_vao;
        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;

        struct Params
        {
            float gridSize = 1.0f;
            float fadeDistance = 100.0f;
            float color[3] = { 0.5f, 0.5f, 0.5f };
        } m_params;
    };
} // namespace lmnk::gl
