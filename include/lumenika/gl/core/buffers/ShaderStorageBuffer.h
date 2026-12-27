#pragma once

/**
 * \file ShaderStorageBuffer.h
 * \brief Declares a typed shader storage buffer wrapper built on top of Buffer.
 */

#include "Buffer.h"

#include "lumenika/gl/core/Context.h"

#include <cstdio>
#include <type_traits>

namespace lmnk::gl
{
    /**
     * \class ShaderStorageBuffer
     * \brief Typed SSBO wrapper around Buffer.
     *
     * Supports both single-element and array uploads. T can use std430 layout
     * (no vec3 padding restrictions unlike std140 UBOs).
     *
     * Single element:
     *   struct MyData { float transforms[64]; };
     *   ShaderStorageBuffer<MyData> ssbo;
     *   ssbo.upload(data);
     *   ssbo.bind(1); // layout(std430, binding = 1) in the shader
     *
     * Array of elements:
     *   ShaderStorageBuffer<float> ssbo;
     *   ssbo.upload(transforms.data(), transforms.size());
     *   ssbo.bind(2);
     */
    template <typename T>
    class ShaderStorageBuffer final
    {
    public:
        static_assert(std::is_trivially_copyable_v<T>, "ShaderStorageBuffer<T> requires T to be trivially copyable");
        static_assert(std::is_standard_layout_v<T>, "ShaderStorageBuffer<T> requires T to be standard layout");
        /**
         * \brief Creates an empty shader storage buffer wrapper.
         * \param usage Usage hint applied to future storage uploads.
         */
        ShaderStorageBuffer(Buffer::Usage usage = Buffer::Usage::DynamicDraw)
            : m_buffer{ Buffer::Target::ShaderStorage },
              m_bufferUsage{ usage }
        {}

        ShaderStorageBuffer(const ShaderStorageBuffer&) = delete;
        ShaderStorageBuffer& operator=(const ShaderStorageBuffer&) = delete;
        ShaderStorageBuffer(ShaderStorageBuffer&&) noexcept = default;
        ShaderStorageBuffer& operator=(ShaderStorageBuffer&&) noexcept = default;

        /**
         * \brief Uploads a single value of T to the storage buffer.
         * \param data Value to upload.
         *
         * Always reallocates GPU storage (glBufferData), regardless of whether the size changed.
         * For repeated per-frame updates where the element count stays the same, prefer
         * \c upload(const T*, offset, count) instead, which writes in place (glBufferSubData)
         * without reallocating.
         */
        void upload(const T& data)
        {
            m_buffer.setData(&data, sizeof(T), m_bufferUsage);
            m_count = m_buffer.isValid() ? 1 : 0;
        }

        /**
         * \brief Uploads an array of T values to the storage buffer.
         * \param data Pointer to the first element to upload.
         * \param count Number of elements to upload.
         *
         * Always reallocates GPU storage (glBufferData), regardless of whether \c count changed
         * from the previous upload. Use this for the initial upload or when the element count
         * changes. For repeated per-frame updates at a stable count, prefer
         * \c upload(const T*, offset, count), which writes in place (glBufferSubData) without
         * reallocating.
         *
         * When \c count is zero, this resets the buffer to empty (count() becomes zero), unlike
         * \c upload(const T*, offset, count), which treats a zero count as a no-op.
         */
        void upload(const T* data, std::size_t count)
        {
            if (count == 0)
            {
                m_buffer.setData(nullptr, 0, m_bufferUsage);
                m_count = 0;
                return;
            }

            if (data == nullptr)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: ShaderStorageBuffer::upload(): data must not be null when count > 0\n");
                return;
            }
            m_buffer.setData(data, sizeof(T) * count, m_bufferUsage);
            m_count = m_buffer.isValid() ? count : 0;
        }

        /**
         * \brief Updates a subrange of the existing storage buffer.
         * \param data Pointer to the first element to upload.
         * \param offset Element offset inside the buffer.
         * \param count Number of elements to upload.
         *
         * Writes in place (glBufferSubData) without reallocating GPU storage. The efficient path
         * for repeated per-frame updates. Requires a prior call to \c upload(const T&) or
         * \c upload(const T*, count) to have allocated storage for at least \c offset + count elements.
         *
         * When \c count is zero, this is a no-op that leaves the buffer's allocated storage and
         * count() unchanged, unlike \c upload(const T*, count), which resets the buffer to empty
         * when given a count of zero.
         */
        void upload(const T* data, std::size_t offset, std::size_t count)
        {
            if (count == 0)
            {
                return;
            }

            if (data == nullptr)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: ShaderStorageBuffer::upload(offset): data must not be null when count "
                    "> 0\n");
                return;
            }

            if (offset > m_count || count > m_count - offset)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: ShaderStorageBuffer::upload(offset): range out of bounds\n");
                return;
            }

            m_buffer.setSubData(data, sizeof(T) * offset, sizeof(T) * count);
        }

        /**
         * \brief Binds the storage buffer to an indexed binding point.
         * \param bindingPoint Binding index expected by the GLSL shader storage block.
         */
        void bind(GLuint bindingPoint) const
        {
            if (bindingPoint >= static_cast<GLuint>(Context::current().maxShaderStorageBufferBindings()))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: ShaderStorageBuffer::bind(): bindingPoint %u exceeds "
                    "GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS\n",
                    bindingPoint);
                return;
            }
            m_buffer.bind(bindingPoint);
        }

        /**
         * \brief Binds a range of the storage buffer to an indexed binding point.
         * \param bindingPoint Binding index expected by the GLSL shader storage block.
         * \param offset Element offset of the first bound element.
         * \param count Number of bound elements.
         */
        void bind(GLuint bindingPoint, std::size_t offset, std::size_t count) const
        {
            if (bindingPoint >= static_cast<GLuint>(Context::current().maxShaderStorageBufferBindings()))
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: ShaderStorageBuffer::bind(offset): bindingPoint %u exceeds "
                    "GL_MAX_SHADER_STORAGE_BUFFER_BINDINGS\n",
                    bindingPoint);
                return;
            }

            if (offset > m_count || count > m_count - offset)
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: ShaderStorageBuffer::bind(offset): range out of bounds\n");
                return;
            }

            const std::size_t byteOffset = sizeof(T) * offset;
            const auto alignment = static_cast<std::size_t>(Context::current().shaderStorageBufferOffsetAlignment());
            if (alignment > 0 && (byteOffset % alignment) != 0)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: ShaderStorageBuffer::bind(offset): byte offset %zu is not a multiple "
                    "of GL_SHADER_STORAGE_BUFFER_OFFSET_ALIGNMENT (%zu)\n",
                    byteOffset,
                    alignment);
                return;
            }

            m_buffer.bind(bindingPoint, byteOffset, sizeof(T) * count);
        }

        /**
         * \brief Returns the number of T elements currently represented by the buffer.
         */
        [[nodiscard]] std::size_t count() const noexcept { return m_count; }

        /**
         * \brief Returns the total size in bytes currently represented by the buffer.
         */
        [[nodiscard]] std::size_t size() const noexcept { return sizeof(T) * m_count; }

        /**
         * \brief Indicates whether the wrapper owns a valid OpenGL buffer object.
         * \return True when the underlying buffer is valid, false otherwise.
         */
        [[nodiscard]] bool isValid() const noexcept { return m_buffer.isValid(); }

    private:
        Buffer m_buffer;
        Buffer::Usage m_bufferUsage;
        std::size_t m_count = 0;
    };
} // namespace lmnk::gl
