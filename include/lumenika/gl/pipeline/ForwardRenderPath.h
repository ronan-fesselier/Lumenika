#pragma once

/**
 * \file ForwardRenderPath.h
 * \brief Declares a fluent configuration facade chaining the standard forward rendering passes.
 */

#include "lumenika/gl/pipeline/FrameData.h"
#include "lumenika/gl/pipeline/RenderResources.h"
#include "lumenika/gl/pipeline/Renderer.h"
#include "lumenika/gl/pipeline/passes/GeometryPass.h"
#include "lumenika/gl/pipeline/passes/PostProcessPass.h"
#include "lumenika/gl/pipeline/passes/PresentPass.h"
#include "lumenika/gl/pipeline/passes/SkyboxPass.h"
#include "lumenika/gl/resources/TextureCubeCache.h"

#include <GlExport.h>

#include <memory>
#include <string>
#include <type_traits>
#include <vector>

namespace lmnk::gl
{
    /**
     * \brief Configuration facade enchaining Shadow -> Geometry -> Skybox -> Transparent -> Overlays
     *        -> PostProcess -> Present over a Renderer, instead of wiring each pass by hand.
     *
     * Passes are registered with the Renderer in this order by initialize(), regardless of the
     * order addShadowPass()/setSkybox()/enableTransparency()/addOverlay() were called.
     */
    class ForwardRenderPath final
    {
    public:
        LUMENIKA_GL_API ForwardRenderPath();

        /**
         * \brief Returns GeometryPass, created by the constructor.
         */
        [[nodiscard]] GeometryPass& geometryPass() noexcept { return *m_geometryPass; }

        /**
         * \brief Registers a shadow pass, executed before Geometry.
         * \tparam TShadow Concrete shadow pass type (DirectionalShadowPass, SpotShadowPass, PointShadowPass).
         */
        template <typename TShadow>
        TShadow* addShadowPass(std::string name)
        {
            static_assert(std::is_base_of_v<RenderPass, TShadow>, "TShadow must inherit from gl::RenderPass");
            if (!checkNotInitialized("addShadowPass"))
            {
                return nullptr;
            }
            auto pass = std::make_unique<TShadow>(std::move(name));
            TShadow* ptr = pass.get();
            m_shadowPasses.push_back(std::move(pass));
            return ptr;
        }

        /**
         * \brief Enables a static cube map background via SkyboxPass.
         */
        LUMENIKA_GL_API void setSkybox(gfx::TextureCubeHandle cubeMap) noexcept;

        /**
         * \brief Registers the transparent pass, mutually exclusive with any other call to this method.
         * \tparam TTransparent Concrete transparent pass type (TransparentPass or WboitPass).
         */
        template <typename TTransparent>
        TTransparent* enableTransparency(std::string name = "Transparent")
        {
            static_assert(std::is_base_of_v<RenderPass, TTransparent>, "TTransparent must inherit from gl::RenderPass");
            if (!checkNotInitialized("enableTransparency"))
            {
                return nullptr;
            }
            if (m_transparentPass)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: ForwardRenderPath::enableTransparency(): replacing previously "
                    "registered transparent pass\n");
            }
            auto pass = std::make_unique<TTransparent>(std::move(name));
            TTransparent* ptr = pass.get();
            m_transparentPassRaw = ptr;
            m_transparentPass = std::move(pass);
            return ptr;
        }

        /**
         * \brief Registers an overlay pass, drawn after the transparent pass and before PostProcess.
         * \tparam TOverlay Concrete overlay pass type (GridPass, AxesPass).
         */
        template <typename TOverlay>
        TOverlay* addOverlay(std::string name)
        {
            static_assert(std::is_base_of_v<RenderPass, TOverlay>, "TOverlay must inherit from gl::RenderPass");
            if (!checkNotInitialized("addOverlay"))
            {
                return nullptr;
            }
            auto pass = std::make_unique<TOverlay>(std::move(name));
            TOverlay* ptr = pass.get();
            m_overlayPassesRaw.push_back(ptr);
            m_overlayPasses.push_back(std::move(pass));
            return ptr;
        }

        /**
         * \brief Enables a fullscreen post-process effect via PostProcessPass.
         * \param fragSrc GLSL fragment shader source, see PostProcessPass::setEffectSource().
         */
        LUMENIKA_GL_API void setPostProcess(std::string fragSrc);

        /**
         * \brief Configures GeometryPass's clear color.
         */
        void setClearColor(float r, float g, float b, float a = 1.0f) noexcept
        {
            m_clearColor[0] = r;
            m_clearColor[1] = g;
            m_clearColor[2] = b;
            m_clearColor[3] = a;
            if (m_geometryPass)
            {
                m_geometryPass->setClearColor(true, r, g, b, a);
            }
        }

        /**
         * \brief Configures PresentPass's ACES filmic tonemap toggle.
         */
        void setTonemapEnabled(bool enabled) noexcept
        {
            m_tonemapEnabled = enabled;
            if (m_presentPass)
            {
                m_presentPass->setTonemapEnabled(enabled);
            }
        }

        /**
         * \brief Configures PresentPass's gamma correction toggle.
         */
        void setGammaEnabled(bool enabled) noexcept
        {
            m_gammaEnabled = enabled;
            if (m_presentPass)
            {
                m_presentPass->setGammaEnabled(enabled);
            }
        }

        /**
         * \brief Registers every configured pass with the underlying Renderer in canonical order,
         *        initializes it and allocates the first render target at (width, height).
         * \return False when any pass failed to initialize.
         */
        LUMENIKA_GL_API bool initialize(RenderResources& resources, int width, int height);

        /**
         * \brief Resizes GeometryPass/PostProcess outputs and rewires every known pass's render
         *        targets. No-op if (width, height) is unchanged since the last call.
         */
        LUMENIKA_GL_API void setOutputSize(int width, int height);

        /**
         * \brief Uploads frame and renders every enabled pass in order.
         */
        LUMENIKA_GL_API void render(const FrameData& frame);

        /**
         * \brief Returns a pass by name, cast to TPass, or nullptr if absent or of a different type.
         */
        template <typename TPass>
        [[nodiscard]] TPass* get(std::string_view name) noexcept
        {
            return dynamic_cast<TPass*>(m_renderer.pass(name));
        }

    private:
        LUMENIKA_GL_API void rewireTargets();
        LUMENIKA_GL_API bool checkNotInitialized(const char* caller) const noexcept;

        Renderer m_renderer;
        RenderResources* m_resources = nullptr;
        Texture2DCache* m_textures = nullptr;

        std::unique_ptr<GeometryPass> m_geometryOwned;
        GeometryPass* m_geometryPass = nullptr;
        SkyboxPass* m_skyboxPass = nullptr;
        PostProcessPass* m_postProcessPass = nullptr;
        PresentPass* m_presentPass = nullptr;

        std::unique_ptr<SkyboxPass> m_pendingSkybox;
        std::string m_pendingPostProcessSrc;
        bool m_hasPostProcess = false;

        std::vector<std::unique_ptr<RenderPass>> m_shadowPasses;
        std::unique_ptr<RenderPass> m_transparentPass;
        RenderPass* m_transparentPassRaw = nullptr;
        std::vector<std::unique_ptr<RenderPass>> m_overlayPasses;
        std::vector<RenderPass*> m_overlayPassesRaw;

        float m_clearColor[4] = { 0.f, 0.f, 0.f, 1.f };
        bool m_tonemapEnabled = true;
        bool m_gammaEnabled = true;

        int m_width = 0;
        int m_height = 0;
    };
} // namespace lmnk::gl
