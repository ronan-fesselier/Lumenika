#include "lumenika/gl/material/Material.h"

#include "lumenika/gfx/pipeline/Bindings.h"
#include "lumenika/gl/core/Context.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"
#include "lumenika/gl/core/textures/Texture2D.h"
#include "lumenika/gl/pipeline/RenderState.h"
#include "lumenika/gl/resources/ShaderCache.h"
#include "lumenika/gl/resources/Texture2DCache.h"

#include <cstdint>
#include <cstdio>
#include <algorithm>
#include <optional>
#include <utility>

namespace lmnk::gl
{
    namespace
    {
        template <typename Map, typename T>
        void assignUniform(Map& uniforms, std::string_view name, T&& value)
        {
            uniforms.insert_or_assign(std::string{ name }, std::forward<T>(value));
        }

        constexpr GLuint MATERIAL_UNIT_COUNT =
            gfx::TextureBindings::USER_MATERIAL_LAST_UNIT - gfx::TextureBindings::USER_MATERIAL_FIRST_UNIT + 1;
        static_assert(MATERIAL_UNIT_COUNT <= 64, "material unit range must fit in a uint64_t bitmask");

        thread_local std::uint64_t s_materialOwnedUnits = 0;

        std::optional<GLuint> reservedMaterialUnit(std::string_view name) noexcept
        {
            if (name == "uDiffuseMap" || name == "uBaseColorMap")
            {
                return gfx::TextureBindings::MATERIAL_SLOT_0;
            }
            if (name == "uNormalMap")
            {
                return gfx::TextureBindings::MATERIAL_SLOT_1;
            }
            if (name == "uSpecularMap" || name == "uMetallicRoughnessMap")
            {
                return gfx::TextureBindings::MATERIAL_SLOT_2;
            }
            if (name == "uArmMap")
            {
                return gfx::TextureBindings::MATERIAL_SLOT_3;
            }
            return std::nullopt;
        }
    } // namespace

    Material Material::create(gfx::ShaderHandle shader, gfx::RenderState state)
    {
        Material mat;
        mat.m_shader = shader;
        mat.m_state = state;
        return mat;
    }

    void Material::setUniform(std::string_view name, int value)
    {
        assignUniform(m_uniforms, name, value);
    }

    void Material::setUniform(std::string_view name, float value)
    {
        assignUniform(m_uniforms, name, value);
    }

    void Material::setUniform(std::string_view name, const gfx::UniformVec2& v)
    {
        assignUniform(m_uniforms, name, v);
    }

    void Material::setUniform(std::string_view name, const gfx::UniformVec3& v)
    {
        assignUniform(m_uniforms, name, v);
    }

    void Material::setUniform(std::string_view name, const gfx::UniformVec4& v)
    {
        assignUniform(m_uniforms, name, v);
    }

    void Material::setUniform(std::string_view name, const gfx::UniformMat3& v)
    {
        assignUniform(m_uniforms, name, v);
    }

    void Material::setUniform(std::string_view name, const gfx::UniformMat4& v)
    {
        assignUniform(m_uniforms, name, v);
    }

