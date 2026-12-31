#pragma once

/**
 * \file SpotShadowPass.h
 * \brief Declares the depth-only render pass generating 2D shadow maps for spot lights.
 */

#include "lumenika/gfx/pipeline/Bindings.h"
#include "lumenika/gfx/pipeline/RenderQueue.h"
#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/UniformBuffer.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"
#include "lumenika/gl/resources/Texture2DCache.h"
#include "lumenika/scene/lights/SpotLight.h"

#include <GlExport.h>

#include <array>
#include <optional>

namespace lmnk::gl
{
    /**
     * \brief Depth-only render pass producing one 2D shadow map per spot light.
     *
     * Up to gfx::PipelineLimits::MAX_SPOT_SHADOWS lights are rendered per frame, each into its own
     * depth texture and framebuffer. Lights are registered via addLight() before Renderer::render()
     * and the list resets every frame.
     */
    class SpotShadowPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API SpotShadowPass(std::string name = "SpotShadowPass");

        /**
         * \brief Appends one draw submission rendered into every active spot's shadow map this
         *        frame. Only mesh and transform are used, the material is ignored.
         *
         * The queue is cleared automatically in end(), unlike GeometryPass/DirectionalShadowPass,
         * since it has no meaning beyond the frame it was built for.
         */
        void submit(const gfx::RenderCommand& command) { m_queue.submit(command); }

        /**
         * \brief Registers a spot light for shadow rendering during the next frame.
         * \param spot Spot light descriptor.
         *
         * Must be called before Renderer::render(). Rejected once
         * gfx::PipelineLimits::MAX_SPOT_SHADOWS lights are already registered this frame.
         */
        LUMENIKA_GL_API void addLight(const scene::SpotLight& spot) noexcept;

        /**
         * \brief Sets the resolution used for all spot shadow maps.
         * \param textures Cache receiving the depth output textures.
         * \param width Shadow map width in pixels.
         * \param height Shadow map height in pixels.
         */
        LUMENIKA_GL_API void setResolution(Texture2DCache& textures, int width, int height);

        /**
         * \brief Returns the depth output handle for shadow map slot \p index.
         * \param index Slot index in [0, gfx::PipelineLimits::MAX_SPOT_SHADOWS).
         * \return Invalid handle if index is out of range or before the first setResolution() call.
         */
        [[nodiscard]] LUMENIKA_GL_API gfx::Texture2DHandle depthOutput(int index) const noexcept;

        /**
         * \brief Returns the light space matrix used for shadow map slot \p index this frame.
         * \param index Slot index in [0, gfx::PipelineLimits::MAX_SPOT_SHADOWS).
         * \return Pointer to 16 column-major floats, or \c nullptr if index is out of range.
         */
        [[nodiscard]] LUMENIKA_GL_API const float* lightSpaceMatrix(int index) const noexcept;

        /**
         * \brief Returns the number of active spot lights for the current frame.
         */
        [[nodiscard]] int lightCount() const noexcept { return m_lightCount; }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        LUMENIKA_GL_API bool allocateSlot(int index);

        struct alignas(16) LightSpaceBlock
        {
            float matrix[16];
        };

        static constexpr int MAX_SLOTS = static_cast<int>(gfx::PipelineLimits::MAX_SPOT_SHADOWS);

        gfx::RenderQueue m_queue;
        std::optional<ShaderProgram> m_depthShader;
        std::optional<UniformBuffer<LightSpaceBlock>> m_lightSpaceUbo;

        std::array<std::optional<Framebuffer>, MAX_SLOTS> m_framebuffers;
        std::array<gfx::Texture2DHandle, MAX_SLOTS> m_depthHandles;
        std::array<float[16], MAX_SLOTS> m_lightSpaceMatrices{};

        Texture2DCache* m_textures = nullptr;
        int m_width = 0;
        int m_height = 0;
        bool m_resolutionDirty = false;

        std::array<scene::SpotLight, MAX_SLOTS> m_pendingLights;
        int m_pendingCount = 0;
        int m_lightCount = 0;

        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;
        bool m_bound = false;
    };
} // namespace lmnk::gl
