#pragma once

/**
 * \file Framebuffer.h
 * \brief Declares a RAII wrapper for OpenGL framebuffer objects and their attachments.
 */

#include "lumenika/gl/core/textures/Texture2D.h"
#include "lumenika/gl/core/textures/TextureCube.h"
#include "Renderbuffer.h"

#include <GlExport.h>

namespace lmnk::gl
{
    /**
     * \class Framebuffer
     * \brief Owns an OpenGL framebuffer object and manages its texture and renderbuffer attachments.
     *
     * This wrapper intentionally exposes low-level OpenGL behavior:
     * attachment and status methods operate on the framebuffer currently bound to GL_FRAMEBUFFER.
     * Call bind() on this object before using them.
     */
    class Framebuffer final
    {
    public:
        /**
         * \brief Creates a new OpenGL framebuffer object.
         */
        LUMENIKA_GL_API Framebuffer();

        /**
         * \brief Releases the underlying OpenGL framebuffer object.
         */
        LUMENIKA_GL_API ~Framebuffer();

        Framebuffer(const Framebuffer&) = delete;
        Framebuffer& operator=(const Framebuffer&) = delete;

        LUMENIKA_GL_API Framebuffer(Framebuffer&& other) noexcept;
        LUMENIKA_GL_API Framebuffer& operator=(Framebuffer&& other) noexcept;

        /**
         * \brief Binds the framebuffer object.
         */
        LUMENIKA_GL_API void bind() const;

        /**
         * \brief Unbinds the current framebuffer and restores the default framebuffer.
         */
        LUMENIKA_GL_API void unbind() const;

        /**
         * \brief Attaches a 2D texture object to a color attachment slot.
         * \param textureId OpenGL texture object id.
         * \param attachmentIndex Zero-based color attachment index.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachColorTexture(GLuint textureId, int attachmentIndex = 0);

        /**
         * \brief Attaches a 2D texture object to the depth attachment.
         * \param textureId OpenGL texture object id.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthTexture(GLuint textureId);

        /**
         * \brief Attaches a 2D texture object to the stencil attachment.
         * \param textureId OpenGL texture object id.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachStencilTexture(GLuint textureId);

        /**
         * \brief Attaches a 2D texture object to the combined depth-stencil attachment.
         * \param textureId OpenGL texture object id.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthStencilTexture(GLuint textureId);

        /**
         * \brief Attaches a renderbuffer object to a color attachment slot.
         * \param renderbufferId OpenGL renderbuffer object id.
         * \param attachmentIndex Zero-based color attachment index.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachColorRenderbuffer(GLuint renderbufferId, int attachmentIndex = 0);

        /**
         * \brief Attaches a renderbuffer object to the depth attachment.
         * \param renderbufferId OpenGL renderbuffer object id.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthRenderbuffer(GLuint renderbufferId);

        /**
         * \brief Attaches a renderbuffer object to the combined depth-stencil attachment.
         * \param renderbufferId OpenGL renderbuffer object id.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthStencilRenderbuffer(GLuint renderbufferId);

        /**
         * \brief Attaches one face of a cube map texture to the depth attachment.
         * \param cubeTexId OpenGL cube map texture object id.
         * \param face Face index in [0,5] mapped to +X, -X, +Y, -Y, +Z, -Z.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthCubeFace(GLuint cubeTexId, int face);

        /**
         * \brief Attaches all faces of a cube map texture to the depth attachment for layered rendering.
         *
         * Required for geometry-shader-based cube map rendering where gl_Layer selects the face.
         * \param cubeTexId OpenGL cube map texture object id.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthCubemap(GLuint cubeTexId);

        /**
         * \brief Attaches a Texture2D wrapper to a color attachment slot.
         * \param texture Texture wrapper owning the OpenGL texture object.
         * \param attachmentIndex Zero-based color attachment index.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachColorTexture(const Texture2D& texture, int attachmentIndex = 0);

        /**
         * \brief Attaches a Texture2D wrapper to the depth attachment.
         * \param texture Texture wrapper owning the OpenGL texture object.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthTexture(const Texture2D& texture);

        /**
         * \brief Attaches a Texture2D wrapper to the stencil attachment.
         * \param texture Texture wrapper owning the OpenGL texture object.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachStencilTexture(const Texture2D& texture);

        /**
         * \brief Attaches a Texture2D wrapper to the combined depth-stencil attachment.
         * \param texture Texture wrapper owning the OpenGL texture object.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthStencilTexture(const Texture2D& texture);

        /**
         * \brief Attaches a Renderbuffer wrapper to a color attachment slot.
         * \param renderbuffer Renderbuffer wrapper owning the OpenGL renderbuffer object.
         * \param attachmentIndex Zero-based color attachment index.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachColorRenderbuffer(const Renderbuffer& renderbuffer, int attachmentIndex = 0);

        /**
         * \brief Attaches a Renderbuffer wrapper to the depth attachment.
         * \param renderbuffer Renderbuffer wrapper owning the OpenGL renderbuffer object.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthRenderbuffer(const Renderbuffer& renderbuffer);

        /**
         * \brief Attaches a Renderbuffer wrapper to the combined depth-stencil attachment.
         * \param renderbuffer Renderbuffer wrapper owning the OpenGL renderbuffer object.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthStencilRenderbuffer(const Renderbuffer& renderbuffer);

        /**
         * \brief Attaches one face of a TextureCube wrapper to the depth attachment.
         * \param texture Cube map texture wrapper owning the OpenGL texture object.
         * \param face Face to attach.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthCubeFace(const TextureCube& texture, TextureCube::Face face);

        /**
         * \brief Attaches all faces of a TextureCube wrapper to the depth attachment for layered rendering.
         *
         * Required for geometry-shader-based cube map rendering where gl_Layer selects the face.
         * \param texture Cube map texture wrapper owning the OpenGL texture object.
         * \pre This framebuffer must be currently bound with bind().
         */
        LUMENIKA_GL_API void attachDepthCubemap(const TextureCube& texture);

