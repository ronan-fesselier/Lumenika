#include "lumenika/gl/mesh/Mesh.h"

#include "lumenika/gfx/mesh/MeshData.h"

#include <cstdint>
#include <cstdio>
#include <utility>

namespace lmnk::gl
{
    Mesh::Mesh(Mesh&& other) noexcept
        : m_vao{ std::move(other.m_vao) },
          m_vbo{ std::move(other.m_vbo) },
          m_ebo{ std::move(other.m_ebo) },
          m_instanceVbo{ std::move(other.m_instanceVbo) },
          m_vertexCount{ other.m_vertexCount },
          m_indexCount{ other.m_indexCount },
          m_indexType{ other.m_indexType },
          m_vertexAttributeCount{ other.m_vertexAttributeCount },
          m_instanceLayoutConfigured{ other.m_instanceLayoutConfigured },
          m_instanceFirstLocation{ other.m_instanceFirstLocation },
          m_instanceDivisor{ other.m_instanceDivisor },
          m_instanceAttributeCount{ other.m_instanceAttributeCount },
          m_instanceStride{ other.m_instanceStride }
    {
        other.m_vao.reset();
        other.m_vbo.reset();
        other.m_ebo.reset();
        other.m_instanceVbo.reset();
        other.m_vertexCount = 0;
        other.m_indexCount = 0;
        other.m_indexType = IndexType::UInt32;
        other.m_vertexAttributeCount = 0;
        other.m_instanceLayoutConfigured = false;
        other.m_instanceFirstLocation = 0;
        other.m_instanceDivisor = 0;
        other.m_instanceAttributeCount = 0;
        other.m_instanceStride = 0;
    }

    Mesh& Mesh::operator=(Mesh&& other) noexcept
    {
        if (this != &other)
        {
            m_vao = std::move(other.m_vao);
            m_vbo = std::move(other.m_vbo);
            m_ebo = std::move(other.m_ebo);
            m_instanceVbo = std::move(other.m_instanceVbo);
            m_vertexCount = other.m_vertexCount;
            m_indexCount = other.m_indexCount;
            m_indexType = other.m_indexType;
            m_vertexAttributeCount = other.m_vertexAttributeCount;
            m_instanceLayoutConfigured = other.m_instanceLayoutConfigured;
            m_instanceFirstLocation = other.m_instanceFirstLocation;
            m_instanceDivisor = other.m_instanceDivisor;
            m_instanceAttributeCount = other.m_instanceAttributeCount;
            m_instanceStride = other.m_instanceStride;

            other.m_vao.reset();
            other.m_vbo.reset();
            other.m_ebo.reset();
            other.m_instanceVbo.reset();
            other.m_vertexCount = 0;
            other.m_indexCount = 0;
            other.m_indexType = IndexType::UInt32;
            other.m_vertexAttributeCount = 0;
            other.m_instanceLayoutConfigured = false;
            other.m_instanceFirstLocation = 0;
            other.m_instanceDivisor = 0;
            other.m_instanceAttributeCount = 0;
            other.m_instanceStride = 0;
        }
        return *this;
    }

    Mesh Mesh::create(const gfx::MeshData& data, Buffer::Usage usage)
    {
        Desc desc{};
        desc.vertices = data.vertexData.empty() ? nullptr : data.vertexData.data();
        desc.vertexDataSize = data.vertexData.size();
        desc.layout = data.layout;
        desc.indices = data.indexData.empty() ? nullptr : data.indexData.data();
        desc.indexCount = data.indexCount;
        desc.indexType = data.indexType;
        desc.usage = usage;
        return create(desc);
    }

    Mesh Mesh::create(const Desc& desc)
    {
        Mesh mesh;

        const std::size_t vertexStride = desc.layout.stride();
        if (desc.vertices == nullptr || desc.vertexDataSize == 0)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Mesh::create(): vertices are required and vertexDataSize must be > 0\n");
            return {};
        }

        if (vertexStride == 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Mesh::create(): vertex layout stride must be > 0\n");
            return {};
        }

