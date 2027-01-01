#include "lumenika/gl/pipeline/Renderer.h"

#include "lumenika/gfx/pipeline/Bindings.h"
#include "lumenika/gl/core/textures/Texture2D.h"
#include "lumenika/gl/core/textures/TextureCube.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace lmnk::gl
{
    void Renderer::addPass(std::unique_ptr<RenderPass> pass)
    {
        if (!pass)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Renderer::addPass(): pass is null\n");
            return;
        }
        m_passes.push_back(PassEntry{ std::move(pass), false });
    }

    RenderPass* Renderer::pass(std::string_view name) noexcept
    {
        auto it = std::find_if(
            m_passes.begin(), m_passes.end(), [&](const PassEntry& entry) { return entry.pass->name() == name; });
        return it != m_passes.end() ? it->pass.get() : nullptr;
    }

    const RenderPass* Renderer::pass(std::string_view name) const noexcept
    {
        auto it = std::find_if(
            m_passes.begin(), m_passes.end(), [&](const PassEntry& entry) { return entry.pass->name() == name; });
        return it != m_passes.end() ? it->pass.get() : nullptr;
    }

    bool Renderer::removePass(std::string_view name)
    {
        auto it = std::find_if(
            m_passes.begin(), m_passes.end(), [&](const PassEntry& entry) { return entry.pass->name() == name; });
        if (it == m_passes.end())
        {
            return false;
        }
        m_passes.erase(it);
        return true;
    }

    bool Renderer::initialize(RenderResources& resources)
    {
        m_resources = &resources;

        m_cameraUbo.emplace();
        m_ambientUbo.emplace();
        m_directionalUbo.emplace();
        m_shadowMatricesUbo.emplace();
        m_punctualLightsSsbo.emplace();

        bool allInitialized = m_cameraUbo->isValid() && m_ambientUbo->isValid() && m_directionalUbo->isValid() &&
                              m_shadowMatricesUbo->isValid() && m_punctualLightsSsbo->isValid();
        if (!allInitialized)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Renderer::initialize(): frame-global UBO/SSBO allocation failed\n");
        }

        for (auto& entry : m_passes)
        {
            if (!entry.initialized)
            {
                entry.initialized = entry.pass->initialize(m_resources);
                if (!entry.initialized)
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: Renderer::initialize(): pass '%s' failed to initialize\n",
                        entry.pass->name().c_str());
                    allInitialized = false;
                }
            }
        }
        return allInitialized;
    }

    void Renderer::uploadFrameData()
    {
        if (!m_frameData.has_value())
        {
            return;
        }

        m_cameraUbo->upload(m_frameData->camera);
        m_cameraUbo->bind(gfx::UboBindings::CAMERA_BLOCK);

        m_ambientUbo->upload(m_frameData->ambientLight);
        m_ambientUbo->bind(gfx::UboBindings::AMBIENT_LIGHT_BLOCK);

        m_directionalUbo->upload(m_frameData->directionalLight);
        m_directionalUbo->bind(gfx::UboBindings::DIRECTIONAL_LIGHT_BLOCK);

        const FrameData& frame = *m_frameData;

        ShadowMatricesBlockData smb;
        if (frame.hasDirectionalShadow)
        {
            std::memcpy(smb.dirLightSpace, frame.directionalLightSpaceMatrix, sizeof(smb.dirLightSpace));
        }
        else
        {
            std::fill(std::begin(smb.dirLightSpace), std::end(smb.dirLightSpace), 0.0f);
            smb.dirLightSpace[14] = 2.0f;
            smb.dirLightSpace[15] = 1.0f;
        }

        const int nSpot = std::min(frame.spotShadowCount, static_cast<int>(gfx::PipelineLimits::MAX_SPOT_SHADOWS));
        const int nPoint = std::min(frame.pointShadowCount, static_cast<int>(gfx::PipelineLimits::MAX_POINT_SHADOWS));
        smb.shadowInfo[0] = nSpot;
        smb.shadowInfo[1] = nPoint;
        smb.shadowInfo[2] = frame.hasDirectionalShadow ? 1 : 0;
        smb.shadowInfo[3] = 0;

        for (int i = 0; i < nSpot; ++i)
        {
            if (frame.spotLightSpaceMatrices[static_cast<std::size_t>(i)] != nullptr)
            {
                std::memcpy(
                    smb.spotLightSpace[i],
                    frame.spotLightSpaceMatrices[static_cast<std::size_t>(i)],
                    sizeof(smb.spotLightSpace[i]));
            }
        }

        m_shadowMatricesUbo->upload(smb);
        m_shadowMatricesUbo->bind(gfx::UboBindings::SHADOW_MATRICES_BLOCK);

        if (!frame.lights.empty())
        {
            m_orderedLights.assign(frame.lights.begin(), frame.lights.end());
            std::stable_partition(m_orderedLights.begin(), m_orderedLights.end(), [](const auto& light) {
                return scene::PunctualLight::typeOf(light) == scene::PunctualLight::Type::Spot;
            });
            m_punctualLightsSsbo->upload(m_orderedLights.data(), m_orderedLights.size());
        }
        else
        {
            m_punctualLightsSsbo->upload(nullptr, 0);
        }
        m_punctualLightsSsbo->bind(gfx::SsboBindings::PUNCTUAL_LIGHTS_BLOCK);

        if (m_resources)
        {
            if (frame.hasDirectionalShadow)
            {
                if (const Texture2D* tex = m_resources->textures2D.get(frame.directionalShadowMap))
                {
                    tex->bind(gfx::TextureBindings::DIRECTIONAL_SHADOWMAP);
                }
            }

            for (int i = 0; i < nSpot; ++i)
            {
                if (const Texture2D* tex =
                        m_resources->textures2D.get(frame.spotShadowMaps[static_cast<std::size_t>(i)]))
                {
                    tex->bind(gfx::TextureBindings::SPOT_SHADOWMAP_BASE + static_cast<unsigned int>(i));
                }
            }

            for (int i = 0; i < nPoint; ++i)
            {
                if (const TextureCube* tex =
                        m_resources->texturesCube.get(frame.pointShadowMaps[static_cast<std::size_t>(i)]))
                {
                    tex->bind(gfx::TextureBindings::POINT_SHADOWMAP_BASE + static_cast<unsigned int>(i));
                }
            }

            if (frame.hasEnvMap)
            {
                if (const TextureCube* tex = m_resources->texturesCube.get(frame.envMap))
                {
                    tex->bind(gfx::TextureBindings::ENV_MAP);
                }
            }
        }
    }

    void Renderer::render()
    {
        if (!m_resources)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Renderer::render(): initialize() was never called\n");
            return;
        }

        if (!m_frameData.has_value())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Renderer::render(): setFrameData() was never called\n");
            return;
        }

        uploadFrameData();

        for (auto& entry : m_passes)
        {
            if (!entry.pass->isEnabled())
            {
                continue;
            }

            if (!entry.initialized)
            {
                entry.initialized = entry.pass->initialize(m_resources);
                if (!entry.initialized)
                {
                    std::fprintf(
                        stderr,
                        "[lumenika::gl] WARNING: Renderer::render(): pass '%s' failed to initialize, skipping\n",
                        entry.pass->name().c_str());
                    continue;
                }
            }

            entry.pass->begin(m_resources);
            entry.pass->execute(m_resources);
            entry.pass->end(m_resources);
        }
    }
} // namespace lmnk::gl
