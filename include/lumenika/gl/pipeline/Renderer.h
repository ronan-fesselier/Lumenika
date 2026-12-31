#pragma once

/**
 * \file Renderer.h
 * \brief Declares the frame renderer orchestrating an ordered list of render passes.
 */

#include "lumenika/gl/core/buffers/ShaderStorageBuffer.h"
#include "lumenika/gl/core/buffers/UniformBuffer.h"
#include "lumenika/gl/pipeline/FrameData.h"
#include "lumenika/gl/pipeline/RenderResources.h"
#include "lumenika/gl/pipeline/ShadowMatricesBlock.h"
#include "lumenika/gl/pipeline/passes/RenderPass.h"

#include <GlExport.h>

#include <memory>
#include <optional>
#include <string_view>
#include <type_traits>
#include <vector>

namespace lmnk::gl
{
    /**
     * \brief Executes an ordered sequence of render passes to produce one frame.
     *
     * Usage:
     * \code
     *   Renderer renderer;
     *   auto* pass = renderer.createPass<GeometryPass>("Opaque");
     *   renderer.initialize(resources);
     *   // per frame:
     *   renderer.setFrameData(frame);
     *   renderer.render();
     * \endcode
     */
    class Renderer final
    {
    public:
        Renderer() = default;

        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;
        Renderer(Renderer&&) = delete;
        Renderer& operator=(Renderer&&) = delete;

        /**
         * \brief Creates a pass in-place, transfers ownership to the renderer and returns a non-owning pointer.
         *
         * The pass is initialized lazily before its first execution.
         * \tparam PassType Concrete pass type inheriting from RenderPass.
         * \tparam Args     Constructor argument types forwarded to PassType.
         * \param  args     Arguments forwarded to the PassType constructor.
         * \return Raw non-owning pointer. Lifetime is managed by the renderer.
         */
        template <typename PassType, typename... Args>
        PassType* createPass(Args&&... args)
        {
            static_assert(std::is_base_of_v<RenderPass, PassType>, "PassType must inherit from gl::RenderPass");
            auto pass = std::make_unique<PassType>(std::forward<Args>(args)...);
            PassType* ptr = pass.get();
            addPass(std::move(pass));
            return ptr;
        }

        /**
         * \brief Transfers ownership of an already-constructed pass to the renderer.
         */
        LUMENIKA_GL_API void addPass(std::unique_ptr<RenderPass> pass);

        /**
         * \brief Returns a pass by name, or nullptr when no pass matches.
         */
        [[nodiscard]] LUMENIKA_GL_API RenderPass* pass(std::string_view name) noexcept;
        [[nodiscard]] LUMENIKA_GL_API const RenderPass* pass(std::string_view name) const noexcept;

        /**
         * \brief Removes one pass by name.
         * \return True when a pass was removed.
         */
        LUMENIKA_GL_API bool removePass(std::string_view name);

        /**
         * \brief Removes all registered passes.
         */
        void clear() { m_passes.clear(); }

        [[nodiscard]] std::size_t count() const noexcept { return m_passes.size(); }

        /**
         * \brief Stores the resource bundle and initializes all registered passes.
         *
         * Must be called once after passes are registered and before render().
         * Passes added after initialize() are initialized lazily on first render().
         * \param resources Non-owning cache bundle used to resolve handles during rendering.
         * \return False when at least one registered pass failed to initialize, true otherwise.
         */
        LUMENIKA_GL_API bool initialize(RenderResources& resources);

        /**
         * \brief Stores frame-global payloads consumed during the next render() call.
         */
        void setFrameData(const FrameData& data) { m_frameData = data; }

        /**
         * \brief Clears any previously stored frame-global payload.
         */
        void resetFrameData() { m_frameData.reset(); }

        /**
         * \brief Executes all enabled passes in registration order.
         *
         * Uploads the stored FrameData once, then calls initialize() (if not already done), begin(),
         * execute() and end() on each enabled pass. Must be called after initialize() and
         * setFrameData() each frame.
         */
        LUMENIKA_GL_API void render();

    private:
        LUMENIKA_GL_API void uploadFrameData();

        struct PassEntry
        {
            std::unique_ptr<RenderPass> pass;
            bool initialized = false;
        };

        std::vector<PassEntry> m_passes;

        RenderResources* m_resources = nullptr;
        std::optional<FrameData> m_frameData;

        std::optional<UniformBuffer<scene::Camera::GpuData>> m_cameraUbo;
        std::optional<UniformBuffer<scene::AmbientLight::GpuData>> m_ambientUbo;
        std::optional<UniformBuffer<scene::DirectionalLight::GpuData>> m_directionalUbo;
        std::optional<UniformBuffer<ShadowMatricesBlockData>> m_shadowMatricesUbo;
        std::optional<ShaderStorageBuffer<scene::PunctualLight::GpuData>> m_punctualLightsSsbo;
        std::vector<scene::PunctualLight::GpuData> m_orderedLights;
    };
} // namespace lmnk::gl
