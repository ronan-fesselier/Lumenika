#pragma once

/**
 * \file RenderResources.h
 * \brief Declares the bundle of resource caches used to resolve queued draw commands.
 */

#include "lumenika/gl/resources/MaterialCache.h"
#include "lumenika/gl/resources/MeshCache.h"
#include "lumenika/gl/resources/SamplerCache.h"
#include "lumenika/gl/resources/ShaderCache.h"
#include "lumenika/gl/resources/Texture2DCache.h"
#include "lumenika/gl/resources/TextureCubeCache.h"

namespace lmnk::gl
{
    /**
     * \brief Bundle of non-owning resource cache references used to resolve gfx::RenderCommand
     *        handles into concrete GL resources.
     *
     * RenderResources owns none of the referenced caches. Every cache must outlive any Renderer
     * or RenderPass holding a RenderResources bundle.
     */
    struct RenderResources
    {
        MeshCache& meshes;
        MaterialCache& materials;
        ShaderCache& shaders;
        Texture2DCache& textures2D;
        TextureCubeCache& texturesCube;
        SamplerCache& samplers;
    };
} // namespace lmnk::gl
