#pragma once

/**
 * \file Material.h
 * \brief Declares the runtime material object used to bind shaders, uniforms, textures and render state.
 */

#include "lumenika/gfx/pipeline/RenderState.h"
#include "lumenika/gfx/resources/Handle.h"
#include "lumenika/gfx/shaders/Uniforms.h"
#include "lumenika/gl/core/buffers/Buffer.h"

#include <GlExport.h>

#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace lmnk::gl
{
    class ShaderCache;
    class Texture2DCache;

    /**
     * \brief Runtime material state combining one shader, one render state and named uniforms/textures.
     */
    class Material final
    {
    public:
        /**
         * \brief std140-compatible material payload uploaded to the MaterialBlock uniform buffer.
         */
        struct GpuData
        {
            float baseColorAlpha[4] = { 1.f, 1.f, 1.f, 1.f };  ///< rgb = diffuse/base color, a = alpha
            float specColorShine[4] = { 1.f, 1.f, 1.f, 32.f }; ///< rgb = specular color    , w = shininess
        };

        static_assert(offsetof(GpuData, baseColorAlpha) == 0);
        static_assert(offsetof(GpuData, specColorShine) == 16);
        static_assert(sizeof(GpuData) == 32);

        /**
         * \brief Creates a material bound to a shader and an initial render state.
         * \param shader Shader handle used by the material.
         * \param state Initial render state applied when binding the material.
         * \return A material configured with the provided shader and baseline render state.
         */
        [[nodiscard]] static LUMENIKA_GL_API Material create(gfx::ShaderHandle shader, gfx::RenderState state);

        ~Material() = default;

        Material(const Material&) = delete;
        Material& operator=(const Material&) = delete;

        Material(Material&&) noexcept = default;
        Material& operator=(Material&&) noexcept = default;

        /**
         * \brief Sets an integer uniform override by name.
         * \param name Uniform identifier.
         * \param value Integer value to store.
         */
        LUMENIKA_GL_API void setUniform(std::string_view name, int value);

        /**
         * \brief Sets a float uniform override by name.
         * \param name Uniform identifier.
         * \param value Float value to store.
         */
        LUMENIKA_GL_API void setUniform(std::string_view name, float value);

        /**
         * \brief Sets a vec2 uniform override by name.
         * \param name Uniform identifier.
         * \param value Vec2 value to store.
         */
        LUMENIKA_GL_API void setUniform(std::string_view name, const gfx::UniformVec2& value);

        /**
         * \brief Sets a vec3 uniform override by name.
         * \param name Uniform identifier.
         * \param value Vec3 value to store.
         */
        LUMENIKA_GL_API void setUniform(std::string_view name, const gfx::UniformVec3& value);

        /**
         * \brief Sets a vec4 uniform override by name.
         * \param name Uniform identifier.
         * \param value Vec4 value to store.
         */
        LUMENIKA_GL_API void setUniform(std::string_view name, const gfx::UniformVec4& value);

        /**
         * \brief Sets a mat3 uniform override by name.
         * \param name Uniform identifier.
         * \param value Mat3 value to store.
         */
        LUMENIKA_GL_API void setUniform(std::string_view name, const gfx::UniformMat3& value);

        /**
         * \brief Sets a mat4 uniform override by name.
         * \param name Uniform identifier.
         * \param value Mat4 value to store.
         */
        LUMENIKA_GL_API void setUniform(std::string_view name, const gfx::UniformMat4& value);

        /**
         * \brief Sets a vec2 uniform from a raw pointer.
         * \param name Uniform identifier.
         * \param v Pointer to two floats.
         */
        LUMENIKA_GL_API void setUniformVec2(std::string_view name, const float* v);

        /**
         * \brief Sets a vec3 uniform from a raw pointer.
         * \param name Uniform identifier.
         * \param v Pointer to three floats.
         */
        LUMENIKA_GL_API void setUniformVec3(std::string_view name, const float* v);

        /**
         * \brief Sets a vec4 uniform from a raw pointer.
         * \param name Uniform identifier.
         * \param v Pointer to four floats.
         */
        LUMENIKA_GL_API void setUniformVec4(std::string_view name, const float* v);

        /**
         * \brief Sets a mat3 uniform from a raw pointer.
         * \param name Uniform identifier.
         * \param m Pointer to nine floats.
         */
        LUMENIKA_GL_API void setUniformMat3(std::string_view name, const float* m);

        /**
         * \brief Sets a mat4 uniform from a raw pointer.
         * \param name Uniform identifier.
         * \param m Pointer to sixteen floats.
         */
        LUMENIKA_GL_API void setUniformMat4(std::string_view name, const float* m);

        /**
         * \brief Returns a previously assigned uniform value by name.
         * \param name Uniform identifier.
         * \return Pointer to the stored uniform override, or nullptr if not found.
         */
        [[nodiscard]] LUMENIKA_GL_API const gfx::Uniform* uniform(std::string_view name) const noexcept;

        /**
         * \brief Returns whether a uniform override exists for \p name.
         * \param name Uniform identifier.
         * \return True when a uniform override exists, false otherwise.
         */
        [[nodiscard]] LUMENIKA_GL_API bool hasUniform(std::string_view name) const noexcept;

        /**
         * \brief Removes one uniform override.
         * \param name Uniform identifier.
         */
        LUMENIKA_GL_API void clearUniform(std::string_view name);

        /**
         * \brief Removes all uniform overrides.
         */
        LUMENIKA_GL_API void clearUniforms();

        /**
         * \brief Associates a named 2D texture with the material.
         * \param name Sampler uniform identifier.
         * \param handle Texture handle resolved through the texture cache.
         */
        LUMENIKA_GL_API void setTexture(std::string_view name, gfx::Texture2DHandle handle);

        /**
         * \brief Returns whether a texture binding exists for \p name.
         * \param name Sampler uniform identifier.
         * \return True when a named texture binding exists, false otherwise.
         */
        [[nodiscard]] LUMENIKA_GL_API bool hasTexture(std::string_view name) const noexcept;

        /**
         * \brief Removes one texture binding.
         * \param name Sampler uniform identifier.
         */
        LUMENIKA_GL_API void clearTexture(std::string_view name);

        /**
         * \brief Removes all texture bindings.
         */
        LUMENIKA_GL_API void clearTextures();

        /**
         * \brief Sets the MaterialBlock UBO data from any material-specific payload type.
         *
         * The block is uploaded and bound at the next call to bind(). Each call may use a
         * different T, the underlying storage is reallocated automatically if the byte size changes.
         * \param block Material parameters to upload.
         */
        template <typename T>
        void setMaterialBlock(const T& block)
        {
            static_assert(std::is_trivially_copyable_v<T>, "setMaterialBlock<T>() requires T to be trivially copyable");
            static_assert(std::is_standard_layout_v<T>, "setMaterialBlock<T>() requires T to be standard layout");
            setMaterialBlockBytes(&block, sizeof(T));
        }

        /**
         * \brief Replaces the render state used when binding the material.
         * \param state New render state.
         */
        void setRenderState(const gfx::RenderState& state) { m_state = state; }

        /**
         * \brief Returns the render state currently stored by the material.
         * \return Current material render state.
         */
        [[nodiscard]] const gfx::RenderState& renderState() const noexcept { return m_state; }

        /**
         * \brief Returns the shader handle associated with the material.
         * \return Shader handle used by this material.
         */
        [[nodiscard]] gfx::ShaderHandle shader() const noexcept { return m_shader; }

        /**
         * \brief Binds the material shader, applies the render state and uploads uniforms/textures.
         * \param shaderCache Shader cache used to resolve the shader handle.
         * \param textureCache Texture cache used to resolve texture handles.
         * \pre An OpenGL context must be current (the first call also lazily allocates the
         *      MaterialBlock UBO).
         */
        LUMENIKA_GL_API void bind(ShaderCache& shaderCache, const Texture2DCache& textureCache);

    private:
        Material() = default;

        struct StringHash
        {
            using is_transparent = void;
            std::size_t operator()(std::string_view sv) const noexcept { return std::hash<std::string_view>{}(sv); }
            std::size_t operator()(const std::string& s) const noexcept { return std::hash<std::string>{}(s); }
        };

        LUMENIKA_GL_API void setMaterialBlockBytes(const void* data, std::size_t size);

        gfx::ShaderHandle m_shader;
        gfx::RenderState m_state;
        std::unordered_map<std::string, gfx::Uniform, StringHash, std::equal_to<>> m_uniforms;
        std::map<std::string, gfx::Texture2DHandle, std::less<>> m_textures;

        std::vector<std::byte> m_materialBlockBytes;
        std::optional<Buffer> m_materialBlockBuffer;
        bool m_materialBlockDirty = true;
    };
} // namespace lmnk::gl
