#pragma once

/**
 * \file ObjLoader.h
 * \brief Declares helpers that load MeshData from source files or embedded resource contents.
 */

#include <lumenika/gfx/mesh/MeshData.h>

#include <filesystem>
#include <istream>
#include <optional>
#include <string_view>

namespace lmnk::samples
{
    /**
     * \brief Utility class loading mesh files into CPU-side MeshData structures.
     *
     * \note Minimal OBJ support: single mesh/material per file (no mtllib, usemtl, g, o, or s
     * directives), and n-gon faces are fan-triangulated assuming convex polygons.
     */
    class ObjLoader final
    {
    public:
        /**
         * \brief Loads mesh data from in-memory OBJ text.
         * \param sourceText OBJ file contents.
         */
        static std::optional<lmnk::gfx::MeshData> fromSource(std::string_view sourceText);

        /**
         * \brief Loads mesh data from an OBJ filesystem path.
         * \param path Path to the source OBJ file.
         */
        static std::optional<lmnk::gfx::MeshData> fromFile(const std::filesystem::path& path);

    private:
        ObjLoader() = delete;

        static std::optional<lmnk::gfx::MeshData> parseOBJ(std::istream& stream, std::string_view sourceName);
    };
} // namespace lmnk::samples
