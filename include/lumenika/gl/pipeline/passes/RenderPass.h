#pragma once

/**
 * \file RenderPass.h
 * \brief Declares the GL intermediate base casting the opaque backend context to RenderResources.
 */

#include "lumenika/gfx/pipeline/passes/RenderPass.h"
#include "lumenika/gl/pipeline/RenderResources.h"

#include <cstdio>
#include <string>
#include <utility>

namespace lmnk::gl
{
    /**
     * \brief GL render pass base, resolving gfx::RenderPass's opaque backend context to RenderResources.
     *
     * Concrete GL passes derive from this class and override the typed overloads (taking a
     * RenderResources&) instead of the void*-based gfx::RenderPass virtuals.
     */
    class RenderPass : public gfx::RenderPass
    {
    public:
        bool initialize(void* backendContext) final
        {
            if (!backendContext)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: RenderPass::initialize(): backendContext is null\n");
                return false;
            }
            return initialize(resources(backendContext));
        }

        void begin(void* backendContext) final
        {
            if (!backendContext)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: RenderPass::begin(): backendContext is null\n");
                return;
            }
            begin(resources(backendContext));
        }

        void execute(void* backendContext) final
        {
            if (!backendContext)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: RenderPass::execute(): backendContext is null\n");
                return;
            }
            execute(resources(backendContext));
        }

        void end(void* backendContext) final
        {
            if (!backendContext)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: RenderPass::end(): backendContext is null\n");
                return;
            }
            end(resources(backendContext));
        }

    protected:
        explicit RenderPass(std::string name)
            : gfx::RenderPass{ std::move(name) }
        {}

        /**
         * \brief Performs one-time initialization of GL resources used by the pass.
         * \param resources Cache bundle used to resolve mesh, material, shader and texture handles.
         * \return False when initialization failed, true otherwise.
         */
        virtual bool initialize(RenderResources& resources) = 0;

        /**
         * \brief Begins the pass and prepares its render targets or state.
         * \param resources Cache bundle used to resolve mesh, material, shader and texture handles.
         */
        virtual void begin(RenderResources& resources) = 0;

        /**
         * \brief Executes the main rendering work of the pass.
         * \param resources Cache bundle used to resolve mesh, material, shader and texture handles.
         */
        virtual void execute(RenderResources& resources) = 0;

        /**
         * \brief Ends the pass and restores any state it owns.
         * \param resources Cache bundle used to resolve mesh, material, shader and texture handles.
         */
        virtual void end(RenderResources& resources) = 0;

    private:
        static RenderResources& resources(void* backendContext)
        {
            return *static_cast<RenderResources*>(backendContext);
        }
    };
} // namespace lmnk::gl
