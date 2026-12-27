#pragma once

/**
 * \file UniformBuffer.h
 * \brief Declares a typed uniform buffer wrapper built on top of Buffer.
 */

#include "Buffer.h"

#include "lumenika/gl/core/Context.h"

#include <cstdio>
#include <type_traits>

namespace lmnk::gl
{
    /**
     * \class UniformBuffer
     * \brief Typed UBO wrapper around Buffer.
     *
     * T must match the std140 layout of the corresponding GLSL uniform block.
     *
     * Example:
     *   struct CameraUBO { float view[16]; float proj[16]; };
     *   UniformBuffer<CameraUBO> ubo;
     *   ubo.upload(data);
     *   ubo.bind(0); // layout(binding = 0) in the shader
     */
    template <typename T>
    class UniformBuffer final
    {
    public:
        static_assert(std::is_trivially_copyable_v<T>, "UniformBuffer<T> requires T to be trivially copyable");
        static_assert(std::is_standard_layout_v<T>, "UniformBuffer<T> requires T to be standard layout");

        /**
         * \brief Creates a uniform buffer sized for one instance of T.
         *
         * The buffer storage is allocated immediately using the provided usage hint.
         * \param usage Usage hint applied to storage allocation and updates.
         * \pre An OpenGL context must be current.
         */
        explicit UniformBuffer(Buffer::Usage usage = Buffer::Usage::DynamicDraw)
            : m_buffer{ Buffer::Target::UniformBuffer }
        {
            if (sizeof(T) > static_cast<std::size_t>(Context::current().maxUniformBlockSize()))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: UniformBuffer::UniformBuffer(): sizeof(T) %zu exceeds "
                    "GL_MAX_UNIFORM_BLOCK_SIZE (%d)\n",
                    sizeof(T),
                    Context::current().maxUniformBlockSize());
                return;
            }
            m_buffer.setData(nullptr, sizeof(T), usage);
        }

        UniformBuffer(const UniformBuffer&) = delete;
        UniformBuffer& operator=(const UniformBuffer&) = delete;
        UniformBuffer(UniformBuffer&&) noexcept = default;
        UniformBuffer& operator=(UniformBuffer&&) noexcept = default;

        /**
         * \brief Uploads one value of T to the underlying uniform buffer.
         * \param data Value to copy into the buffer storage.
         */
        void upload(const T& data)
        {
            if (m_buffer.size() < sizeof(T))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: UniformBuffer::upload(): buffer size %zu is smaller than sizeof(T) %zu\n",
                    m_buffer.size(),
                    sizeof(T));
                return;
            }
            m_buffer.setSubData(&data, 0, sizeof(T));
        }

        /**
         * \brief Uploads a sub-range of the uniform block, without touching the rest of the buffer.
         * \param data Value to copy into the buffer storage.
         * \param offset Byte offset within T where data is written.
         */
        template <typename U>
        void upload(const U& data, std::size_t offset)
        {
            static_assert(std::is_trivially_copyable_v<U>, "upload<U>() requires U to be trivially copyable");

            if (offset > sizeof(T) || sizeof(U) > sizeof(T) - offset)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: UniformBuffer::upload(): range [%zu, %zu) exceeds sizeof(T) (%zu)\n",
                    offset,
                    offset + sizeof(U),
                    sizeof(T));
                return;
            }

            if (m_buffer.size() < sizeof(T))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: UniformBuffer::upload(): buffer size %zu is smaller than sizeof(T) %zu\n",
                    m_buffer.size(),
                    sizeof(T));
                return;
            }

            m_buffer.setSubData(&data, offset, sizeof(U));
        }

        /**
         * \brief Binds the uniform buffer to an indexed binding point.
         * \param bindingPoint Binding index expected by the GLSL uniform block.
         */
        void bind(GLuint bindingPoint) const
        {
            if (bindingPoint >= static_cast<GLuint>(Context::current().maxUniformBufferBindings()))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: UniformBuffer::bind(): bindingPoint %u exceeds "
                    "GL_MAX_UNIFORM_BUFFER_BINDINGS\n",
                    bindingPoint);
                return;
            }
            m_buffer.bind(bindingPoint);
        }

        /**
         * \brief Binds a byte range of the uniform buffer to an indexed binding point.
         * \param bindingPoint Binding index expected by the GLSL uniform block.
         * \param offset Byte offset of the first bound byte.
         * \param size Size in bytes of the bound range.
         */
        void bind(GLuint bindingPoint, std::size_t offset, std::size_t size) const
        {
            if (bindingPoint >= static_cast<GLuint>(Context::current().maxUniformBufferBindings()))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: UniformBuffer::bind(): bindingPoint %u exceeds "
                    "GL_MAX_UNIFORM_BUFFER_BINDINGS\n",
                    bindingPoint);
                return;
            }

            if (offset > sizeof(T) || size > sizeof(T) - offset)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: UniformBuffer::bind(): range [%zu, %zu) exceeds sizeof(T) (%zu)\n",
                    offset,
                    offset + size,
                    sizeof(T));
                return;
            }
            m_buffer.bind(bindingPoint, offset, size);
        }

        /**
         * \brief Returns the OpenGL buffer object id owned by the underlying uniform buffer.
         * \return Non-zero id when valid, 0 otherwise.
         */
        [[nodiscard]] GLuint id() const noexcept { return m_buffer.id(); }

        /**
         * \brief Indicates whether the wrapper owns a valid OpenGL uniform buffer object.
         * \return True when id() is non-zero, false otherwise.
         */
        [[nodiscard]] bool isValid() const noexcept { return m_buffer.isValid(); }

        /**
         * \brief Returns the currently allocated uniform buffer size.
         * \return Size in bytes of the underlying buffer storage.
         */
        [[nodiscard]] std::size_t size() const noexcept { return m_buffer.size(); }

    private:
        Buffer m_buffer;
    };
} // namespace lmnk::gl
