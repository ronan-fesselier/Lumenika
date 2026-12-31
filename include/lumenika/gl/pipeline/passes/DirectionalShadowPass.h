#pragma once

/**
 * \file DirectionalShadowPass.h
 * \brief Declares the depth-only render pass producing a directional shadow map.
 */

#include "lumenika/gfx/pipeline/RenderQueue.h"
#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gl/core/buffers/UniformBuffer.h"
#include "lumenika/gl/core/framebuffers/Framebuffer.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"
#include "lumenika/gl/resources/Texture2DCache.h"
#include "lumenika/math/Mat4.h"
#include "lumenika/math/Vec3.h"

#include <GlExport.h>

#include <optional>

namespace lmnk::gl
{
    /**
     * \brief Depth-only render pass producing one 2D shadow map from a directional light view.
     */
    class DirectionalShadowPass final : public RenderPass
    {
    public:
        explicit LUMENIKA_GL_API DirectionalShadowPass(std::string name = "DirectionalShadowPass");

        /**
         * \brief Appends one draw submission for the next execute(). Only mesh and transform are
         *        used, the material is ignored by this depth-only pass.
         */
        void submit(const gfx::RenderCommand& command) { m_queue.submit(command); }

        /**
         * \brief Removes all queued commands, keeping any reserved capacity.
         */
        void clearQueue() noexcept { m_queue.clear(); }

        /**
         * \brief Sets the light-space matrix (projection * view) used to render depth this frame.
         */
        LUMENIKA_GL_API void setLightSpaceMatrix(const float m[16]) noexcept;

        /**
         * \brief Allocates or resizes the shadow map depth texture.
         * \param textures Cache receiving the depth output texture.
         * \param width Shadow map width in pixels.
         * \param height Shadow map height in pixels.
         */
        LUMENIKA_GL_API void setResolution(Texture2DCache& textures, int width, int height);

        /**
         * \brief Returns the depth output handle, or an invalid handle before the first
         *        setResolution() call.
         */
        [[nodiscard]] gfx::Texture2DHandle depthOutput() const noexcept { return m_depthOutput; }

        /**
         * \brief Builds a light-space matrix (projection * view) for directional shadow mapping.
         * \param out Output light-space matrix stored in column-major order.
         * \param direction World-space light direction, normalized internally.
         * \param targetX Shadow target center X.
         * \param targetY Shadow target center Y.
         * \param targetZ Shadow target center Z.
         * \param sceneRadius Radius used to size the orthographic shadow frustum.
         * \param nearPlane Near clipping plane of the light projection.
         * \param farPlane Far clipping plane of the light projection.
         *
         * The light is placed at target - direction * (sceneRadius + nearPlane), looking at target.
         */
        static void buildLightSpaceMatrix(
            float out[16],
            const float direction[3],
            float targetX,
            float targetY,
            float targetZ,
            float sceneRadius,
            float nearPlane,
            float farPlane) noexcept
        {
            const auto dir = math::vec3normalize(direction);
            const float lx = targetX - dir[0] * (sceneRadius + nearPlane);
            const float ly = targetY - dir[1] * (sceneRadius + nearPlane);
            const float lz = targetZ - dir[2] * (sceneRadius + nearPlane);

            float view[16];
            float proj[16];
            math::mat4LookAt(view, lx, ly, lz, targetX, targetY, targetZ, 0.0f, 1.0f, 0.0f);
            math::mat4Ortho(proj, -sceneRadius, sceneRadius, -sceneRadius, sceneRadius, nearPlane, farPlane);
            math::mat4Mul(out, proj, view);
        }

    protected:
        LUMENIKA_GL_API bool initialize(RenderResources& resources) override;
        LUMENIKA_GL_API void begin(RenderResources& resources) override;
        LUMENIKA_GL_API void execute(RenderResources& resources) override;
        LUMENIKA_GL_API void end(RenderResources& resources) override;

    private:
        struct alignas(16) LightSpaceBlock
        {
            float matrix[16];
        };

        gfx::RenderQueue m_queue;
        std::optional<ShaderProgram> m_depthShader;
        std::optional<UniformBuffer<LightSpaceBlock>> m_lightSpaceUbo;
        LightSpaceBlock m_lightSpaceData{};

        std::optional<Framebuffer> m_framebuffer;
        gfx::Texture2DHandle m_depthOutput;
        int m_width = 0;
        int m_height = 0;

        GLint m_savedViewport[4] = { 0, 0, 0, 0 };
        GLint m_savedFramebuffer = 0;
        bool m_bound = false;
    };
} // namespace lmnk::gl