        if ((desc.vertexDataSize % vertexStride) != 0)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Mesh::create(): vertexDataSize must be a multiple of layout stride\n");
            return {};
        }

        if (desc.indexCount > 0 && desc.indices == nullptr)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Mesh::create(): indices pointer is null but indexCount is > 0\n");
            return {};
        }

        mesh.m_vbo.emplace(Buffer::Target::VertexAttributesArray);
        mesh.m_vbo->setData(desc.vertices, desc.vertexDataSize, desc.usage);
        if (!mesh.m_vbo->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Mesh::create(): vertex buffer upload failed\n");
            return {};
        }
        mesh.m_vertexCount = desc.vertexDataSize / vertexStride;

        if (desc.indexCount > 0)
        {
            if (desc.indexType != IndexType::UInt16 && desc.indexType != IndexType::UInt32)
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: Mesh::create(): invalid indexType\n");
                return {};
            }

            const std::size_t elemSize =
                (desc.indexType == IndexType::UInt16) ? sizeof(std::uint16_t) : sizeof(std::uint32_t);
            mesh.m_ebo.emplace(Buffer::Target::VertexIndicesArray);
            mesh.m_ebo->setData(desc.indices, desc.indexCount * elemSize, desc.usage);
            if (!mesh.m_ebo->isValid())
            {
                std::fprintf(stderr, "[lumenika::gl] WARNING: Mesh::create(): index buffer upload failed\n");
                return {};
            }
            mesh.m_indexCount = desc.indexCount;
            mesh.m_indexType = desc.indexType;
        }

        mesh.m_vao.emplace();
        mesh.m_vao->bind();
        mesh.m_vbo->bind();
        if (mesh.m_ebo)
        {
            mesh.m_ebo->bind();
        }
        mesh.m_vao->setVertexLayout(desc.layout);
        mesh.m_vao->unbind();
        mesh.m_vertexAttributeCount = static_cast<GLuint>(desc.layout.attributes().size());

        return mesh;
    }

    void Mesh::setInstanceData(
        const void* data, std::size_t size, const gfx::VertexLayout& layout, GLuint firstLocation, Buffer::Usage usage)
    {
        if (!m_vao)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Mesh::setInstanceData(): mesh is invalid\n");
            return;
        }

        if (firstLocation < m_vertexAttributeCount)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Mesh::setInstanceData(): firstLocation %u overlaps this mesh's vertex "
                "layout (%u attributes); instance attributes would overwrite per-vertex attributes\n",
                firstLocation,
                m_vertexAttributeCount);
            return;
        }

        const std::size_t instanceStride = layout.stride();
        if (data == nullptr || size == 0)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Mesh::setInstanceData(): data is required and size must be > 0\n");
            return;
        }

        if (instanceStride == 0)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Mesh::setInstanceData(): instance layout stride must be > 0\n");
            return;
        }

        if ((size % instanceStride) != 0)
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: Mesh::setInstanceData(): size must be a multiple of layout stride\n");
            return;
        }

        if (!m_instanceVbo)
        {
            m_instanceVbo.emplace(Buffer::Target::VertexAttributesArray);
        }

        if (m_instanceVbo->isValid() && size <= m_instanceVbo->size())
        {
            m_instanceVbo->setSubData(data, 0, size);
        }
        else
        {
            m_instanceVbo->setData(data, size, usage);
        }
        if (!m_instanceVbo->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Mesh::setInstanceData(): instance buffer upload failed\n");
            return;
        }

        const bool sameLayout = m_instanceLayoutConfigured && m_instanceFirstLocation == firstLocation &&
                                m_instanceDivisor == 1 && m_instanceAttributeCount == layout.attributes().size() &&
                                m_instanceStride == layout.stride();

        if (!sameLayout)
        {
            m_vao->bind();
            m_instanceVbo->bind();
            m_vao->setVertexLayout(layout, firstLocation, 1);
            m_vao->unbind();

            m_instanceLayoutConfigured = true;
            m_instanceFirstLocation = firstLocation;
            m_instanceDivisor = 1;
            m_instanceAttributeCount = layout.attributes().size();
            m_instanceStride = layout.stride();
        }
    }

    void Mesh::bind() const
    {
        if (m_vao)
        {
            m_vao->bind();
        }
    }

    void Mesh::unbind() const
    {
        if (m_vao)
        {
            m_vao->unbind();
        }
    }
} // namespace lmnk::gl
