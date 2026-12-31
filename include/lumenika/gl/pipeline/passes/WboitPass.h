#pragma once

/**
 * \file WboitPass.h
 * \brief Declares the weighted blended order-independent transparency render pass.
 */

#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/VertexArray.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"
#include "lumenika/gl/resources/Texture2DCache.h"
#include "lumenika/math/Mat4.h"

#include <GlExport.h>

#include <optional>
#include <vector>

namespace lmnk::gl
{
    /**
     * \brief Weighted blended order-independent transparency render pass.
     *
     * Renders transparent geometry without sorting, reducing intersection artefacts inherent to
     * back-to-front sorted transparency.
     */
    class WboitPass final : public RenderPass
    {
    public:
        /**
         * \brief Describes one transparent draw submission.
         */
        struct Command
        {
            gfx::MeshHandle mesh;
            math::Mat4 transform;
            gfx::UniformVec3 color = { 1.f, 1.f, 1.f };
            float opacity = 1.f;
        };

        explicit LUMENIKA_GL_API WboitPass(std::string name = "WboitPass");

        /**
         * \brief Appends one transparent draw submission for the next execute().
         */
        void submit(const Command& command) { m_commands.push_back(command); }

        /**
         * \brief Removes all queued commands, keeping any reserved capacity.
         */
        void clearQueue() noexcept { m_commands.clear(); }

        /**
         * \brief Sets the target color texture the composite result is blended into.
         * \param color Target color texture, typically GeometryPass::colorOutput().
         */
        void setTargetColor(gfx::Texture2DHandle color) noexcept { m_targetColor = color; }

        /**
         * \brief Sets the opaque geometry depth texture used for the accumulation depth test.
         * \param depth Depth texture from the opaque pass, typically GeometryPass::depthOutput().
         */
        void setGeometryDepth(gfx::Texture2DHandle depth) noexcept { m_geometryDepth = depth; }

        /**
         * \brief Allocates or resizes the internal accumulation and reveal textures.
         * \param textures Cache receiving the internal textures.
         * \param width Output width in pixels.
         * \param height Output height in pixels.
         */
        LUMENIKA_GL_API void setOutputSize(Texture2DCache& textures, int width, int height);

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        std::optional<Framebuffer> m_accumFbo;
        gfx::Texture2DHandle m_accumHandle;
        gfx::Texture2DHandle m_revealHandle;

        std::optional<Framebuffer> m_targetFbo;
        gfx::Texture2DHandle m_targetColor;
        gfx::Texture2DHandle m_geometryDepth;
        bool m_targetBound = false;

        std::optional<ShaderProgram> m_accumShader;
        std::optional<ShaderProgram> m_compositeShader;
        std::optional<VertexArray> m_vao;

        Texture2DCache* m_textures = nullptr;
        int m_width = 0;
        int m_height = 0;

        std::vector<Command> m_commands;

        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;
    };
} // namespace lmnk::gl
