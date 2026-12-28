#include "lumenika/gl/pipeline/passes/GeometryPass.h"

#include "lumenika/gfx/pipeline/Bindings.h"
#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/material/Material.h"
#include "lumenika/gl/mesh/Mesh.h"
#include "lumenika/math/Mat3.h"
#include "lumenika/math/Mat4.h"

#include <cstdio>
#include <cstring>

namespace lmnk::gl
{
    namespace
    {
        GLenum toGl(gfx::RenderMode mode) noexcept
        {
            switch (mode)
            {
                    // clang-format off
                    case gfx::RenderMode::Points:                 return POINTS;
                    case gfx::RenderMode::Lines:                  return LINES;
                    case gfx::RenderMode::LineLoop:               return LINE_LOOP;
                    case gfx::RenderMode::LineStrip:              return LINE_STRIP;
                    case gfx::RenderMode::Triangles:              return TRIANGLES;
                    case gfx::RenderMode::TriangleStrip:          return TRIANGLE_STRIP;
                    case gfx::RenderMode::TriangleFan:            return TRIANGLE_FAN;
                    case gfx::RenderMode::LinesAdjacency:         return LINES_ADJACENCY;
                    case gfx::RenderMode::LineStripAdjacency:     return LINE_STRIP_ADJACENCY;
                    case gfx::RenderMode::TrianglesAdjacency:     return TRIANGLES_ADJACENCY;
                    case gfx::RenderMode::TriangleStripAdjacency: return TRIANGLE_STRIP_ADJACENCY;
                    case gfx::RenderMode::Patches:                return PATCHES;
                    // clang-format on
            }

            std::fprintf(stderr, "[lumenika::gl] WARNING: GeometryPass: invalid RenderMode value\n");
            return TRIANGLES;
        }

        void writeMat4(float (&dst)[16], const math::Mat4& m) noexcept
        {
            std::memcpy(dst, m.data(), sizeof(dst));
        }

        void writeNormalMatrix(ObjectBlock& block, const math::Mat4& model) noexcept
        {
            math::Mat3 normalMatrix;
            math::mat3InverseTranspose(normalMatrix, model);

            const float* n = normalMatrix.data();
            for (int col = 0; col < 3; ++col)
            {
                block.normalMatrix[col * 4 + 0] = n[col * 3 + 0];
                block.normalMatrix[col * 4 + 1] = n[col * 3 + 1];
                block.normalMatrix[col * 4 + 2] = n[col * 3 + 2];
            }
        }
    } // namespace

    GeometryPass::GeometryPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    bool GeometryPass::initialize(RenderResources&)
    {
        m_objectUbo.emplace();
        return m_objectUbo->isValid();
    }

    void GeometryPass::setOutputSize(Texture2DCache& textures, int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: GeometryPass::setOutputSize(): invalid dimensions\n");
            return;
        }

        if (!m_framebuffer.has_value())
        {
            m_framebuffer.emplace();
        }
        if (!m_framebuffer->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: GeometryPass::setOutputSize(): framebuffer is invalid\n");
            return;
        }

        Texture2D colorTex = Texture2D::allocate(
            width,
            height,
            { .generateMipmaps = false,
              .minFilter = Texture2D::Filter::Linear,
              .magFilter = Texture2D::Filter::Linear,
              .wrapS = Texture2D::Wrap::ClampToEdge,
              .wrapT = Texture2D::Wrap::ClampToEdge,
              .internalFormat = Texture2D::InternalFormat::RGBA8 });
        if (!colorTex.isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: GeometryPass::setOutputSize(): color texture allocation failed\n");
            return;
        }

        Texture2D depthTex = Texture2D::allocate(
            width,
            height,
            { .generateMipmaps = false,
              .minFilter = Texture2D::Filter::Nearest,
              .magFilter = Texture2D::Filter::Nearest,
              .wrapS = Texture2D::Wrap::ClampToEdge,
              .wrapT = Texture2D::Wrap::ClampToEdge,
              .internalFormat = Texture2D::InternalFormat::Depth24 });
        if (!depthTex.isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: GeometryPass::setOutputSize(): depth texture allocation failed\n");
            return;
        }

