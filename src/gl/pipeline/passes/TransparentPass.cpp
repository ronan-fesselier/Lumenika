#include "lumenika/gl/pipeline/passes/TransparentPass.h"

#include "lumenika/gfx/pipeline/Bindings.h"
#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/material/Material.h"
#include "lumenika/gl/mesh/Mesh.h"
#include "lumenika/gl/pipeline/RenderState.h"
#include "lumenika/math/Mat3.h"
#include "lumenika/math/Mat4.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace lmnk::gl
{
    namespace
    {
        GLenum toGl(gfx::RenderMode mode) noexcept
        {
            switch (mode)
            {
                case gfx::RenderMode::Points:
                    return POINTS;
                case gfx::RenderMode::Lines:
                    return LINES;
                case gfx::RenderMode::LineLoop:
                    return LINE_LOOP;
                case gfx::RenderMode::LineStrip:
                    return LINE_STRIP;
                case gfx::RenderMode::Triangles:
                    return TRIANGLES;
                case gfx::RenderMode::TriangleStrip:
                    return TRIANGLE_STRIP;
                case gfx::RenderMode::TriangleFan:
                    return TRIANGLE_FAN;
                case gfx::RenderMode::LinesAdjacency:
                    return LINES_ADJACENCY;
                case gfx::RenderMode::LineStripAdjacency:
                    return LINE_STRIP_ADJACENCY;
                case gfx::RenderMode::TrianglesAdjacency:
                    return TRIANGLES_ADJACENCY;
                case gfx::RenderMode::TriangleStripAdjacency:
                    return TRIANGLE_STRIP_ADJACENCY;
                case gfx::RenderMode::Patches:
                    return PATCHES;
            }

            std::fprintf(stderr, "[lumenika::gl] WARNING: TransparentPass: invalid RenderMode value\n");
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

        float squaredDistanceToCamera(const gfx::RenderCommand& cmd, const float cam[3]) noexcept
        {
            const float dx = cmd.transform.data()[12] - cam[0];
            const float dy = cmd.transform.data()[13] - cam[1];
            const float dz = cmd.transform.data()[14] - cam[2];
            return dx * dx + dy * dy + dz * dz;
        }
    } // namespace

    TransparentPass::TransparentPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    bool TransparentPass::initialize(RenderResources&)
    {
        m_objectUbo.emplace();
        return m_objectUbo->isValid();
    }

    void TransparentPass::begin(RenderResources&)
    {
        m_targetBound = false;
    }

    void TransparentPass::execute(RenderResources& resources)
    {
        if (!m_objectUbo.has_value())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TransparentPass::execute(): pass was not initialized\n");
            return;
        }
        if (m_queue.empty())
        {
            return;
        }

        if (!m_targetColor.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: TransparentPass::execute(): no target texture set\n");
            return;
        }

        const Texture2D* color = resources.textures2D.get(m_targetColor);
        if (!color)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: TransparentPass::execute(): target color handle (%llu) not found\n",
                static_cast<unsigned long long>(m_targetColor.id));
            return;
        }

        if (!m_targetFbo.has_value())
        {
            m_targetFbo.emplace();
        }

        const auto& gl = Context::current().functions();
        gl.glGetIntegerv(VIEWPORT, m_savedViewport);
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &m_savedFramebuffer);

        m_targetFbo->bind();
        m_targetFbo->attachColorTexture(*color);
        if (m_targetDepth.isValid())
        {
            if (const Texture2D* depth = resources.textures2D.get(m_targetDepth))
            {
                m_targetFbo->attachDepthTexture(*depth);
            }
        }

        if (!m_targetFbo->isComplete())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: TransparentPass::execute(): target framebuffer incomplete: %s\n",
                m_targetFbo->statusString());
            gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
            return;
        }

        gl.glViewport(0, 0, color->width(), color->height());
        m_targetBound = true;

        std::vector<const gfx::RenderCommand*> sorted;
        sorted.reserve(m_queue.commands().size());
        for (const auto& command : m_queue.commands())
        {
            sorted.push_back(&command);
        }

        std::stable_sort(
            sorted.begin(), sorted.end(), [this](const gfx::RenderCommand* a, const gfx::RenderCommand* b) {
                return squaredDistanceToCamera(*a, m_cameraPos) > squaredDistanceToCamera(*b, m_cameraPos);
            });

        struct ValidCommand
        {
            const gfx::RenderCommand* cmd = nullptr;
            Mesh* mesh = nullptr;
            Material* material = nullptr;
        };

        std::vector<ValidCommand> valid;
        valid.reserve(sorted.size());
        for (const gfx::RenderCommand* cmdPtr : sorted)
        {
            Mesh* mesh = resources.meshes.get(cmdPtr->mesh);
            Material* material = resources.materials.get(cmdPtr->material);
            if (!mesh || !material)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: TransparentPass::execute(): unresolved mesh (%llu) or material (%llu), "
                    "skipping command\n",
                    static_cast<unsigned long long>(cmdPtr->mesh.id),
                    static_cast<unsigned long long>(cmdPtr->material.id));
                continue;
            }
            valid.push_back({ cmdPtr, mesh, material });
        }

        gfx::RenderState state = gfx::RenderState::transparent();
        applyRenderState(state);

        m_objectUbo->bind(gfx::UboBindings::OBJECT_BLOCK);

        for (const ValidCommand& entry : valid)
        {
            const gfx::RenderCommand& cmd = *entry.cmd;

            ObjectBlock block;
            writeMat4(block.model, cmd.transform);
            writeNormalMatrix(block, cmd.transform);

            entry.material->bind(resources.shaders, resources.textures2D);
            gl.glDepthMask(false);
            gl.glEnable(BLEND);
            gl.glBlendFunc(SRC_ALPHA, ONE_MINUS_SRC_ALPHA);

            m_objectUbo->upload(block);

            entry.mesh->bind();
            const auto idxType = entry.mesh->indexType() == gfx::MeshIndexType::UInt16 ? UNSIGNED_SHORT : UNSIGNED_INT;

            for (int pass = 0; pass < 2; ++pass)
            {
                gl.glEnable(CULL_FACE);
                gl.glCullFace(pass == 0 ? FRONT : BACK);
                gl.glDrawElements(toGl(cmd.mode), static_cast<GLsizei>(entry.mesh->indexCount()), idxType, nullptr);
            }

            entry.mesh->unbind();
        }

        gl.glDepthMask(true);
        gl.glDisable(BLEND);
        gl.glDisable(CULL_FACE);
    }

    void TransparentPass::end(RenderResources&)
    {
        if (!m_targetBound)
        {
            return;
        }

        const auto& gl = Context::current().functions();
        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
        gl.glViewport(m_savedViewport[0], m_savedViewport[1], m_savedViewport[2], m_savedViewport[3]);
        applyRenderState(gfx::RenderState::opaque());
        m_targetBound = false;
    }
} // namespace lmnk::gl
