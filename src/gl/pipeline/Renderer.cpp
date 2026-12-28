#include "lumenika/gl/pipeline/Renderer.h"

#include "lumenika/gfx/pipeline/Bindings.h"

#include <algorithm>
#include <cstdio>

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

        bool allInitialized = m_cameraUbo->isValid() && m_ambientUbo->isValid() && m_directionalUbo->isValid();
        if (!allInitialized)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Renderer::initialize(): frame-global UBO allocation failed\n");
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
