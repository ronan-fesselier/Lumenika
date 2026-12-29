#pragma once

/**
 * \file AxesPass.h
 * \brief Declares the overlay render pass drawing world-space XYZ axes.
 */

#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/Buffer.h"
#include "lumenika/gl/core/buffers/VertexArray.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"

#include <GlExport.h>

#include <optional>

namespace lmnk::gl
{
    /**
     * \brief Overlay render pass drawing world-space axes into a target texture pair.
     */
    class AxesPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API AxesPass(std::string name = "AxesPass");

        /**
         * \brief Sets the target textures that receive the axes overlay.
         * \param color Target color texture, typically GeometryPass::colorOutput().
         * \param depth Optional target depth texture, typically GeometryPass::depthOutput().
         */
        void setTargetTextures(gfx::Texture2DHandle color, gfx::Texture2DHandle depth = {}) noexcept
        {
            m_targetColor = color;
            m_targetDepth = depth;
        }

        /**
         * \brief Sets the rendered axis length.
         * \param length Axis length in world units.
         */
        void setAxisLength(float length) noexcept
        {
            m_params.axisLength = length;
            m_dirty = true;
        }

        /**
         * \brief Sets the fade distance used by the axes shader.
         * \param dist Fade distance in world units.
         */
        void setFadeDistance(float dist) noexcept { m_params.fadeDistance = dist; }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        LUMENIKA_GL_API void rebuildGeometry();

        std::optional<Framebuffer> m_targetFbo;
        gfx::Texture2DHandle m_targetColor;
        gfx::Texture2DHandle m_targetDepth;
        bool m_targetBound = false;
        std::optional<ShaderProgram> m_axesShader;
        std::optional<VertexArray> m_vao;
        std::optional<Buffer> m_vbo;
        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;

        struct Params
        {
            float axisLength = 10000.0f;
            float fadeDistance = 100.0f;
        } m_params;

        bool m_dirty = true;
    };
} // namespace lmnk::gl
