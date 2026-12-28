#pragma once

/**
 * \file GeometryPass.h
 * \brief Declares the forward opaque/transparent geometry pass resolving and drawing a RenderQueue.
 */

#include "lumenika/gfx/pipeline/RenderQueue.h"
#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/UniformBuffer.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"
#include "lumenika/gl/pipeline/ObjectBlock.h"
#include "lumenika/gl/resources/Texture2DCache.h"

#include <GlExport.h>

#include <optional>

namespace lmnk::gl
{
    /**
     * \brief Resolves each gfx::RenderCommand in its own RenderQueue and issues its draw call.
     *
     * Owns its output color and depth textures. Call setOutputSize() once before the first
     * render(), and again on resize.
     */
    class GeometryPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API GeometryPass(std::string name);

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
         * \brief Allocates or resizes the pass's output color and depth textures.
         * \param textures Cache receiving the new color and depth output textures.
         * \param width Output width in pixels.
         * \param height Output height in pixels.
         */
        LUMENIKA_GL_API void setOutputSize(Texture2DCache& textures, int width, int height);

        /**
         * \brief Returns the current color output handle, or an invalid handle before the first
         *        setOutputSize() call.
         */
        [[nodiscard]] gfx::Texture2DHandle colorOutput() const noexcept { return m_colorOutput; }

        /**
         * \brief Returns the current depth output handle, or an invalid handle before the first
         *        setOutputSize() call.
         */
        [[nodiscard]] gfx::Texture2DHandle depthOutput() const noexcept { return m_depthOutput; }

        /**
         * \brief Returns the current output width in pixels, or 0 before the first setOutputSize().
         */
        [[nodiscard]] int outputWidth() const noexcept { return m_width; }

        /**
         * \brief Returns the current output height in pixels, or 0 before the first setOutputSize().
         */
        [[nodiscard]] int outputHeight() const noexcept { return m_height; }

        /**
         * \brief Configures color buffer clearing at the start of each execute().
         * \param clear Whether to clear the color buffer.
         * \param r Red component of the clear color.
         * \param g Green component.
         * \param b Blue component.
         * \param a Alpha component.
         */
        void setClearColor(bool clear, float r = 0.0f, float g = 0.0f, float b = 0.0f, float a = 1.0f) noexcept
        {
            m_clearColor.clear = clear;
            m_clearColor.value[0] = r;
            m_clearColor.value[1] = g;
            m_clearColor.value[2] = b;
            m_clearColor.value[3] = a;
        }

        /**
         * \brief Configures depth buffer clearing at the start of each execute().
         * \param clear Whether to clear the depth buffer.
         * \param depth Depth clear value.
         */
        void setClearDepth(bool clear, float depth = 1.0f) noexcept
        {
            m_clearDepth.clear = clear;
            m_clearDepth.value = depth;
        }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        gfx::RenderQueue m_queue;
        std::optional<UniformBuffer<ObjectBlock>> m_objectUbo;

        std::optional<Framebuffer> m_framebuffer;
        gfx::Texture2DHandle m_colorOutput;
        gfx::Texture2DHandle m_depthOutput;
        int m_width = 0;
        int m_height = 0;
        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;
        bool m_bound = false;

        struct ClearColor
        {
            bool clear = true;
            float value[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
        } m_clearColor;

        struct ClearDepth
        {
            bool clear = true;
            float value = 1.0f;
        } m_clearDepth;
    };
} // namespace lmnk::gl
