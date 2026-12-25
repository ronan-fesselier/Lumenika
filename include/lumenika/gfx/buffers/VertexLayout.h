#pragma once

/**
 * \file VertexLayout.h
 * \brief Declares vertex attribute layout descriptors used to describe buffer formats for vertex arrays.
 */

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <vector>

namespace lmnk::gfx
{
    /**
     * \class VertexLayout
     * \brief Describes the format of one vertex as a sequence of typed attributes.
     *
     * The layout stores the ordered attributes used by a vertex buffer along with
     * their byte offsets and the final vertex stride.
     */
    class VertexLayout final
    {
    public:
        /**
         * \brief Enumerates the supported attribute element formats. Normalization is encoded in the type.
         */
        enum class Type : unsigned int
        {
            // clang-format off
            Half,        ///< 16-bit float × 1
            Half2,       ///< 16-bit float × 2
            Half3,       ///< 16-bit float × 3
            Half4,       ///< 16-bit float × 4

            Float,       ///< 32-bit float × 1
            Float2,      ///< 32-bit float × 2
            Float3,      ///< 32-bit float × 3
            Float4,      ///< 32-bit float × 4

            UInt,        ///< unsigned 32-bit int × 1

            Int,         ///< signed 32-bit int × 1
            Int2,        ///< signed 32-bit int × 2
            Int3,        ///< signed 32-bit int × 3
            Int4,        ///< signed 32-bit int × 4

            UShort2,     ///< unsigned 16-bit int × 2
            UShort4,     ///< unsigned 16-bit int × 4

            Short2,      ///< signed 16-bit int × 2
            Short4,      ///< signed 16-bit int × 4

            UByte2,      ///< unsigned 8-bit int × 2
            UByte3,      ///< unsigned 8-bit int × 3
            UByte4,      ///< unsigned 8-bit int × 4

            Byte4,       ///< signed 8-bit int × 4

            UShort2Norm, ///< unsigned 16-bit int × 2, normalized to [0, 1]
            UShort4Norm, ///< unsigned 16-bit int × 4, normalized to [0, 1]

            Short2Norm,  ///< signed 16-bit int × 2, normalized to [-1, 1]
            Short4Norm,  ///< signed 16-bit int × 4, normalized to [-1, 1]

            UByte2Norm,  ///< unsigned 8-bit int × 2, normalized to [0, 1]
            UByte3Norm,  ///< unsigned 8-bit int × 3, normalized to [0, 1]
            UByte4Norm,  ///< unsigned 8-bit int × 4, normalized to [0, 1]

            Byte4Norm    ///< signed 8-bit int × 4, normalized to [-1, 1]
            // clang-format on
        };

        /**
         * \brief Describes one attribute inside a vertex.
         */
        struct Attribute
        {
            std::uint32_t location; ///< Shader location consumed by the attribute
            Type type;              ///< Element format used by the attribute
            std::size_t offset;     ///< Byte offset of the attribute from the start of the vertex
        };

        VertexLayout() = default;

        /**
         * \brief Builds a tightly packed vertex layout from an ordered list of attribute formats.
         * \param types Attribute formats in the order they appear in a vertex.
         */
        VertexLayout(std::initializer_list<Type> types)
        {
            m_attributes.reserve(types.size());
            for (Type t : types)
            {
                addAttribute(t);
            }
        }

        /**
         * \brief Appends one attribute to the end of the layout.
         * \param type Attribute format to append.
         */
        void addAttribute(Type type)
        {
            const std::uint32_t location = static_cast<std::uint32_t>(m_attributes.size());
            const std::size_t offset = m_stride;
            m_attributes.push_back({ location, type, offset });
            m_stride += size(type);
        }

        /**
         * \brief Returns the byte size of one vertex described by the layout.
         * \return Stride in bytes.
         */
        [[nodiscard]] std::size_t stride() const noexcept { return m_stride; }

        /**
         * \brief Returns the ordered list of vertex attributes.
         * \return Reference to the attribute descriptor array.
         */
        [[nodiscard]] const std::vector<Attribute>& attributes() const noexcept { return m_attributes; }

        /**
         * \brief Returns whether the layout contains no attributes.
         * \return True when no attributes are present, false otherwise.
         */
        [[nodiscard]] bool empty() const noexcept { return m_attributes.empty(); }

