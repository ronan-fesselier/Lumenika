#pragma once

/**
 * \file MeshData.h
 * \brief Declares the CPU-side mesh data container used before uploading geometry to a Mesh.
 */

#include "lumenika/gfx/buffers/VertexLayout.h"
#include "lumenika/gfx/mesh/MeshIndexType.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace lmnk::gfx
{
    /**
     * \brief CPU-side mesh data made of packed vertex attributes, indices and their layout description.
     */
    struct MeshData
    {
        /**
         * \brief Supported index storage formats.
         */
        using IndexType = gfx::MeshIndexType;

        std::vector<std::byte> vertexData; ///< Packed vertex buffer data matching the declared layout
        std::size_t vertexCount = 0;       ///< Number of vertices stored in vertexData
        gfx::VertexLayout layout;          ///< Vertex attribute layout describing the contents of vertexData

        std::vector<std::byte> indexData;        ///< Optional packed index buffer data
        std::size_t indexCount = 0;              ///< Number of indices stored in indexData
        IndexType indexType = IndexType::UInt32; ///< Index element format used by indexData

        /**
         * \brief Sets packed vertex bytes and derives vertexCount from layout stride.
         * \param data Pointer to packed vertex bytes, or nullptr when sizeBytes is zero.
         * \param sizeBytes Total size in bytes of packed vertex data.
         * \param inLayout Vertex layout describing one vertex entry.
         */
        void setVertexData(const void* data, std::size_t sizeBytes, const gfx::VertexLayout& inLayout)
        {
            if (sizeBytes > 0 && data == nullptr)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gfx] WARNING: MeshData::setVertexData(): data must be non-null when "
                    "sizeBytes > 0\n");
                return;
            }

            layout = inLayout;
            vertexData.resize(sizeBytes);
            if (sizeBytes > 0)
            {
                std::memcpy(vertexData.data(), data, sizeBytes);
            }

            const std::size_t stride = layout.stride();
            if (stride != 0 && sizeBytes % stride != 0)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gfx] WARNING: MeshData::setVertexData(): sizeBytes is not a multiple of layout "
                    "stride\n");
            }
            vertexCount = (stride > 0) ? (sizeBytes / stride) : 0;
        }

        /**
         * \brief Sets packed index bytes with explicit type and count.
         * \param data Pointer to packed index bytes, or nullptr when count is zero.
         * \param count Number of index elements.
         * \param type Index element format.
         */
        void setIndexData(const void* data, std::size_t count, IndexType type)
        {
            if (type != IndexType::UInt16 && type != IndexType::UInt32)
            {
                std::fprintf(stderr, "[lumenika::gfx] WARNING: MeshData::setIndexData(): invalid index type\n");
                return;
            }

            const std::size_t elemSize = (type == IndexType::UInt16) ? sizeof(std::uint16_t) : sizeof(std::uint32_t);
            const std::size_t sizeBytes = count * elemSize;

            if (sizeBytes > 0 && data == nullptr)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gfx] WARNING: MeshData::setIndexData(): data must be non-null when count > 0\n");
                return;
            }

            indexType = type;
            indexCount = count;

            indexData.resize(sizeBytes);
            if (sizeBytes > 0)
            {
                std::memcpy(indexData.data(), data, sizeBytes);
            }
        }
    };
} // namespace lmnk::gfx
