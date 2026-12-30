#pragma once

/**
 * \file TransparentPass.h
 * \brief Declares the transparent render pass performing back-to-front sorted alpha blending.
 */

#include "lumenika/gfx/pipeline/RenderQueue.h"
#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/UniformBuffer.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"
#include "lumenika/gl/pipeline/ObjectBlock.h"

#include <GlExport.h>

#include <optional>

namespace lmnk::gl
{
    /**
     * \brief Sorts submitted commands back-to-front from the camera, then draws them with depth
     *        writes disabled so transparent surfaces blend correctly.
     *
     * Each command is drawn twice (back faces, then front faces) so a convex transparent object
     * composites correctly against itself even when alone in the scene.
     */
    class TransparentPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API TransparentPass(std::string name = "TransparentPass");

        /**
         * \brief Appends one draw submission for the next execute().
         */
        void submit(const gfx::RenderCommand& command) { m_queue.submit(command); }

        /**
         * \brief Removes all queued commands, keeping any reserved capacity.
         */
        void clearQueue() noexcept { m_queue.clear(); }

        /**
         * \brief Returns the queue of commands this pass will draw on its next execute().
         */
        [[nodiscard]] const gfx::RenderQueue& queue() const noexcept { return m_queue; }

        /**
         * \brief Sets the world-space camera position used for back-to-front sorting.
         */
        void setCameraPosition(float x, float y, float z) noexcept
        {
            m_cameraPos[0] = x;
            m_cameraPos[1] = y;
            m_cameraPos[2] = z;
        }

        /**
         * \brief Sets the target textures receiving the transparent composite.
         * \param color Target color texture, typically GeometryPass::colorOutput().
         * \param depth Optional target depth texture, typically GeometryPass::depthOutput().
         */
        void setTargetTextures(gfx::Texture2DHandle color, gfx::Texture2DHandle depth = {}) noexcept
        {
            m_targetColor = color;
            m_targetDepth = depth;
        }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        gfx::RenderQueue m_queue;
        std::optional<UniformBuffer<ObjectBlock>> m_objectUbo;

        std::optional<Framebuffer> m_targetFbo;
        gfx::Texture2DHandle m_targetColor;
        gfx::Texture2DHandle m_targetDepth;
        bool m_targetBound = false;

        float m_cameraPos[3] = { 0.0f, 0.0f, 0.0f };

        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;
    };
} // namespace lmnk::gl
