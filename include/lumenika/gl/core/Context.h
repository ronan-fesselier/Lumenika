#pragma once

/**
 * \file Context.h
 * \brief Declares the thread-local OpenGL context wrapper used to access the loaded Functions table.
 */

#include "Functions.h"

#include <string>

namespace lmnk::gl
{
    /**
     * \class Context
     * \brief Represents the OpenGL function table for the context current on the calling thread.
     */
    class Context final
    {
    private:
        Context() = default;
        ~Context() = default;

    public:
        Context(const Context&) = delete;
        Context& operator=(const Context&) = delete;
        Context(Context&&) = delete;
        Context& operator=(Context&&) = delete;

        /**
         * \brief Initializes the OpenGL function pointers for the calling thread's current context.
         *
         * Must be called once per thread after a GL context has been made current on that thread.
         * Subsequent calls on the same thread are no-ops.
         *
         * \return True if initialization succeeded, false otherwise.
         */
        static LUMENIKA_GL_API bool initialize();

        /**
         * \brief Returns true if the OpenGL function table has been initialized on the calling thread.
         */
        [[nodiscard]] static LUMENIKA_GL_API bool isInitialized() noexcept;

        /**
         * \brief Returns the Context for the calling thread.
         *
         * \pre initialize() must have been called on this thread.
         */
        static LUMENIKA_GL_API Context& current();

        /**
         * \brief Returns the OpenGL function table.
         */
        [[nodiscard]] const Functions& functions() const noexcept { return m_functions; }

        /**
         * \brief Returns the major version of the current OpenGL context.
         */
        [[nodiscard]] int majorVersion() const noexcept { return m_major; }

        /**
         * \brief Returns the minor version of the current OpenGL context.
         */
        [[nodiscard]] int minorVersion() const noexcept { return m_minor; }

        /**
         * \brief Returns true if the context supports at least the given OpenGL version.
         * \param major Required major OpenGL version.
         * \param minor Required minor OpenGL version.
         */
        [[nodiscard]] bool isVersionSupported(int major, int minor) const noexcept
        {
            return m_major > major || (m_major == major && m_minor >= minor);
        }

        /**
         * \brief Returns the GL_VENDOR string reported by the driver.
         */
        [[nodiscard]] const std::string& vendor() const noexcept { return m_vendor; }

        /**
         * \brief Returns the GL_RENDERER string reported by the driver.
         */
        [[nodiscard]] const std::string& renderer() const noexcept { return m_renderer; }

        /**
         * \brief Returns the raw GL_VERSION string reported by the driver.
         */
        [[nodiscard]] const std::string& versionString() const noexcept { return m_versionString; }

        /**
         * \brief Returns the maximum number of color attachments supported by a framebuffer.
         */
        [[nodiscard]] int maxColorAttachments() const noexcept { return m_maxColorAttachments; }

        /**
         * \brief Returns the maximum number of vertices per tessellation patch.
         */
        [[nodiscard]] int maxPatchVertices() const noexcept { return m_maxPatchVertices; }

        /**
         * \brief Returns the maximum number of texture image units available to fragment shaders.
         */
        [[nodiscard]] int maxTextureImageUnits() const noexcept { return m_maxTextureImageUnits; }

        /**
         * \brief Returns the maximum number of texture image units available across all shader stages combined.
         */
        [[nodiscard]] int maxCombinedTextureImageUnits() const noexcept { return m_maxCombinedTextureImageUnits; }

        /**
         * \brief Returns the maximum number of vertex attribute locations.
         */
        [[nodiscard]] int maxVertexAttribs() const noexcept { return m_maxVertexAttribs; }

        /**
         * \brief Returns the maximum number of indexed uniform buffer binding points.
         */
        [[nodiscard]] int maxUniformBufferBindings() const noexcept { return m_maxUniformBufferBindings; }

        /**
         * \brief Returns the maximum size in bytes of a single uniform block.
         */
        [[nodiscard]] int maxUniformBlockSize() const noexcept { return m_maxUniformBlockSize; }

        /**
         * \brief Returns the maximum number of indexed shader storage buffer binding points.
         */
        [[nodiscard]] int maxShaderStorageBufferBindings() const noexcept { return m_maxShaderStorageBufferBindings; }

        /**
         * \brief Returns the required byte alignment for offsets passed to indexed shader storage buffer
         *        range bindings.
         */
        [[nodiscard]] int shaderStorageBufferOffsetAlignment() const noexcept
        {
            return m_shaderStorageBufferOffsetAlignment;
        }

    private:
        static thread_local Context s_instance;

        Functions m_functions;

        bool m_initialized = false;

        int m_major = 0;
        int m_minor = 0;

        std::string m_vendor;
        std::string m_renderer;
        std::string m_versionString;

        int m_maxColorAttachments = 8;
        int m_maxPatchVertices = 1;
        int m_maxTextureImageUnits = 16;
        int m_maxCombinedTextureImageUnits = 48;
        int m_maxVertexAttribs = 16;
        int m_maxUniformBufferBindings = 36;
        int m_maxUniformBlockSize = 16384;
        int m_maxShaderStorageBufferBindings = 8;
        int m_shaderStorageBufferOffsetAlignment = 256;
    };
} // namespace lmnk::gl
