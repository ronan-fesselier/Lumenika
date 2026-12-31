#pragma once

/**
 * \file PointShadowPass.h
 * \brief Declares the depth-only render pass generating cube-map shadows for point lights.
 */

#include "lumenika/gfx/pipeline/Bindings.h"
#include "lumenika/gfx/pipeline/RenderQueue.h"
#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/UniformBuffer.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"
#include "lumenika/gl/resources/TextureCubeCache.h"
#include "lumenika/scene/lights/PointLight.h"

#include <GlExport.h>

#include <array>
#include <cstddef>
#include <optional>

namespace lmnk::gl
{
    /**
     * \brief Depth-only render pass producing one cube map shadow per point light.
     *
     * Each point light is rendered in a single draw call using a geometry shader that
     * amplifies every triangle to all 6 cube faces via gl_Layer (layered rendering).
     */
    class PointShadowPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API PointShadowPass(std::string name = "PointShadowPass");

        /**
         * \brief Appends one draw submission rendered into every active light's cube shadow map
         *        this frame. Only mesh and transform are used, the material is ignored.
         *
         * The queue is cleared automatically in end(), unlike GeometryPass/DirectionalShadowPass,
         * since it has no meaning beyond the frame it was built for.
         */
        void submit(const gfx::RenderCommand& command) { m_queue.submit(command); }

        /**
         * \brief Registers a point light for shadow rendering during the next frame.
         * \param point Point light descriptor.
         *
         * Must be called before Renderer::render(). Rejected once
         * gfx::PipelineLimits::MAX_POINT_SHADOWS lights are already registered this frame.
         */
        LUMENIKA_GL_API void addLight(const scene::PointLight& point) noexcept;

        /**
         * \brief Sets the cube face resolution used for all point shadow maps.
         * \param textures Cache receiving the depth cube map outputs.
         * \param size Cube face width and height in pixels.
         */
        LUMENIKA_GL_API void setResolution(TextureCubeCache& textures, int size);

        /**
         * \brief Returns the depth cube map handle for shadow slot \p index.
         * \param index Slot index in [0, gfx::PipelineLimits::MAX_POINT_SHADOWS).
         * \return Invalid handle if index is out of range or before the first setResolution() call.
         */
        [[nodiscard]] LUMENIKA_GL_API gfx::TextureCubeHandle depthOutput(int index) const noexcept;

        /**
         * \brief Returns the far plane distance used to normalize depth for shadow slot \p index.
         * \param index Slot index in [0, gfx::PipelineLimits::MAX_POINT_SHADOWS).
         * \return 0.0f if index is out of range.
         */
        [[nodiscard]] LUMENIKA_GL_API float farPlane(int index) const noexcept;

        /**
         * \brief Returns the number of active point lights for the current frame.
         */
        [[nodiscard]] int lightCount() const noexcept { return m_lightCount; }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        LUMENIKA_GL_API bool allocateSlot(int index);

        struct alignas(16) ShadowDepthBlock
        {
            float lightSpaceMatrix[6][16];
            float lightPosAndFar[4];
        };

        static_assert(offsetof(ShadowDepthBlock, lightSpaceMatrix) == 0);
        static_assert(offsetof(ShadowDepthBlock, lightPosAndFar) == 384);
        static_assert(sizeof(ShadowDepthBlock) == 400);

        static constexpr int MAX_SLOTS = static_cast<int>(gfx::PipelineLimits::MAX_POINT_SHADOWS);

        gfx::RenderQueue m_queue;
        std::optional<ShaderProgram> m_depthShader;
        std::optional<UniformBuffer<ShadowDepthBlock>> m_shadowDepthUbo;

        std::array<std::optional<Framebuffer>, MAX_SLOTS> m_framebuffers;
        std::array<gfx::TextureCubeHandle, MAX_SLOTS> m_cubeHandles;
        std::array<float, MAX_SLOTS> m_farPlanes{};

        TextureCubeCache* m_textures = nullptr;
        int m_size = 0;
        bool m_resolutionDirty = false;

        std::array<scene::PointLight, MAX_SLOTS> m_pendingLights;
        int m_pendingCount = 0;
        int m_lightCount = 0;

        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;
        bool m_bound = false;
    };
} // namespace lmnk::gl
