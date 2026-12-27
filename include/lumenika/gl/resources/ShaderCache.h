#pragma once

/**
 * \file ShaderCache.h
 * \brief Declares the cache used to store ShaderProgram instances.
 */

#include "lumenika/gfx/resources/ResourceCache.h"
#include "lumenika/gl/core/shaders/ShaderProgram.h"

#include <cstdio>
#include <initializer_list>
#include <utility>

namespace lmnk::gl
{
    /**
     * \brief Cache of shader programs keyed by ShaderHandle.
     */
    class ShaderCache final : public gfx::ResourceCache<gfx::ShaderTag, ShaderProgram>
    {
    public:
        /**
         * \brief Compiles and links a shader program from in-memory sources and stores it in the cache.
         * \param sources Shader stages and source strings passed to ShaderProgram::fromSources().
         * \return A stable handle referencing the cached program, or an invalid handle on failure.
         */
        [[nodiscard]] gfx::ShaderHandle compile(std::initializer_list<ShaderProgram::ShaderSource> sources)
        {
            ShaderProgram program = ShaderProgram::fromSources(sources);
            if (!program.isValid())
            {
                std::fprintf(
                    stderr, "[lumenika::gl] WARNING: ShaderCache::compile(): shader compilation or linking failed\n");
                return {};
            }
            return add(std::move(program));
        }

        /**
         * \brief Compiles and links a shader program from files on disk and stores it in the cache.
         * \param files Shader stages and file paths passed to ShaderProgram::fromFiles().
         * \return A stable handle referencing the cached program, or an invalid handle on failure.
         */
        [[nodiscard]] gfx::ShaderHandle compileFromFiles(std::initializer_list<ShaderProgram::ShaderFile> files)
        {
            ShaderProgram program = ShaderProgram::fromFiles(files);
            if (!program.isValid())
            {
                std::fprintf(
                    stderr,
                    "[lumenika::gl] WARNING: ShaderCache::compileFromFiles(): shader compilation or linking "
                    "failed\n");
                return {};
            }
            return add(std::move(program));
        }
    };
} // namespace lmnk::gl