        /**
         * \brief Returns the component count for an attribute format.
         * \param t Attribute format to inspect.
         * \return Number of scalar components in the attribute.
         */
        [[nodiscard]] static int count(Type t) noexcept
        {
            switch (t)
            {
                case Type::Half:
                case Type::Float:
                case Type::UInt:
                case Type::Int:
                    return 1;
                case Type::Half2:
                case Type::Float2:
                case Type::Int2:
                case Type::UShort2:
                case Type::Short2:
                case Type::UByte2:
                case Type::UShort2Norm:
                case Type::Short2Norm:
                case Type::UByte2Norm:
                    return 2;
                case Type::Half3:
                case Type::Float3:
                case Type::Int3:
                case Type::UByte3:
                case Type::UByte3Norm:
                    return 3;
                case Type::Half4:
                case Type::Float4:
                case Type::Int4:
                case Type::UShort4:
                case Type::Short4:
                case Type::UByte4:
                case Type::Byte4:
                case Type::UShort4Norm:
                case Type::Short4Norm:
                case Type::UByte4Norm:
                case Type::Byte4Norm:
                    return 4;
            }

            std::fprintf(stderr, "[lumenika::gfx] WARNING: VertexLayout::count(): invalid VertexLayout::Type\n");
            return 1;
        }

        /**
         * \brief Returns the byte size of an attribute format.
         * \param t Attribute format to inspect.
         * \return Attribute size in bytes.
         */
        [[nodiscard]] static std::size_t size(Type t) noexcept
        {
            switch (t)
            {
                case Type::Half:
                    return 2;
                case Type::Half2:
                    return 4;
                case Type::Half3:
                    return 6;
                case Type::Half4:
                    return 8;
                case Type::Float:
                    return 4;
                case Type::Float2:
                    return 8;
                case Type::Float3:
                    return 12;
                case Type::Float4:
                    return 16;
                case Type::UInt:
                    return 4;
                case Type::Int:
                    return 4;
                case Type::Int2:
                    return 8;
                case Type::Int3:
                    return 12;
                case Type::Int4:
                    return 16;
                case Type::UShort2:
                case Type::UShort2Norm:
                case Type::Short2:
                case Type::Short2Norm:
                    return 4;
                case Type::UShort4:
                case Type::UShort4Norm:
                case Type::Short4:
                case Type::Short4Norm:
                    return 8;
                case Type::UByte2:
                case Type::UByte2Norm:
                    return 2;
                case Type::UByte3:
                case Type::UByte3Norm:
                    return 3;
                case Type::UByte4:
                case Type::UByte4Norm:
                case Type::Byte4:
                case Type::Byte4Norm:
                    return 4;
            }

            std::fprintf(stderr, "[lumenika::gfx] WARNING: VertexLayout::size(): invalid VertexLayout::Type\n");
            return 4;
        }

        /**
         * \brief Returns whether an attribute type is read by the GPU as a true (non-normalized) integer.
         * \param t Attribute format to inspect.
         * \return True for true integer formats, false for floating-point and normalized formats.
         */
        [[nodiscard]] static bool isInteger(Type t) noexcept
        {
            switch (t)
            {
                case Type::Half:
                case Type::Half2:
                case Type::Half3:
                case Type::Half4:
                case Type::Float:
                case Type::Float2:
                case Type::Float3:
                case Type::Float4:
                case Type::UShort2Norm:
                case Type::UShort4Norm:
                case Type::Short2Norm:
                case Type::Short4Norm:
                case Type::UByte2Norm:
                case Type::UByte3Norm:
                case Type::UByte4Norm:
                case Type::Byte4Norm:
                    return false;
                case Type::UInt:
                case Type::Int:
                case Type::Int2:
                case Type::Int3:
                case Type::Int4:
                case Type::UShort2:
                case Type::UShort4:
                case Type::Short2:
                case Type::Short4:
                case Type::UByte2:
                case Type::UByte3:
                case Type::UByte4:
                case Type::Byte4:
                    return true;
            }

            std::fprintf(stderr, "[lumenika::gfx] WARNING: VertexLayout::isInteger(): invalid VertexLayout::Type\n");
            return false;
        }

    private:
        std::vector<Attribute> m_attributes;
        std::size_t m_stride = 0;
    };
} // namespace lmnk::gfx