    void Material::setUniformVec2(std::string_view name, const float* v)
    {
        if (!v)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Material::setUniformVec2(): pointer must not be null\n");
            return;
        }
        assignUniform(m_uniforms, name, gfx::UniformVec2{ v[0], v[1] });
    }

    void Material::setUniformVec3(std::string_view name, const float* v)
    {
        if (!v)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Material::setUniformVec3(): pointer must not be null\n");
            return;
        }
        assignUniform(m_uniforms, name, gfx::UniformVec3{ v[0], v[1], v[2] });
    }

    void Material::setUniformVec4(std::string_view name, const float* v)
    {
        if (!v)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Material::setUniformVec4(): pointer must not be null\n");
            return;
        }
        assignUniform(m_uniforms, name, gfx::UniformVec4{ v[0], v[1], v[2], v[3] });
    }

    void Material::setUniformMat3(std::string_view name, const float* m)
    {
        if (!m)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Material::setUniformMat3(): pointer must not be null\n");
            return;
        }
        gfx::UniformMat3 mat;
        std::copy(m, m + 9, mat.data());
        assignUniform(m_uniforms, name, mat);
    }

    void Material::setUniformMat4(std::string_view name, const float* m)
    {
        if (!m)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Material::setUniformMat4(): pointer must not be null\n");
            return;
        }
        gfx::UniformMat4 mat;
        std::copy(m, m + 16, mat.data());
        assignUniform(m_uniforms, name, mat);
    }

    const gfx::Uniform* Material::uniform(std::string_view name) const noexcept
    {
        auto it = m_uniforms.find(name);
        return it != m_uniforms.end() ? &it->second : nullptr;
    }

    bool Material::hasUniform(std::string_view name) const noexcept
    {
        return m_uniforms.find(name) != m_uniforms.end();
    }

    void Material::clearUniform(std::string_view name)
    {
        if (auto it = m_uniforms.find(name); it != m_uniforms.end())
        {
            m_uniforms.erase(it);
        }
    }

    void Material::clearUniforms()
    {
        m_uniforms.clear();
    }

    void Material::setTexture(std::string_view name, gfx::Texture2DHandle handle)
    {
        if (name == "uEnvMap")
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Material::setTexture(): 'uEnvMap' is frame-global, bound by Renderer from "
                "FrameData::envMap, not by Material::bind(). This call has no effect\n");
            return;
        }
        m_textures[std::string{ name }] = handle;
    }

    bool Material::hasTexture(std::string_view name) const noexcept
    {
        return m_textures.find(name) != m_textures.end();
    }

    void Material::clearTexture(std::string_view name)
    {
        if (auto it = m_textures.find(name); it != m_textures.end())
        {
            m_textures.erase(it);
        }
    }

    void Material::clearTextures()
    {
        m_textures.clear();
    }

    void Material::setMaterialBlockBytes(const void* data, std::size_t size)
    {
        if (size == 0)
        {
            m_materialBlockBytes.clear();
            m_materialBlockDirty = true;
            return;
        }
        if (!data)
        {
            std::fprintf(stderr, "[lumenika::gl] WARNING: Material::setMaterialBlock(): null data, ignored\n");
            return;
        }
        if (size > static_cast<std::size_t>(Context::current().maxUniformBlockSize()))
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Material::setMaterialBlock(): size %zu exceeds "
                "GL_MAX_UNIFORM_BLOCK_SIZE (%d), ignored\n",
                size,
                Context::current().maxUniformBlockSize());
            return;
        }

        const auto* bytes = static_cast<const std::byte*>(data);
        m_materialBlockBytes.assign(bytes, bytes + size);
        m_materialBlockDirty = true;
    }

    void Material::bind(ShaderCache& shaderCache, const Texture2DCache& textureCache)
    {
        ShaderProgram* shader = shaderCache.get(m_shader);
        if (!shader)
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Material::bind(): missing shader handle (%llu), bind skipped\n",
                static_cast<unsigned long long>(m_shader.id));
            return;
        }

        shader->bind();
        applyRenderState(m_state);

        if (m_materialBlockBytes.empty())
        {
            std::fprintf(
                stderr,
                "[lumenika::gl] WARNING: Material::bind(): no MaterialBlock set, shader may read a stale UBO at "
                "binding %u\n",
                gfx::UboBindings::MATERIAL_BLOCK);
        }
        else
        {
            if (!m_materialBlockBuffer.has_value() || m_materialBlockBuffer->size() != m_materialBlockBytes.size())
            {
                m_materialBlockBuffer.emplace(Buffer::Target::UniformBuffer);
                m_materialBlockBuffer->setData(
                    m_materialBlockBytes.data(), m_materialBlockBytes.size(), Buffer::Usage::DynamicDraw);
                m_materialBlockDirty = false;
            }
            else if (m_materialBlockDirty)
            {
                m_materialBlockBuffer->setSubData(m_materialBlockBytes.data(), 0, m_materialBlockBytes.size());
                m_materialBlockDirty = false;
            }
            m_materialBlockBuffer->bind(gfx::UboBindings::MATERIAL_BLOCK);
        }

        for (const auto& [name, uniform] : m_uniforms)
        {
            std::visit([&](const auto& v) { shader->setUniform(name, v); }, uniform);
        }

        // Unbind only the units a previous Material owned
        // Manual user bindings on other units in [FIRST, LAST] are left alone
        if (s_materialOwnedUnits != 0)
        {
            for (GLuint i = 0; i < MATERIAL_UNIT_COUNT; ++i)
            {
                if (s_materialOwnedUnits & (std::uint64_t{ 1 } << i))
                {
                    Texture2D::unbind(gfx::TextureBindings::USER_MATERIAL_FIRST_UNIT + i);
                }
            }
            s_materialOwnedUnits = 0;
        }

        GLuint unit = gfx::TextureBindings::USER_MATERIAL_FIRST_UNIT;
        for (const auto& [name, handle] : m_textures)
        {
            const Texture2D* tex = textureCache.get(handle);
            if (!tex)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: Material::bind(): missing texture handle (%llu) for sampler '%s'\n",
                    static_cast<unsigned long long>(handle.id),
                    name.c_str());
                continue;
            }

            if (const auto reservedUnit = reservedMaterialUnit(name); reservedUnit.has_value())
            {
                tex->bind(*reservedUnit);
                shader->setUniform(name, static_cast<int>(*reservedUnit));
                continue;
            }

            if (unit > gfx::TextureBindings::USER_MATERIAL_LAST_UNIT)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: Material::bind(): too many textures bound, sampler '%s' exceeds the "
                    "user material unit range\n",
                    name.c_str());
                continue;
            }

            tex->bind(unit);
            shader->setUniform(name, static_cast<int>(unit));
            s_materialOwnedUnits |= (std::uint64_t{ 1 } << (unit - gfx::TextureBindings::USER_MATERIAL_FIRST_UNIT));
            ++unit;
        }
    }
} // namespace lmnk::gl
