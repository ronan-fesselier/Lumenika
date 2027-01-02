#pragma once

/**
 * \file Bindings.h
 * \brief Declares binding point conventions shared by the GL pipeline, materials and shaders.
 */

namespace lmnk::gfx
{
    // clang-format off
    /**
     * \brief Binding indices used by uniform buffers.
     */
    struct UboBindings
    {
        // Global pipeline
        static constexpr unsigned int CAMERA_BLOCK             = 0;  ///< Camera matrices and position
        static constexpr unsigned int AMBIENT_LIGHT_BLOCK      = 1;  ///< Primary ambient light
        static constexpr unsigned int DIRECTIONAL_LIGHT_BLOCK  = 2;  ///< DirectionalLight UBO
        static constexpr unsigned int SHADOW_MATRICES_BLOCK    = 3;  ///< ShadowMatrices UBO
        static constexpr unsigned int SHADOW_DEPTH_BLOCK       = 4;  ///< ShadowDepth UBO

        // Per-draw
        static constexpr unsigned int OBJECT_BLOCK             = 8;  ///< Per-draw model/normal matrix block

        // Per-material
        static constexpr unsigned int MATERIAL_BLOCK           = 16; ///< Per-material block, layout defined by the active material type (e.g. gl::BlinnPhongMaterial::Block)
    };

    /**
     * \brief Binding indices used by shader storage buffers.
     */
    struct SsboBindings
    {
        static constexpr unsigned int PUNCTUAL_LIGHTS_BLOCK    = 0;  ///< LightBlock (point + spot)
    };

    /**
     * \brief Pipeline capacity limits shared by the shadow and light subsystems.
     */
    struct PipelineLimits
    {
        static constexpr unsigned int MAX_POINT_SHADOWS        = 4;
        static constexpr unsigned int MAX_SPOT_SHADOWS         = 4;
    };

    /**
     * \brief Texture unit conventions used by the built-in materials and render passes.
     */
    struct TextureBindings
    {
        // Frame-global shadow texture units
        static constexpr unsigned int POINT_SHADOWMAP_BASE     = 4;  ///< Units 4-7  (up to PipelineLimits::MAX_POINT_SHADOWS)
        static constexpr unsigned int SPOT_SHADOWMAP_BASE      = 8;  ///< Units 8-11 (up to PipelineLimits::MAX_SPOT_SHADOWS)
        static constexpr unsigned int DIRECTIONAL_SHADOWMAP    = 12; ///< Directional shadow map
        static constexpr unsigned int ENV_MAP                  = 13; ///< Frame-global environment cube map

        // Built-in material maps
        static constexpr unsigned int MATERIAL_SLOT_0          = 16; ///< Blinn-Phong: uDiffuseMap  / PBR: uBaseColorMap
        static constexpr unsigned int MATERIAL_SLOT_1          = 17; ///< All:         uNormalMap
        static constexpr unsigned int MATERIAL_SLOT_2          = 18; ///< Blinn-Phong: uSpecularMap / PBR: uMetallicRoughnessMap
        static constexpr unsigned int MATERIAL_SLOT_3          = 19; ///< PBR: uArmMap (packed occlusion/roughness/metallic)

        // User/custom sampler sandbox
        static constexpr unsigned int USER_MATERIAL_FIRST_UNIT = 22; ///< First texture unit for user/custom samplers
        static constexpr unsigned int USER_MATERIAL_LAST_UNIT  = 31; ///< Last  texture unit for user/custom samplers (inclusive)
    };
    // clang-format on
} // namespace lmnk::gfx
