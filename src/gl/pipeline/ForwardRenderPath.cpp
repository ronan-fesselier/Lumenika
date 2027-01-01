#include "lumenika/gl/pipeline/ForwardRenderPath.h"

#include "lumenika/gl/pipeline/passes/AxesPass.h"
#include "lumenika/gl/pipeline/passes/GridPass.h"
#include "lumenika/gl/pipeline/passes/TransparentPass.h"
#include "lumenika/gl/pipeline/passes/WboitPass.h"
#include "lumenika/gl/resources/Texture2DCache.h"

#include <cstdio>

namespace lmnk::gl
{
    ForwardRenderPath::ForwardRenderPath()
    {
        m_geometryOwned = std::make_unique<GeometryPass>("Geometry");
        m_geometryPass = m_geometryOwned.get();
    }

    void ForwardRenderPath::setSkybox(gfx::TextureCubeHandle cubeMap) noexcept
    {
        if (!checkNotInitialized("setSkybox"))
        {
            return;
        }
        if (m_pendingSkybox)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: ForwardRenderPath::setSkybox(): replacing previously registered skybox "
                "pass\n");
        }
        m_pendingSkybox = std::make_unique<SkyboxPass>("Skybox");
        m_pendingSkybox->setCubeMap(cubeMap);
    }

    void ForwardRenderPath::setPostProcess(std::string fragSrc)
    {
        if (!checkNotInitialized("setPostProcess"))
        {
            return;
        }
        if (m_hasPostProcess)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: ForwardRenderPath::setPostProcess(): replacing previously registered "
                "post-process effect source\n");
        }
        m_pendingPostProcessSrc = std::move(fragSrc);
        m_hasPostProcess = true;
    }

    bool ForwardRenderPath::initialize(RenderResources& resources, int width, int height)
    {
        m_resources = &resources;
        m_textures = &resources.textures2D;

        for (auto& shadowPass : m_shadowPasses)
        {
            m_renderer.addPass(std::move(shadowPass));
        }
        m_shadowPasses.clear();

        m_renderer.addPass(std::move(m_geometryOwned));

        if (m_pendingSkybox)
        {
            m_skyboxPass = m_pendingSkybox.get();
            m_renderer.addPass(std::move(m_pendingSkybox));
        }

        if (m_transparentPass)
        {
            m_renderer.addPass(std::move(m_transparentPass));
        }

        for (auto& overlayPass : m_overlayPasses)
        {
            m_renderer.addPass(std::move(overlayPass));
        }
        m_overlayPasses.clear();

        if (m_hasPostProcess)
        {
            m_postProcessPass = m_renderer.createPass<PostProcessPass>("PostProcess");
            m_postProcessPass->setEffectSource(m_pendingPostProcessSrc);
            m_postProcessPass->setOutputSize(resources.textures2D, width, height);
        }

        m_presentPass = m_renderer.createPass<PresentPass>("Present");

        m_geometryPass->setOutputSize(resources.textures2D, width, height);
        m_geometryPass->setClearColor(true, m_clearColor[0], m_clearColor[1], m_clearColor[2], m_clearColor[3]);
        m_geometryPass->setClearDepth(true, 1.0f);

        const bool rendererReady = m_renderer.initialize(resources);

        m_width = width;
        m_height = height;
        rewireTargets();

        m_presentPass->setTonemapEnabled(m_tonemapEnabled);
        m_presentPass->setGammaEnabled(m_gammaEnabled);

        return rendererReady && m_geometryPass->colorOutput().isValid();
    }

    void ForwardRenderPath::setOutputSize(int width, int height)
    {
        if (!m_resources || !m_textures)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: ForwardRenderPath::setOutputSize(): initialize() not called yet\n");
            return;
        }
        if (width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: ForwardRenderPath::setOutputSize(): invalid dimensions\n");
            return;
        }
        if (width == m_width && height == m_height)
        {
            return;
        }

        m_width = width;
        m_height = height;

        if (m_geometryPass)
        {
            m_geometryPass->setOutputSize(*m_textures, width, height);
        }
        if (m_postProcessPass)
        {
            m_postProcessPass->setOutputSize(*m_textures, width, height);
        }

        rewireTargets();
    }

    void ForwardRenderPath::render(const FrameData& frame)
    {
        if (!m_resources)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: ForwardRenderPath::render(): initialize() not called yet\n");
            return;
        }
        m_renderer.setFrameData(frame);
        m_renderer.render();
    }

    void ForwardRenderPath::rewireTargets()
    {
        if (!m_geometryPass)
        {
            return;
        }

        const gfx::Texture2DHandle color = m_geometryPass->colorOutput();
        const gfx::Texture2DHandle depth = m_geometryPass->depthOutput();

        if (m_skyboxPass)
        {
            m_skyboxPass->setTargetTextures(color, depth);
        }

        if (m_transparentPassRaw)
        {
            if (auto* wboit = dynamic_cast<WboitPass*>(m_transparentPassRaw))
            {
                wboit->setTargetColor(color);
                wboit->setGeometryDepth(depth);
                wboit->setOutputSize(*m_textures, m_width, m_height);
            }
            else if (auto* transparent = dynamic_cast<TransparentPass*>(m_transparentPassRaw))
            {
                transparent->setTargetTextures(color, depth);
            }
        }

        for (RenderPass* overlay : m_overlayPassesRaw)
        {
            if (auto* grid = dynamic_cast<GridPass*>(overlay))
            {
                grid->setTargetTextures(color, depth);
            }
            else if (auto* axes = dynamic_cast<AxesPass*>(overlay))
            {
                axes->setTargetTextures(color, depth);
            }
        }

        gfx::Texture2DHandle presentInput = color;
        if (m_postProcessPass)
        {
            m_postProcessPass->setInput(color);
            presentInput = m_postProcessPass->colorOutput();
        }

        if (m_presentPass)
        {
            m_presentPass->setInput(presentInput);
        }
    }

    bool ForwardRenderPath::checkNotInitialized(const char* caller) const noexcept
    {
        if (m_resources != nullptr)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: ForwardRenderPath::%s(): called after initialize(), ignored\n",
                caller);
            return false;
        }
        return true;
    }
} // namespace lmnk::gl
