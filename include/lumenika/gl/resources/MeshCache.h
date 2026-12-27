#pragma once

/**
 * \file MeshCache.h
 * \brief Declares the cache used to store Mesh instances.
 */

#include "lumenika/gfx/mesh/MeshData.h"
#include "lumenika/gfx/resources/ResourceCache.h"
#include "lumenika/gl/mesh/Mesh.h"

#include <cstdio>
#include <utility>

namespace lmnk::gl
{
    /**
     * \brief Cache of meshes keyed by MeshHandle.
     */
    class MeshCache final : public gfx::ResourceCache<gfx::MeshTag, Mesh>
    {
    public:
        /**
         * \brief Creates a mesh from a MeshData container and stores it in the cache.
         * \param data CPU-side mesh data passed to Mesh::create().
         * \param usage Usage hint applied to uploaded GPU buffers.
         * \return A stable handle referencing the cached mesh, or an invalid handle on failure.
         */
        [[nodiscard]] gfx::MeshHandle create(const gfx::MeshData& data, Buffer::Usage usage = Buffer::Usage::StaticDraw)
        {
            Mesh mesh = Mesh::create(data, usage);
            if (!mesh.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: MeshCache::create(): mesh creation from MeshData failed\n");
                return {};
            }
            return add(std::move(mesh));
        }

        /**
         * \brief Creates a mesh from a descriptor and stores it in the cache.
         * \param desc Vertex/index buffer description passed to Mesh::create().
         * \return A stable handle referencing the cached mesh, or an invalid handle on failure.
         */
        [[nodiscard]] gfx::MeshHandle create(const Mesh::Desc& desc)
        {
            Mesh mesh = Mesh::create(desc);
            if (!mesh.isValid())
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: MeshCache::create(): mesh creation from Desc failed\n");
                return {};
            }
            return add(std::move(mesh));
        }
    };
} // namespace lmnk::gl
