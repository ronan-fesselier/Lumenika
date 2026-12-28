#pragma once

/**
 * \file RenderPass.h
 * \brief Declares the backend-neutral contract implemented by all rendering passes.
 */

#include <string>
#include <utility>

namespace lmnk::gfx
{
    /**
     * \brief Backend-neutral contract for one stage of a Renderer pipeline.
     *
     * RenderPass knows nothing about any concrete backend. The resources a pass needs to execute
     * (framebuffers, resource caches, ...) are passed through \p backendContext as an opaque
     * pointer. A concrete backend (for example lmnk::gl::RenderPass) defines what that pointer
     * actually points to and is responsible for casting it back in its own execute() override.
     */
    class RenderPass
    {
    public:
        virtual ~RenderPass() = default;

        RenderPass(const RenderPass&) = delete;
        RenderPass& operator=(const RenderPass&) = delete;
        RenderPass(RenderPass&&) = delete;
        RenderPass& operator=(RenderPass&&) = delete;

        /**
         * \brief Returns the human-readable pass name.
         */
        [[nodiscard]] const std::string& name() const noexcept { return m_name; }

        /**
         * \brief Returns whether the pass is enabled.
         */
        [[nodiscard]] bool isEnabled() const noexcept { return m_enabled; }

        /**
         * \brief Enables or disables execution of the pass.
         * \param enabled New enabled state.
         */
        void setEnabled(bool enabled) noexcept { m_enabled = enabled; }

        /**
         * \brief Performs one-time initialization of resources used by the pass.
         * \param backendContext Opaque pointer to backend-specific resources (caches, targets, ...).
         * \return False when initialization failed, true otherwise.
         */
        virtual bool initialize(void* backendContext) = 0;

        /**
         * \brief Begins the pass and prepares its render targets or state.
         * \param backendContext Opaque pointer to backend-specific resources (caches, targets, ...).
         */
        virtual void begin(void* backendContext) = 0;

        /**
         * \brief Executes the main rendering work of the pass.
         *
         * A pass owns whatever commands it draws (for example a RenderQueue it exposes its own
         * submit()/clear() for) rather than receiving them as a parameter here.
         * \param backendContext Opaque pointer to backend-specific resources (caches, targets, ...).
         */
        virtual void execute(void* backendContext) = 0;

        /**
         * \brief Ends the pass and restores any state it owns.
         * \param backendContext Opaque pointer to backend-specific resources (caches, targets, ...).
         */
        virtual void end(void* backendContext) = 0;

    protected:
        /**
         * \brief Creates a render pass with a fixed display name.
         * \param name Human-readable pass name.
         */
        explicit RenderPass(std::string name)
            : m_name{ std::move(name) }
        {}

    private:
        std::string m_name;
        bool m_enabled = true;
    };
} // namespace lmnk::gfx
