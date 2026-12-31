#pragma once

#include <lumenika/gl/core/textures/TextureCube.h>

#include <stb/stb_image.h>

#include <embedded_textures.h>

#include <cstdio>
#include <cstring>

namespace lmnk::samples
{
    // srgb=true for LDR skyboxes (jpg/png), srgb=false for linear/HDR cube maps
    // faceNames must be ordered +X,-X,+Y,-Y,+Z,-Z
    inline gl::TextureCube loadEmbeddedTextureCube(const char* baseDir, bool srgb, const char* const faceNames[6])
    {
        gl::TextureCube::FaceData faces[6]{};
        unsigned char* decoded[6]{};

        for (int i = 0; i < 6; ++i)
        {
            char name[256]{};
            std::snprintf(name, sizeof(name), "%s/%s", baseDir, faceNames[i]);

            const auto* res = lmnk::samples::textures::find(name);
            if (!res)
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: loadEmbeddedTextureCube(): cubemap face not found: %s\n",
                    name);
                for (unsigned char* p : decoded)
                {
                    if (p)
                    {
                        stbi_image_free(p);
                    }
                }
                return {};
            }

            int w = 0;
            int h = 0;
            int c = 0;
            stbi_set_flip_vertically_on_load(0);
            decoded[i] = stbi_load_from_memory(
                reinterpret_cast<const stbi_uc*>(res->data), static_cast<int>(res->size), &w, &h, &c, 4);
            if (!decoded[i])
            {
                std::fprintf(
                    stderr,
                    "[lumenika::samples] WARNING: loadEmbeddedTextureCube(): cubemap decode failed: %s\n",
                    name);
                for (unsigned char* p : decoded)
                {
                    if (p)
                    {
                        stbi_image_free(p);
                    }
                }
                return {};
            }

            faces[i] = { decoded[i], w, h };
        }

        const auto internalFormat =
            srgb ? gl::TextureCube::InternalFormat::SRGB8_Alpha : gl::TextureCube::InternalFormat::RGBA8;

        auto cube = gl::TextureCube::fromMemory(
            faces,
            { .generateMipmaps = false,
              .minFilter = gl::TextureCube::Filter::Linear,
              .magFilter = gl::TextureCube::Filter::Linear,
              .wrapS = gl::TextureCube::Wrap::ClampToEdge,
              .wrapT = gl::TextureCube::Wrap::ClampToEdge,
              .wrapR = gl::TextureCube::Wrap::ClampToEdge,
              .internalFormat = internalFormat });

        for (unsigned char* p : decoded)
        {
            if (p)
            {
                stbi_image_free(p);
            }
        }

        return cube;
    }
} // namespace lmnk::samples