        /**
         * \brief Returns whether the framebuffer is complete for rendering.
         * \pre This framebuffer must be currently bound with bind().
         * \note Calls glCheckFramebufferStatus(). Prefer statusString(bool&) to query completeness
         *       and a diagnostic string without issuing the GL call twice.
         */
        [[nodiscard]] LUMENIKA_GL_API bool isComplete() const;

        /**
         * \brief Returns a human-readable string for the current framebuffer status.
         * \pre This framebuffer must be currently bound with bind().
         * \note Calls glCheckFramebufferStatus(). Prefer statusString(bool&) to query completeness
         *       and a diagnostic string without issuing the GL call twice.
         */
        [[nodiscard]] LUMENIKA_GL_API const char* statusString() const;

        /**
         * \brief Returns a human-readable string for the current framebuffer status and reports completeness.
         * \param outIsComplete Set to true when the framebuffer is complete, false otherwise.
         * \pre This framebuffer must be currently bound with bind().
         */
        [[nodiscard]] LUMENIKA_GL_API const char* statusString(bool& outIsComplete) const;

        /**
         * \brief Returns the OpenGL framebuffer object id owned by this wrapper.
         * \return Non-zero id when valid, 0 otherwise.
         */
        [[nodiscard]] GLuint id() const noexcept { return m_id; }

        /**
         * \brief Indicates whether the wrapper owns a valid OpenGL framebuffer object.
         * \return True when id() is non-zero, false otherwise.
         */
        [[nodiscard]] bool isValid() const noexcept { return m_id != 0; }

    private:
        [[nodiscard]] GLenum checkStatus() const;
        [[nodiscard]] static const char* statusToString(GLenum status);

        void release();

        GLuint m_id = 0;
    };
} // namespace lmnk::gl
