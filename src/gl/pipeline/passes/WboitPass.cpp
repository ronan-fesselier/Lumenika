#include "lumenika/gl/pipeline/passes/WboitPass.h"

#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/GlDefinitions.h"
#include "lumenika/gl/mesh/Mesh.h"
#include "lumenika/gl/pipeline/RenderResources.h"
#include "lumenika/math/Mat3.h"

#include <embedded_shaders.h>

#include <cstdio>
#include <cstring>

namespace lmnk::gl
{
    namespace
    {
        void writeMat3(float (&dst)[9], const math::Mat4& model) noexcept
        {
            math::Mat3 normalMatrix;
            math::mat3InverseTranspose(normalMatrix, model);
            std::memcpy(dst, normalMatrix.data(), sizeof(dst));
        }
    } // namespace

    WboitPass::WboitPass(std::string name)
        : RenderPass{ std::move(name) }
    {}

    bool WboitPass::initialize(RenderResources&)
    {
        const auto* accumVert = shaders::find("passes/wboit_accum.vert");
        const auto* accumFrag = shaders::find("passes/wboit_accum.frag");
        const auto* fullscreenVert = shaders::find("fullscreen.vert");
        const auto* compositeFrag = shaders::find("passes/wboit_composite.frag");
        if (!accumVert || !accumFrag || !fullscreenVert || !compositeFrag)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::initialize(): missing embedded shaders\n");
            return false;
        }

        m_accumShader.emplace(ShaderProgram::fromSources({ { ShaderProgram::Stage::Vertex, accumVert->str() },
                                                           { ShaderProgram::Stage::Fragment, accumFrag->str() } }));
        if (!m_accumShader->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::initialize(): failed to compile accum shader\n");
            m_accumShader.reset();
            return false;
        }

        m_compositeShader.emplace(
            ShaderProgram::fromSources({ { ShaderProgram::Stage::Vertex, fullscreenVert->str() },
                                         { ShaderProgram::Stage::Fragment, compositeFrag->str() } }));
        if (!m_compositeShader->isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: WboitPass::initialize(): failed to compile composite shader\n");
            m_compositeShader.reset();
            return false;
        }

        m_vao.emplace();
        if (!m_vao->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::initialize(): VAO allocation failed\n");
            return false;
        }