        const auto& gl = Context::current().functions();
        GLint previousFramebuffer = 0;
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &previousFramebuffer);

        m_framebuffer->bind();
        m_framebuffer->attachColorTexture(colorTex);
        m_framebuffer->attachDepthTexture(depthTex);
        const bool complete = m_framebuffer->isComplete();
        const char* status = complete ? nullptr : m_framebuffer->statusString();

        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

        if (!complete)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: GeometryPass::setOutputSize(): framebuffer incomplete: %s, pass left "
                "unconfigured, call setOutputSize() again\n",
                status);
            if (m_colorOutput.isValid())
            {
                textures.remove(m_colorOutput);
            }
            if (m_depthOutput.isValid())
            {
                textures.remove(m_depthOutput);
            }
            m_colorOutput = {};
            m_depthOutput = {};
            m_width = 0;
            m_height = 0;
            return;
        }

        if (m_colorOutput.isValid())
        {
            textures.remove(m_colorOutput);
        }
        if (m_depthOutput.isValid())
        {
            textures.remove(m_depthOutput);
        }
        m_colorOutput = textures.add(std::move(colorTex));
        m_depthOutput = textures.add(std::move(depthTex));
        m_width = width;
        m_height = height;
    }

    void GeometryPass::begin(RenderResources&)
    {
        if (m_width <= 0 || m_height <= 0 || !m_framebuffer.has_value())
        {
            m_bound = false;
            return;
        }

        const auto& f = Context::current().functions();
        f.glGetIntegerv(VIEWPORT, m_savedViewport);
        f.glGetIntegerv(FRAMEBUFFER_BINDING, &m_savedFramebuffer);

        m_framebuffer->bind();
        m_bound = true;

        f.glViewport(0, 0, m_width, m_height);
        f.glDepthMask(true);

        GLbitfield clearMask = 0;
        if (m_clearColor.clear)
        {
            f.glClearColor(m_clearColor.value[0], m_clearColor.value[1], m_clearColor.value[2], m_clearColor.value[3]);
            clearMask |= COLOR_BUFFER_BIT;
        }
        if (m_clearDepth.clear)
        {
            f.glClearDepth(static_cast<GLdouble>(m_clearDepth.value));
            clearMask |= DEPTH_BUFFER_BIT;
        }
        if (clearMask != 0)
        {
            f.glClear(clearMask);
        }
    }

    void GeometryPass::execute(RenderResources& resources)
    {
        if (!m_objectUbo.has_value())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: GeometryPass::execute(): pass was not initialized\n");
            return;
        }
        if (m_width <= 0 || m_height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: GeometryPass::execute(): output size was not set\n");
            return;
        }

        m_objectUbo->bind(gfx::UboBindings::OBJECT_BLOCK);

        for (const auto& command : m_queue.commands())
        {
            Mesh* mesh = resources.meshes.get(command.mesh);
            Material* material = resources.materials.get(command.material);
            if (!mesh || !material)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: GeometryPass::execute(): unresolved mesh (%llu) or material (%llu), "
                    "skipping command\n",
                    static_cast<unsigned long long>(command.mesh.id),
                    static_cast<unsigned long long>(command.material.id));
                continue;
            }

            ObjectBlock block;
            writeMat4(block.model, command.transform);
            writeNormalMatrix(block, command.transform);
            m_objectUbo->upload(block);

            material->bind(resources.shaders, resources.textures2D);

            mesh->bind();
            const auto idxType = mesh->indexType() == gfx::MeshIndexType::UInt16 ? UNSIGNED_SHORT : UNSIGNED_INT;
            Context::current().functions().glDrawElements(
                toGl(command.mode), static_cast<GLsizei>(mesh->indexCount()), idxType, nullptr);
            mesh->unbind();
        }
    }

    void GeometryPass::end(RenderResources&)
    {
        if (!m_bound)
        {
            return;
        }

        const auto& f = Context::current().functions();
        f.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
        f.glViewport(m_savedViewport[0], m_savedViewport[1], m_savedViewport[2], m_savedViewport[3]);
        m_bound = false;
    }
} // namespace lmnk::gl
