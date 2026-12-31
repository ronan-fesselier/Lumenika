#pragma once

/**
 * \file PostProcessPass.h
 * \brief Declares a generic fullscreen post-processing pass driven by a user-supplied fragment shader.
 */

#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/VertexArray.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"
#include "lumenika/gl/resources/Texture2DCache.h"

#include <GlExport.h>

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

namespace lmnk::gl
{
    /**
     * \brief Generic fullscreen post-processing pass.
     *
     * The caller supplies only a GLSL fragment source via setEffectSource(). The built-in
     * fullscreen vertex shader (fullscreen.vert) is composed internally.
     *
     * Fragment shader contract:
     * - in vec2 vTexCoord;
     * - uniform sampler2D uColorInput; bound to unit 0
     * - out vec4 fragColor;
     *
     * Owns its own output color texture. Call setOutputSize() before the first render() and
     * again on resize.
     */
    class PostProcessPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API PostProcessPass(std::string name = "PostProcessPass");

        /**
         * \brief Sets the input color texture produced by an upstream pass.
         */
        void setInput(gfx::Texture2DHandle colorHandle) noexcept { m_inputHandle = colorHandle; }

        /**
         * \brief Allocates or resizes the pass's output color texture.
         * \param textures Cache receiving the output color texture.
         * \param width Output width in pixels.
         * \param height Output height in pixels.
         */
        LUMENIKA_GL_API void setOutputSize(Texture2DCache& textures, int width, int height);

        /**
         * \brief Sets the fragment shader source of the fullscreen effect.
         * \param fragSrc GLSL fragment shader source code.
         *
         * Compiled lazily on the next begin(). Safe to call at runtime to switch effects.
         */
        LUMENIKA_GL_API void setEffectSource(std::string fragSrc);

        /**
         * \brief Sets a float uniform pushed to the effect shader every frame.
         */
        LUMENIKA_GL_API void setUniformFloat(std::string_view name, float value);

        /**
         * \brief Sets a vec3 uniform pushed to the effect shader every frame.
         * \param v Pointer to three floats.
         */
        LUMENIKA_GL_API void setUniformVec3(std::string_view name, const float v[3]);

        /**
         * \brief Returns the current color output handle, or an invalid handle before the first
         *        setOutputSize() call.
         */
        [[nodiscard]] gfx::Texture2DHandle colorOutput() const noexcept { return m_outputHandle; }

        /**
         * \brief Returns the current output width in pixels, or 0 before the first setOutputSize().
         */
        [[nodiscard]] int outputWidth() const noexcept { return m_width; }

        /**
         * \brief Returns the current output height in pixels, or 0 before the first setOutputSize().
         */
        [[nodiscard]] int outputHeight() const noexcept { return m_height; }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        gfx::Texture2DHandle m_inputHandle;
        gfx::Texture2DHandle m_outputHandle;
        std::optional<Framebuffer> m_framebuffer;

        std::optional<ShaderProgram> m_shader;
        std::optional<VertexArray> m_vao;
        std::string m_pendingFragSrc;
        bool m_shaderDirty = false;

        Texture2DCache* m_textures = nullptr;
        int m_width = 0;
        int m_height = 0;
        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;
        bool m_bound = false;

        std::unordered_map<std::string, float> m_floatUniforms;
        std::unordered_map<std::string, std::array<float, 3>> m_vec3Uniforms;
    };
} // namespace lmnk::gl