        return true;
    }

    void WboitPass::setOutputSize(Texture2DCache& textures, int width, int height)
    {
        if (width <= 0 || height <= 0)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::setOutputSize(): invalid dimensions\n");
            return;
        }
        if (width == m_width && height == m_height)
        {
            return;
        }

        if (!m_accumFbo.has_value())
        {
            m_accumFbo.emplace();
        }
        if (!m_accumFbo->isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::setOutputSize(): accum framebuffer invalid\n");
            return;
        }

        Texture2D accumTex = Texture2D::allocate(
            width,
            height,
            { .generateMipmaps = false,
              .minFilter = Texture2D::Filter::Nearest,
              .magFilter = Texture2D::Filter::Nearest,
              .wrapS = Texture2D::Wrap::ClampToEdge,
              .wrapT = Texture2D::Wrap::ClampToEdge,
              .internalFormat = Texture2D::InternalFormat::RGBA16F });
        if (!accumTex.isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: WboitPass::setOutputSize(): accum texture allocation failed\n");
            return;
        }

        Texture2D revealTex = Texture2D::allocate(
            width,
            height,
            { .generateMipmaps = false,
              .minFilter = Texture2D::Filter::Nearest,
              .magFilter = Texture2D::Filter::Nearest,
              .wrapS = Texture2D::Wrap::ClampToEdge,
              .wrapT = Texture2D::Wrap::ClampToEdge,
              .internalFormat = Texture2D::InternalFormat::RGBA8 });
        if (!revealTex.isValid())
        {
            std::fprintf(
                stderr, "[lumenika::gl] WARNING: WboitPass::setOutputSize(): reveal texture allocation failed\n");
            return;
        }

        const auto& gl = Context::current().functions();
        GLint previousFramebuffer = 0;
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &previousFramebuffer);

        m_accumFbo->bind();
        m_accumFbo->attachColorTexture(accumTex, 0);
        m_accumFbo->attachColorTexture(revealTex, 1);
        const bool complete = m_accumFbo->isComplete();
        const char* status = complete ? nullptr : m_accumFbo->statusString();

        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));

        if (!complete)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: WboitPass::setOutputSize(): accum framebuffer incomplete: %s, pass left "
                "unconfigured, call setOutputSize() again\n",
                status);
            if (m_accumHandle.isValid())
            {
                textures.remove(m_accumHandle);
            }
            if (m_revealHandle.isValid())
            {
                textures.remove(m_revealHandle);
            }
            m_accumHandle = {};
            m_revealHandle = {};
            m_width = 0;
            m_height = 0;
            return;
        }

        if (m_accumHandle.isValid())
        {
            textures.remove(m_accumHandle);
        }
        if (m_revealHandle.isValid())
        {
            textures.remove(m_revealHandle);
        }
        m_accumHandle = textures.add(std::move(accumTex));
        m_revealHandle = textures.add(std::move(revealTex));
        m_textures = &textures;
        m_width = width;
        m_height = height;
    }

    void WboitPass::begin(RenderResources&)
    {
        m_targetBound = false;
    }

    void WboitPass::execute(RenderResources& resources)
    {
        if (m_commands.empty())
        {
            return;
        }

        if (!m_accumShader.has_value() || !m_compositeShader.has_value() || !m_vao.has_value())
        {
            return;
        }

        if (m_width <= 0 || m_height <= 0 || !m_accumFbo.has_value())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::execute(): output size was not set\n");
            return;
        }

        if (!m_targetColor.isValid())
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::execute(): no target color set\n");
            return;
        }

        const Texture2D* targetColorTex = resources.textures2D.get(m_targetColor);
        if (!targetColorTex)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::execute(): target color handle not found\n");
            return;
        }

        const Texture2D* accumTex = resources.textures2D.get(m_accumHandle);
        const Texture2D* revealTex = resources.textures2D.get(m_revealHandle);
        if (!accumTex || !revealTex)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: WboitPass::execute(): accum/reveal textures not found\n");
            return;
        }

        const auto& gl = Context::current().functions();
        gl.glGetIntegerv(VIEWPORT, m_savedViewport);
        gl.glGetIntegerv(FRAMEBUFFER_BINDING, &m_savedFramebuffer);

        m_accumFbo->bind();
        m_accumFbo->attachColorTexture(*accumTex, 0);
        m_accumFbo->attachColorTexture(*revealTex, 1);
        if (m_geometryDepth.isValid())
        {
            if (const Texture2D* depth = resources.textures2D.get(m_geometryDepth))
            {
                m_accumFbo->attachDepthTexture(*depth);
            }
        }

        if (!m_accumFbo->isComplete())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: WboitPass::execute(): accum framebuffer incomplete: %s\n",
                m_accumFbo->statusString());
            gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
            return;
        }

        gl.glViewport(0, 0, m_width, m_height);
        m_targetBound = true;

        const GLenum drawBuffers[2] = { COLOR_ATTACHMENT0, COLOR_ATTACHMENT0 + 1 };
        gl.glDrawBuffers(2, drawBuffers);

        const float clearAccum[4] = { 0.f, 0.f, 0.f, 0.f };
        const float clearReveal[4] = { 1.f, 1.f, 1.f, 1.f };
        gl.glClearBufferfv(COLOR, 0, clearAccum);
        gl.glClearBufferfv(COLOR, 1, clearReveal);

        gl.glEnable(DEPTH_TEST);
        gl.glDepthFunc(LESS);
        gl.glDepthMask(false);
        gl.glEnable(BLEND);
        gl.glBlendFunci(0, ONE, ONE);
        gl.glBlendFunci(1, ZERO, ONE_MINUS_SRC_COLOR);

        m_accumShader->bind();

        for (const Command& command : m_commands)
        {
            Mesh* mesh = resources.meshes.get(command.mesh);
            if (!mesh)
            {
                continue;
            }

            float normalMatrix[9];
            writeMat3(normalMatrix, command.transform);

            m_accumShader->setUniformMat4("uModel", command.transform.data());
            m_accumShader->setUniformMat3("uNormalMatrix", normalMatrix);
            m_accumShader->setUniform("uColor", command.color);
            m_accumShader->setUniform("uOpacity", command.opacity);

            mesh->bind();
            const auto idxType = mesh->indexType() == gfx::MeshIndexType::UInt16 ? UNSIGNED_SHORT : UNSIGNED_INT;
            gl.glDrawElements(TRIANGLES, static_cast<GLsizei>(mesh->indexCount()), idxType, nullptr);
            mesh->unbind();
        }

        ShaderProgram::unbind();

        if (!m_targetFbo.has_value())
        {
            m_targetFbo.emplace();
        }

        m_targetFbo->bind();
        m_targetFbo->attachColorTexture(*targetColorTex, 0);
        if (!m_targetFbo->isComplete())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: WboitPass::execute(): target framebuffer incomplete: %s\n",
                m_targetFbo->statusString());
            gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
            return;
        }

        const GLenum compositeDrawBuffers[1] = { COLOR_ATTACHMENT0 };
        gl.glDrawBuffers(1, compositeDrawBuffers);

        gl.glDisable(DEPTH_TEST);
        gl.glDepthMask(false);
        gl.glEnable(BLEND);
        gl.glBlendFunc(SRC_ALPHA, ONE_MINUS_SRC_ALPHA);

        m_compositeShader->bind();
        accumTex->bind(0);
        m_compositeShader->setUniform("uAccum", 0);
        revealTex->bind(1);
        m_compositeShader->setUniform("uReveal", 1);

        m_vao->bind();
        gl.glDrawArrays(TRIANGLES, 0, 3);
        m_vao->unbind();

        Texture2D::unbind(0);
        Texture2D::unbind(1);
        ShaderProgram::unbind();

        gl.glDepthMask(true);
        gl.glDisable(BLEND);
        gl.glEnable(DEPTH_TEST);
    }

    void WboitPass::end(RenderResources&)
    {
        m_commands.clear();

        if (!m_targetBound)
        {
            return;
        }

        const auto& gl = Context::current().functions();
        gl.glBindFramebuffer(FRAMEBUFFER, static_cast<GLuint>(m_savedFramebuffer));
        gl.glViewport(m_savedViewport[0], m_savedViewport[1], m_savedViewport[2], m_savedViewport[3]);
        m_targetBound = false;
    }
} // namespace lmnk::gl
