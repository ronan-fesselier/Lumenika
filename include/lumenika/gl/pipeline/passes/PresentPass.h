#pragma once

/**
 * \file PresentPass.h
 * \brief Declares a fullscreen present pass applying optional tonemap and gamma correction.
 */

#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/VertexArray.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"

#include <GlExport.h>

#include <optional>

namespace lmnk::gl
{
    /**
     * \brief Fullscreen present pass rendering one input color texture to the active framebuffer.
     *
     * Intended as the final stage of a Renderer, applying optional ACES filmic tonemapping and
     * gamma correction. Draws a fullscreen triangle derived from gl_VertexID, no vertex buffer
     * attached to the bound vertex array.
     */
    class PresentPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API PresentPass(std::string name = "PresentPass");

        /**
         * \brief Sets the input color texture produced by an upstream pass.
         */
        void setInput(gfx::Texture2DHandle colorHandle) noexcept { m_inputHandle = colorHandle; }

        /**
         * \brief Sets the exposure multiplier applied before tonemapping.
         */
        void setExposure(float exposure) noexcept { m_exposure = exposure; }

        /**
         * \brief Sets the gamma exponent used for gamma correction.
         */
        void setGamma(float gamma) noexcept { m_gamma = gamma; }

        /**
         * \brief Enables or disables ACES filmic tonemapping.
         */
        void setTonemapEnabled(bool enabled) noexcept { m_tonemapEnabled = enabled; }

        /**
         * \brief Enables or disables gamma correction.
         */
        void setGammaEnabled(bool enabled) noexcept { m_gammaEnabled = enabled; }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        gfx::Texture2DHandle m_inputHandle;
        std::optional<ShaderProgram> m_shader;
        std::optional<VertexArray> m_vao;

        float m_exposure = 1.0f;
        float m_gamma = 2.2f;
        bool m_tonemapEnabled = true;
        bool m_gammaEnabled = true;
    };
} // namespace lmnk::gl
