#pragma once

#include <lumenika/gl/core/textures/Texture2D.h>

#include <stb/stb_image.h>

#include <embedded_textures.h>
#include <embedded_objects.h>

#include <cstdio>

namespace lmnk::samples
{
    // srgb=true for diffuse/albedo/emissive textures, srgb=false for normal/roughness/specular/AO maps
    inline gl::Texture2D loadEmbeddedTexture(const char* name, bool flipY = true, bool srgb = false)
    {
        const auto* res = lmnk::samples::textures::find(name);
        if (!res)
        {
            res = lmnk::samples::models::find(name);
        }
        if (!res)
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: lmnk::samples::loadEmbeddedTexture(): texture not found: %s\n",
                name);
            return {};
        }

        int w = 0;
        int h = 0;
        int c = 0;
        stbi_set_flip_vertically_on_load(flipY ? 1 : 0);
        unsigned char* px = stbi_load_from_memory(
            reinterpret_cast<const stbi_uc*>(res->data), static_cast<int>(res->size), &w, &h, &c, 4);
        stbi_set_flip_vertically_on_load(0);

        if (!px)
        {
            std::fprintf(
                stderr,
                "[lumenika::samples] WARNING: lmnk::samples::loadEmbeddedTexture(): stb decode failed: %s\n",
                name);
            return {};
        }

        const auto internalFormat =
            srgb ? gl::Texture2D::InternalFormat::SRGB8_Alpha : gl::Texture2D::InternalFormat::RGBA8;

        auto tex = gl::Texture2D::fromMemory(
            px,
            w,
            h,
            { .wrapS = gl::Texture2D::Wrap::Repeat,
              .wrapT = gl::Texture2D::Wrap::Repeat,
              .internalFormat = internalFormat });

        stbi_image_free(px);
        return tex;
    }
} // namespace lmnk::samples
